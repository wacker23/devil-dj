// P7-03: the microphone feedback reducer - a howl gets a notch; noise, a voice and music don't.

#include "dsp/FeedbackReducer.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <numbers>
#include <random>
#include <vector>

using devildj::dsp::FeedbackReducer;

namespace
{
constexpr double kRate = 48000.0;
constexpr int kBlock = 256;

double rmsDb(const std::vector<float>& x, std::size_t from, std::size_t to)
{
    double s = 0.0;
    for (std::size_t i = from; i < to; ++i)
        s += static_cast<double>(x[i]) * x[i];
    return 10.0 * std::log10(std::max(s / static_cast<double>(to - from), 1.0e-20));
}

// Runs `in` through a fresh reducer in blocks; returns the output.
std::vector<float> run(FeedbackReducer& f, std::vector<float> in)
{
    for (std::size_t i = 0; i < in.size(); i += kBlock)
        f.process(in.data() + i, static_cast<int>(std::min<std::size_t>(kBlock, in.size() - i)));
    return in;
}

std::vector<float> noise(double seconds, double dbfs, unsigned seed = 1)
{
    std::mt19937 rng(seed);
    std::normal_distribution<float> n(0.0f, static_cast<float>(std::pow(10.0, dbfs / 20.0)));
    std::vector<float> x(static_cast<std::size_t>(seconds * kRate));
    for (auto& v : x)
        v = n(rng);
    return x;
}
} // namespace

TEST_CASE("Feedback reducer: a howl gets a notch at its frequency and comes down", "[dsp][mic]")
{
    FeedbackReducer f;
    f.prepare(kRate, kBlock);
    auto x = noise(2.0, -55.0);
    for (std::size_t i = 0; i < x.size(); ++i) // a 2.3 kHz howl at -12 dBFS
        x[i] += static_cast<float>(0.25 * std::sin(2.0 * std::numbers::pi * 2300.0 * static_cast<double>(i) / kRate));
    const auto in = x;
    const auto out = run(f, x);
    REQUIRE(f.notchCount() == 1);
    CHECK(std::abs(f.notch(0).frequency - 2300.0) < 2300.0 * 0.01);
    CHECK(f.notch(0).gainDb <= FeedbackReducer::kNotchStartDb);
    // The last half second: at least 10 dB down. Found within half a second.
    const auto n = in.size();
    CHECK(rmsDb(in, n - 24000, n) - rmsDb(out, n - 24000, n) > 10.0);
    FeedbackReducer g;
    g.prepare(kRate, kBlock);
    std::vector<float> first(in.begin(), in.begin() + static_cast<std::ptrdiff_t>(0.5 * kRate));
    run(g, first);
    CHECK(g.notchCount() == 1);

    f.reset();
    CHECK(f.notchCount() == 0);
}

TEST_CASE("Feedback reducer: two howls get two notches", "[dsp][mic]")
{
    FeedbackReducer f;
    f.prepare(kRate, kBlock);
    auto x = noise(3.0, -55.0);
    for (std::size_t i = 0; i < x.size(); ++i)
    {
        const double t = static_cast<double>(i) / kRate;
        x[i] += static_cast<float>(0.25 * std::sin(2.0 * std::numbers::pi * 900.0 * t));
        if (t > 1.5) // the second one starts later (it rings at another frequency once the first is notched)
            x[i] += static_cast<float>(0.3 * std::sin(2.0 * std::numbers::pi * 3700.0 * t));
    }
    run(f, x);
    REQUIRE(f.notchCount() == 2);
    CHECK(std::abs(f.notch(0).frequency - 900.0) < 15.0);
    CHECK(std::abs(f.notch(1).frequency - 3700.0) < 40.0);
}

TEST_CASE("Feedback reducer: noise, a gliding voice and a chord are left alone", "[dsp][mic]")
{
    SECTION("noise")
    {
        FeedbackReducer f;
        f.prepare(kRate, kBlock);
        run(f, noise(4.0, -20.0, 7));
        CHECK(f.notchCount() == 0);
    }
    SECTION("a voice: harmonics on a moving pitch, in syllables")
    {
        FeedbackReducer f;
        f.prepare(kRate, kBlock);
        std::vector<float> x(static_cast<std::size_t>(4.0 * kRate));
        double phase = 0.0;
        for (std::size_t i = 0; i < x.size(); ++i)
        {
            const double t = static_cast<double>(i) / kRate;
            const double syllable = std::fmod(t, 0.4);         // 300 ms voiced, 100 ms gap
            const double f0 = 170.0 + 300.0 * syllable;          // gliding up 90 Hz per syllable
            phase += 2.0 * std::numbers::pi * f0 / kRate;
            double v = 0.0;
            for (int h = 1; h <= 20; ++h)
                v += std::sin(h * phase) / h;
            x[i] = static_cast<float>(syllable < 0.3 ? 0.15 * v : 0.0);
        }
        const auto n = noise(4.0, -50.0, 3);
        for (std::size_t i = 0; i < x.size(); ++i)
            x[i] += n[i];
        run(f, x);
        CHECK(f.notchCount() == 0);
    }
    SECTION("a chord")
    {
        FeedbackReducer f;
        f.prepare(kRate, kBlock);
        auto x = noise(3.0, -40.0, 5);
        for (std::size_t i = 0; i < x.size(); ++i)
        {
            const double t = static_cast<double>(i) / kRate;
            for (const double hz : {261.6, 329.6, 392.0, 523.3})
                x[i] += static_cast<float>(0.08 * std::sin(2.0 * std::numbers::pi * hz * t));
        }
        run(f, x);
        CHECK(f.notchCount() == 0);
    }
}

TEST_CASE("Feedback reducer: off, it passes the input unchanged", "[dsp][mic]")
{
    FeedbackReducer f;
    f.prepare(kRate, kBlock);
    f.setEnabled(false);
    auto x = noise(1.0, -12.0);
    for (std::size_t i = 0; i < x.size(); ++i)
        x[i] += static_cast<float>(0.25 * std::sin(2.0 * std::numbers::pi * 1000.0 * static_cast<double>(i) / kRate));
    const auto out = run(f, x);
    CHECK(out == x);
    CHECK(f.notchCount() == 0);
}
