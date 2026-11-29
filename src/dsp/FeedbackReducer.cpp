#include "dsp/FeedbackReducer.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace devildj::dsp
{

void FeedbackReducer::prepare(double rate, int)
{
    sampleRate = rate > 0.0 ? rate : 48000.0;
    history.assign(kFftSize, 0.0f);
    window.resize(kFftSize);
    for (int i = 0; i < kFftSize; ++i)
        window[static_cast<std::size_t>(i)] = 0.5 - 0.5 * std::cos(2.0 * std::numbers::pi * i / kFftSize);
    buffer.assign(kFftSize, {});
    twiddles.resize(kFftSize / 2);
    for (int i = 0; i < kFftSize / 2; ++i)
        twiddles[static_cast<std::size_t>(i)] = std::polar(1.0, -2.0 * std::numbers::pi * i / kFftSize);
    bitReverse.resize(kFftSize);
    for (int i = 0; i < kFftSize; ++i)
    {
        int r = 0;
        for (int b = 0; b < kFftOrder; ++b)
            if (i & (1 << b))
                r |= 1 << (kFftOrder - 1 - b);
        bitReverse[static_cast<std::size_t>(i)] = r;
    }
    magnitude.assign(kFftSize / 2, 0.0);
    reset();
}

void FeedbackReducer::reset() noexcept
{
    std::fill(history.begin(), history.end(), 0.0f);
    writePos = 0;
    sinceAnalysis = 0;
    candidateBin = -1;
    candidateFrames = 0;
    numNotches = 0;
    notches = {};
}

void FeedbackReducer::process(float* samples, int numSamples) noexcept
{
    if (!enabled || history.empty())
        return;
    for (int i = 0; i < numSamples; ++i)
    {
        float x = samples[i];
        for (int n = 0; n < numNotches; ++n)
            x = notches[static_cast<std::size_t>(n)].filter.process(x);
        samples[i] = x;
        history[static_cast<std::size_t>(writePos)] = x; // the detector hears what comes out: a howl still there deepens
        writePos = (writePos + 1) % kFftSize;
        if (++sinceAnalysis >= kHop)
        {
            sinceAnalysis = 0;
            analyse();
        }
    }
}

void FeedbackReducer::fft(std::complex<double>* data) const noexcept
{
    for (int i = 0; i < kFftSize; ++i)
        if (const int j = bitReverse[static_cast<std::size_t>(i)]; j > i)
            std::swap(data[i], data[j]);
    for (int len = 2; len <= kFftSize; len <<= 1)
    {
        const int half = len / 2, step = kFftSize / len;
        for (int start = 0; start < kFftSize; start += len)
            for (int k = 0; k < half; ++k)
            {
                const auto t = twiddles[static_cast<std::size_t>(k * step)] * data[start + k + half];
                data[start + k + half] = data[start + k] - t;
                data[start + k] += t;
            }
    }
}

void FeedbackReducer::analyse() noexcept
{
    for (int i = 0; i < kFftSize; ++i)
    {
        const float x = history[static_cast<std::size_t>((writePos + i) % kFftSize)];
        buffer[static_cast<std::size_t>(i)] = {x * window[static_cast<std::size_t>(i)], 0.0};
    }
    fft(buffer.data());
    // A sine of amplitude A shows as A * N / 4 with the Hann window: scale so a bin reads as the sine's amplitude.
    const double scale = 4.0 / kFftSize;
    const int lo = std::max(2, static_cast<int>(150.0 * kFftSize / sampleRate));
    const int hi = std::min(kFftSize / 2 - 2, static_cast<int>(10000.0 * kFftSize / sampleRate));
    double sum = 0.0, peak = 0.0;
    int peakBin = -1;
    for (int k = lo; k <= hi; ++k)
    {
        const double m = std::abs(buffer[static_cast<std::size_t>(k)]) * scale;
        magnitude[static_cast<std::size_t>(k)] = m;
        sum += m;
        if (m > peak)
        {
            peak = m;
            peakBin = k;
        }
    }
    const double mean = sum / (hi - lo + 1);
    // One frequency alone: the next strongest, away from it, is well below (a chord or a voice's harmonics aren't).
    double second = 0.0;
    for (int k = lo; k <= hi; ++k)
        if (std::abs(k - peakBin) > 4)
            second = std::max(second, magnitude[static_cast<std::size_t>(k)]);
    const bool howl = peakBin > 0 && peak > std::pow(10.0, kMinLevelDb / 20.0) &&
                      20.0 * std::log10(peak / std::max(mean, 1.0e-12)) > kRatioDb &&
                      20.0 * std::log10(peak / std::max(second, 1.0e-12)) > kDominanceDb;
    if (!howl)
    {
        candidateBin = -1;
        candidateFrames = 0;
        return;
    }
    // The same frequency as the first spectrum that saw it (a voice gliding through doesn't stay in one place).
    if (candidateBin >= 0 && std::abs(peakBin - candidateBin) <= 1)
        ++candidateFrames;
    else
    {
        candidateBin = peakBin;
        candidateFrames = 1;
    }
    if (candidateFrames < kFrames)
        return;
    candidateFrames = 0;
    candidateBin = -1;
    // Between the bins: the parabola through the peak and its neighbours (on log magnitudes).
    const double a = std::log(std::max(magnitude[static_cast<std::size_t>(peakBin - 1)], 1.0e-12));
    const double b = std::log(std::max(magnitude[static_cast<std::size_t>(peakBin)], 1.0e-12));
    const double c = std::log(std::max(magnitude[static_cast<std::size_t>(peakBin + 1)], 1.0e-12));
    const double denom = a - 2.0 * b + c;
    const double offset = std::abs(denom) > 1.0e-12 ? std::clamp(0.5 * (a - c) / denom, -0.5, 0.5) : 0.0;
    addOrDeepen((peakBin + offset) * sampleRate / kFftSize);
}

void FeedbackReducer::addOrDeepen(double frequency) noexcept
{
    for (int n = 0; n < numNotches; ++n)
    {
        auto& slot = notches[static_cast<std::size_t>(n)];
        if (std::abs(std::log2(frequency / slot.info.frequency)) < 1.0 / 12.0) // within a semitone: the same howl
        {
            slot.info.gainDb = std::max(kNotchMaxDb, slot.info.gainDb + kNotchStepDb);
            design(slot);
            return;
        }
    }
    if (numNotches >= kMaxNotches)
        return;
    auto& slot = notches[static_cast<std::size_t>(numNotches++)];
    slot = {};
    slot.info = {frequency, kNotchStartDb};
    design(slot);
}

void FeedbackReducer::design(NotchSlot& n) const noexcept
{
    // A peaking EQ cut (RBJ cookbook), narrow; the filter keeps its state when it deepens.
    const double A = std::pow(10.0, n.info.gainDb / 40.0);
    const double w0 = 2.0 * std::numbers::pi * n.info.frequency / sampleRate;
    const double alpha = std::sin(w0) / (2.0 * kNotchQ);
    const double cw = std::cos(w0);
    const double a0 = 1.0 + alpha / A;
    n.filter.b0 = (1.0 + alpha * A) / a0;
    n.filter.b1 = -2.0 * cw / a0;
    n.filter.b2 = (1.0 - alpha * A) / a0;
    n.filter.a1 = -2.0 * cw / a0;
    n.filter.a2 = (1.0 - alpha / A) / a0;
}

} // namespace devildj::dsp
