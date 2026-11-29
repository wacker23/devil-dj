// P7-01: 4-deck mode in the engine - decks C and D through their channel strips and the crossfader, and four
// playing decks with the sampler and the code deck inside the audio budget.

#include "engine/AudioEngine.h"
#include "util/RealtimeGuard.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>
#include <memory>
#include <numbers>
#include <vector>

using namespace devildj::engine;

namespace
{
constexpr double kRate = 48000.0;
constexpr int kBlock = 256;
#ifdef NDEBUG
constexpr bool kDebugBuild = false;
#else
constexpr bool kDebugBuild = true;
#endif

std::unique_ptr<TrackBuffer> tone(double hz, int samples)
{
    auto t = std::make_unique<TrackBuffer>();
    t->sampleRate = kRate;
    t->audio.setSize(2, samples);
    for (int i = 0; i < samples; ++i)
    {
        const auto v = static_cast<float>(0.2 * std::sin(2.0 * std::numbers::pi * hz * i / kRate));
        t->audio.setSample(0, i, v);
        t->audio.setSample(1, i, v);
    }
    return t;
}

struct Rig
{
    AudioEngine e;
    std::vector<float> l = std::vector<float>(kBlock), r = std::vector<float>(kBlock);
    Rig() { e.prepare(kRate, kBlock); }
    // The master's RMS over `blocks` blocks.
    double run(int blocks)
    {
        float* outs[] = {l.data(), r.data()};
        double sum = 0.0;
        for (int b = 0; b < blocks; ++b)
        {
            e.process(outs, 2, kBlock);
            for (int i = 0; i < kBlock; ++i)
                sum += static_cast<double>(l[static_cast<std::size_t>(i)]) * l[static_cast<std::size_t>(i)];
        }
        return std::sqrt(sum / (blocks * kBlock));
    }
};
} // namespace

TEST_CASE("4 decks: C and D play through their channels; each channel's crossfader assign holds", "[engine][4deck]")
{
    std::vector<std::unique_ptr<TrackBuffer>> tracks;
    Rig rig;
    for (DeckId d = 0; d < 4; ++d)
    {
        tracks.push_back(tone(220.0 * (d + 1), static_cast<int>(4 * kRate)));
        rig.e.send(LoadTrack{d, tracks.back().get(), static_cast<BufferId>(d + 1)});
    }
    // C on the A side, D on the B side (the app's 4-deck default), then the crossfader hard left.
    rig.e.send(SetParam{channelParam(2, ChannelParam::CrossfaderAssign), 0.0f});
    rig.e.send(SetParam{channelParam(3, ChannelParam::CrossfaderAssign), 2.0f});
    rig.e.send(SetParam{ParamId::Crossfader, 0.0f});
    rig.run(20);
    const auto& st = rig.e.readState();
    CHECK(st.channels[2].crossfaderAssign == 0);
    CHECK(st.channels[3].crossfaderAssign == 2);

    // Each deck alone: A and C (left side) sound, B and D (right side) are cut by the crossfader.
    const bool expected[4] = {true, false, true, false};
    for (DeckId d = 0; d < 4; ++d)
    {
        rig.e.send(Play{d});
        rig.run(30); // fades in
        const double rms = rig.run(40);
        rig.e.send(Pause{d});
        rig.run(30);
        INFO("deck " << "ABCD"[d] << " rms " << rms);
        if (expected[d])
            CHECK(rms > 0.05);
        else
            CHECK(rms < 1e-3);
        CHECK(rig.run(10) < 1e-3); // paused again: silence before the next deck
    }

    // THRU ignores the crossfader: D set to THRU sounds with the crossfader still hard left.
    rig.e.send(SetParam{channelParam(3, ChannelParam::CrossfaderAssign), 1.0f});
    rig.e.send(Play{3});
    rig.run(30);
    CHECK(rig.run(40) > 0.05);
    // And deck D's channel fader closes it.
    rig.e.send(SetParam{channelParam(3, ChannelParam::Fader), 0.0f});
    rig.run(30);
    CHECK(rig.run(40) < 1e-3);
}

TEST_CASE("A NaN or infinite parameter is ignored: it never silences a channel or the master", "[engine][4deck]")
{
    // Regression (P7-01): a 2-deck array written for decks C / D overwrote Auto Gain's target with NaN, every trim
    // became NaN and the whole app played silence while its decks ran.
    std::vector<std::unique_ptr<TrackBuffer>> tracks;
    Rig rig;
    tracks.push_back(tone(330.0, static_cast<int>(4 * kRate)));
    rig.e.send(LoadTrack{0, tracks.back().get(), 1});
    rig.e.send(SetParam{channelParam(0, ChannelParam::Trim), 3.0f});
    rig.e.send(Play{0});
    rig.run(30);
    const double before = rig.run(40);
    REQUIRE(before > 0.05);
    const float bad[] = {std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(),
                         -std::numeric_limits<float>::infinity()};
    for (const float v : bad)
        for (const auto id : {channelParam(0, ChannelParam::Trim), channelParam(0, ChannelParam::EqLow),
                              channelParam(0, ChannelParam::Filter), channelParam(0, ChannelParam::Fader),
                              ParamId::MasterGain, ParamId::Crossfader})
            rig.e.send(SetParam{id, v});
    rig.run(30);
    const double after = rig.run(40);
    INFO("rms before " << before << ", after " << after);
    CHECK(std::isfinite(after));
    CHECK(std::abs(after - before) < 0.1 * before);
    const auto& st = rig.e.readState();
    CHECK(st.channels[0].trimDb == 3.0f);
    CHECK(std::isfinite(st.masterGainDb));
}

