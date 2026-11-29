// P7-03: the microphone channel - the device input on the master, its fader, talkover ducking, the feedback reducer,
// and no allocation on the audio thread.

#include "engine/AudioEngine.h"
#include "util/RealtimeGuard.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <memory>
#include <numbers>
#include <vector>

using namespace devildj::engine;

namespace
{
constexpr double kRate = 48000.0;
constexpr int kBlock = 256;

std::unique_ptr<TrackBuffer> tone(double hz, double seconds, double level)
{
    auto t = std::make_unique<TrackBuffer>();
    t->sampleRate = kRate;
    const int n = static_cast<int>(seconds * kRate);
    t->audio.setSize(2, n);
    for (int i = 0; i < n; ++i)
        for (int ch = 0; ch < 2; ++ch)
            t->audio.setSample(ch, i, static_cast<float>(level * std::sin(2.0 * std::numbers::pi * hz * i / kRate)));
    return t;
}

struct Rig
{
    AudioEngine e;
    std::vector<float> l = std::vector<float>(kBlock), r = std::vector<float>(kBlock), in = std::vector<float>(kBlock);
    double micHz = 1000.0, micLevel = 0.0;
    long long n = 0;
    Rig() { e.prepare(kRate, kBlock); }
    // Runs `blocks` blocks with the mic input playing; returns the master's RMS (left) over them.
    double run(int blocks, bool withInput = true)
    {
        double sum = 0.0;
        for (int b = 0; b < blocks; ++b)
        {
            for (int i = 0; i < kBlock; ++i, ++n)
                in[static_cast<std::size_t>(i)] =
                    static_cast<float>(micLevel * std::sin(2.0 * std::numbers::pi * micHz * static_cast<double>(n) / kRate));
            const float* ins[] = {in.data()};
            float* outs[] = {l.data(), r.data()};
            e.process(withInput ? ins : nullptr, withInput ? 1 : 0, outs, 2, kBlock);
            for (const float v : l)
                sum += static_cast<double>(v) * v;
        }
        return std::sqrt(sum / (blocks * kBlock));
    }
    void set(ParamId p, float v) { e.send(SetParam{p, v}); }
};

double db(double x)
{
    return 20.0 * std::log10(std::max(x, 1.0e-12));
}
} // namespace

TEST_CASE("Mic: off, the input is not heard; on, it is on the master and its fader works", "[engine][mic]")
{
    Rig rig;
    rig.set(ParamId::FeedbackReducer, 0.0f); // a test sine is a perfect howl
    rig.micLevel = 0.2;
    CHECK(rig.run(20) < 1.0e-6); // off by default
    CHECK(rig.e.readState().micInputs == 1);
    CHECK_FALSE(rig.e.readState().micOn);

    rig.set(ParamId::MicOn, 1.0f);
    rig.run(10);
    const double on = rig.run(40);
    CHECK(on > 0.1); // 0.2 amplitude sine: rms ~0.14
    CHECK(rig.e.readState().micOn);
    CHECK(rig.e.readState().channels[kMicChannel].peakL > 0.1f);
    CHECK(std::abs(rig.r[10] - rig.l[10]) < 1.0e-6f); // mono on both sides

    rig.set(channelParam(kMicChannel, ChannelParam::Fader), 0.0f);
    rig.run(20);
    CHECK(rig.run(20) < 1.0e-4);

    // Not on the crossfader: hard either way, it is still heard.
    rig.set(channelParam(kMicChannel, ChannelParam::Fader), 1.0f);
    for (const float x : {0.0f, 1.0f})
    {
        rig.set(ParamId::Crossfader, x);
        rig.run(20);
        CHECK(rig.run(20) > 0.1);
    }

    // No input device (inputs null): silence (after the limiter's look-ahead), no crash.
    rig.run(4, false);
    CHECK(rig.run(20, false) < 1.0e-4);
    CHECK(rig.e.readState().micInputs == 0);
}

TEST_CASE("Mic: talkover turns the music down while the mic is used, and back up after", "[engine][mic]")
{
    Rig rig;
    auto music = tone(220.0, 20.0, 0.3);
    rig.e.send(LoadTrack{0, music.get(), 1});
    rig.e.send(Play{0});
    rig.set(ParamId::Crossfader, 0.0f);
    rig.run(40);
    const double alone = rig.run(40);
    REQUIRE(alone > 0.1);

    // The mic on with talkover, but silent: the music stays.
    rig.set(ParamId::FeedbackReducer, 0.0f);
    rig.set(ParamId::MicOn, 1.0f);
    rig.set(ParamId::Talkover, 1.0f);
    rig.set(ParamId::TalkoverDepth, -12.0f);
    rig.run(20);
    CHECK(std::abs(db(rig.run(40)) - db(alone)) < 0.5);

    // Speaking (a 3 kHz tone stands in for the voice, its fader closed so only the music is measured).
    rig.set(channelParam(kMicChannel, ChannelParam::Fader), 0.0f);
    rig.micHz = 3000.0;
    rig.micLevel = 0.2;
    rig.run(10); // ~50 ms
    const double ducked = rig.run(40);
    INFO("music alone " << db(alone) << " dB, while speaking " << db(ducked) << " dB");
    CHECK(db(alone) - db(ducked) > 10.0);
    CHECK(db(alone) - db(ducked) < 14.0);
    CHECK(rig.e.readState().duckGainDb < -10.0f);

    // Stopped speaking: back within ~2.5 s (the level falls for ~0.9 s, then the music comes up over ~1 s).
    rig.micLevel = 0.0;
    rig.run(static_cast<int>(2.5 * kRate / kBlock));
    CHECK(std::abs(db(rig.run(40)) - db(alone)) < 0.5);

    // Talkover off: speaking doesn't touch the music.
    rig.set(ParamId::Talkover, 0.0f);
    rig.micLevel = 0.2;
    rig.run(20);
    CHECK(std::abs(db(rig.run(40)) - db(alone)) < 0.5);
}

TEST_CASE("Mic: the feedback reducer notches a howl in the input; reset clears it", "[engine][mic]")
{
    Rig rig;
    rig.set(ParamId::MicOn, 1.0f);
    rig.micHz = 2500.0;
    rig.micLevel = 0.3;
    const double before = rig.run(20);
    rig.run(static_cast<int>(1.0 * kRate / kBlock));
    const auto& s = rig.e.readState();
    REQUIRE(s.feedbackNotches >= 1);
    CHECK(std::abs(s.feedbackNotchHz[0] - 2500.0f) < 30.0f);
    CHECK(db(before) - db(rig.run(40)) > 10.0);

    rig.e.send(ResetFeedbackReducer{});
    rig.run(2);
    CHECK(rig.e.readState().feedbackNotches == 0);

    // Off: the howl stays.
    rig.set(ParamId::FeedbackReducer, 0.0f);
    rig.run(static_cast<int>(1.0 * kRate / kBlock));
    CHECK(rig.e.readState().feedbackNotches == 0);
    CHECK_FALSE(rig.e.readState().feedbackReducer);
}

TEST_CASE("Mic: the mic channel, talkover and the reducer don't allocate on the audio thread", "[engine][mic][realtime]")
{
    if (!devildj::util::kRealtimeGuardEnabled)
        SKIP("RealtimeGuard is only active in Debug builds");
    Rig rig;
    auto music = tone(220.0, 5.0, 0.3);
    rig.e.send(LoadTrack{0, music.get(), 1});
    rig.e.send(Play{0});
    rig.set(ParamId::MicOn, 1.0f);
    rig.set(ParamId::Talkover, 1.0f);
    rig.micHz = 2500.0;
    rig.micLevel = 0.3;
    rig.run(4);
    const auto before = devildj::util::realtimeViolationCount();
    rig.run(static_cast<int>(1.0 * kRate / kBlock)); // a notch gets designed in here too
    CHECK(devildj::util::realtimeViolationCount() == before);
}