TEST_CASE("4 decks: four playing decks (two with key lock), the sampler and the code deck - inside the budget",
          "[engine][4deck][perf]")
{
    if (kDebugBuild || !juce::SystemStats::getEnvironmentVariable("DEVILDJ_SKIP_PERF", {}).isEmpty())
        SKIP((kDebugBuild ? "Release only: timings of an unoptimised build mean nothing" : "DEVILDJ_SKIP_PERF set"));
    std::vector<std::unique_ptr<TrackBuffer>> tracks;
    Rig rig;
    auto& e = rig.e;
    for (DeckId d = 0; d < 4; ++d)
    {
        tracks.push_back(tone(110.0 * (d + 2), static_cast<int>(60 * kRate)));
        e.send(LoadTrack{d, tracks.back().get(), static_cast<BufferId>(d + 1)});
        e.send(SetKeyLock{d, d < 2}); // A and B stretched (the expensive path), C and D resampled
        e.send(SetTempo{d, d == 0 ? 3.0 : d == 1 ? -2.0 : 1.0});
        e.send(Play{d});
    }
    // The sampler: a loop on slot 0.
    auto sample = tone(660.0, static_cast<int>(2 * kRate));
    e.send(SamplerLoad{0, sample.get(), 50, 0.0f});
    e.send(SamplerSet{0, SamplerOp::Mode, 1.0f});
    e.send(SamplerPad{0, false});
    // The code deck: a kick and a hat sound, 16th-note hits pushed ahead like the producer does.
    e.send(SetDrumSound{0, {devildj::dsp::DrumKind::Kick, {}}, SourceId::CodeDeck});
    e.send(SetDrumSound{1, {devildj::dsp::DrumKind::ClosedHat, {}}, SourceId::CodeDeck});
    const std::int64_t sixteenth = static_cast<std::int64_t>(kRate * 60.0 / 128.0 / 4.0);
    std::int64_t nextHit = 2048, clock = 0;
    int hit = 0;
    const auto feed = [&]
    {
        while (nextHit < clock + 4800) // ~100 ms ahead
        {
            ScheduledEvent ev;
            ev.sampleTime = nextHit;
            ev.source = SourceId::CodeDeck;
            ev.kind = VoiceKind::DrumSynth;
            ev.soundIndex = static_cast<std::uint16_t>(hit % 4 == 0 ? 0 : 1);
            ev.roomSend = 0.2f;
            e.codeDeckEvents().tryPush(ev);
            nextHit += sixteenth;
            ++hit;
        }
    };
    float* outs[] = {rig.l.data(), rig.r.data()};
    for (int i = 0; i < 50; ++i, clock += kBlock)
    {
        feed();
        e.process(outs, 2, kBlock);
    }
    const auto& st = e.readState();
    for (int d = 0; d < 4; ++d)
        REQUIRE(st.decks[static_cast<std::size_t>(d)].playing);
    std::vector<double> ms;
    for (int i = 0; i < 4000; ++i, clock += kBlock) // ~21 s of audio
    {
        feed();
        const auto t0 = std::chrono::steady_clock::now();
        e.process(outs, 2, kBlock);
        ms.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
    }
    std::sort(ms.begin(), ms.end());
    const double budget = 1000.0 * kBlock / kRate, median = ms[ms.size() / 2], p99 = ms[ms.size() * 99 / 100];
    CHECK(e.readState().channels[kSamplerChannel].rms > 0.0f);
    CHECK(e.readState().channels[kCodeDeckChannel].rms > 0.0f);
    WARN("4 decks (2 key-locked) + sampler loop + code deck 16ths, block 256 @ 48 kHz (" << budget << " ms): median "
         << median << " ms, p99 " << p99 << " ms = " << 100.0 * p99 / budget << " %");
    CHECK(100.0 * p99 / budget < 60.0); // ARCHITECTURE §11
}

TEST_CASE("4 decks: playing, cueing and seeking decks C and D doesn't allocate on the audio thread", "[engine][4deck]")
{
    if (!devildj::util::kRealtimeGuardEnabled)
        SKIP("RealtimeGuard is only active in Debug builds");
    auto c = tone(330.0, static_cast<int>(4 * kRate));
    auto d = tone(440.0, static_cast<int>(4 * kRate));
    Rig rig;
    rig.run(1); // warm up
    const auto before = devildj::util::realtimeViolationCount();
    rig.e.send(LoadTrack{2, c.get(), 1});
    rig.e.send(LoadTrack{3, d.get(), 2});
    rig.e.send(Play{2});
    rig.e.send(Play{3});
    rig.run(10);
    rig.e.send(SetKeyLock{3, true});
    rig.e.send(Seek{2, 50000.0});
    rig.e.send(SetParam{channelParam(2, ChannelParam::Cue), 1.0f});
    rig.e.send(SetSync{3, true});
    rig.run(40);
    CHECK(devildj::util::realtimeViolationCount() == before);
}
