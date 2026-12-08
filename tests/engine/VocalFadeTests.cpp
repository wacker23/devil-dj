// P8-12: the vocal fade - a stem's level moving over a time at the deck (the VOCAL fader's FADE).

#include "engine/AudioEngine.h"
#include "engine/Deck.h"
#include "engine/StemLoader.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <memory>
#include <vector>

using namespace devildj::engine;

namespace
{
constexpr double kRate = 48000.0;
constexpr int kBlock = 256;
constexpr int kVocals = 3;

// Stems: drums / bass / other silent, vocals a steady 440 Hz sine (so the output's level is the vocal's).
std::unique_ptr<StemBuffer> makeStems(const TrackBuffer* track, int n)
{
    auto s = std::make_unique<StemBuffer>();
    s->length = n;
    s->sampleRate = kRate;
    s->track = track;
    for (int stem = 0; stem < StemBuffer::kStems; ++stem)
        for (int ch = 0; ch < 2; ++ch)
        {
            auto& v = s->samples[static_cast<std::size_t>(stem * 2 + ch)];
            v.resize(static_cast<std::size_t>(n));
            for (int i = 0; i < n; ++i)
                v[static_cast<std::size_t>(i)] =
                    stem == kVocals ? toInt16(static_cast<float>(0.5 * std::sin(2.0 * 3.14159265358979 * 440.0 * i / kRate)))
                                    : std::int16_t{0};
        }
    return s;
}

struct Rig
{
    std::unique_ptr<TrackBuffer> track = std::make_unique<TrackBuffer>();
    std::unique_ptr<StemBuffer> stems;
    Deck deck;
    Rig()
    {
        const int n = static_cast<int>(20 * kRate);
        track->sampleRate = kRate;
        track->audio.setSize(2, n);
        stems = makeStems(track.get(), n);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < n; ++i)
                track->audio.setSample(ch, i, static_cast<float>(stems->channel(kVocals, ch)[i]) / 32768.0f);
        deck.prepare(kRate, kBlock);
        deck.setTrack(track.get());
        deck.setStems(stems.get());
        deck.play();
    }
    // The output's peak over `seconds` (the vocal's amplitude, 0.5 at full).
    double peakOver(double seconds)
    {
        std::vector<float> l(kBlock), r(kBlock);
        double peak = 0.0;
        for (int b = 0; b < static_cast<int>(seconds * kRate / kBlock); ++b)
        {
            deck.render(l.data(), r.data(), kBlock);
            for (const float v : l)
                peak = std::max(peak, static_cast<double>(std::abs(v)));
        }
        return peak;
    }
    void runFor(double seconds) { peakOver(seconds); }
};
} // namespace

TEST_CASE("Vocal fade: the vocal stem fades out over the time asked, evenly, and stays out", "[engine][stems][vocalfade]")
{
    Rig r;
    r.runFor(0.1);
    r.deck.fadeStemLevel(kVocals, 0.0f, 2.0);
    CHECK(r.deck.stemFading(kVocals));
    // Half way the fader is half way: the level is a quarter (a fader's square law), not a half.
    r.runFor(1.0);
    CHECK(r.deck.stemLevel(kVocals) == Catch::Approx(0.25).margin(0.02));
    CHECK(r.peakOver(0.02) == Catch::Approx(0.5 * 0.25).margin(0.02));
    r.runFor(0.98);
    CHECK(r.deck.stemFading(kVocals)); // not quite there
    r.runFor(0.05);
    CHECK_FALSE(r.deck.stemFading(kVocals));
    CHECK(r.deck.stemLevel(kVocals) == 0.0f);
    CHECK(r.peakOver(0.5) < 1e-3); // the singer is gone
}

TEST_CASE("Vocal fade: it comes back to where it was, and never jumps", "[engine][stems][vocalfade]")
{
    Rig r;
    r.deck.setStemLevel(kVocals, 0.0f);
    r.runFor(0.1);
    r.deck.fadeStemLevel(kVocals, 0.8f, 1.0);
    // Sample-to-sample the level never moves more than a smooth fade does.
    std::vector<float> l(kBlock), rr(kBlock);
    float last = r.deck.stemLevel(kVocals);
    float biggest = 0.0f;
    for (int b = 0; b < static_cast<int>(1.1 * kRate / kBlock); ++b)
    {
        r.deck.render(l.data(), rr.data(), kBlock);
        biggest = std::max(biggest, std::abs(r.deck.stemLevel(kVocals) - last));
        last = r.deck.stemLevel(kVocals);
    }
    CHECK(biggest < 0.02f); // a block's share of a 1 s fade, no step
    CHECK(r.deck.stemLevel(kVocals) == Catch::Approx(0.8f));
    CHECK(r.peakOver(0.05) == Catch::Approx(0.4).margin(0.02));
}

TEST_CASE("Vocal fade: a hand on the fader, a reset or a new track stops it", "[engine][stems][vocalfade]")
{
    Rig r;
    r.deck.fadeStemLevel(kVocals, 0.0f, 4.0);
    r.runFor(0.5);
    r.deck.setStemLevel(kVocals, 0.6f); // the hand wins
    CHECK_FALSE(r.deck.stemFading(kVocals));
    r.runFor(1.0);
    CHECK(r.deck.stemLevel(kVocals) == 0.6f);

    r.deck.fadeStemLevel(kVocals, 0.0f, 4.0);
    r.deck.resetStems();
    CHECK_FALSE(r.deck.stemFading(kVocals));
    r.runFor(1.0);
    CHECK(r.deck.stemLevel(kVocals) == 1.0f);

    r.deck.fadeStemLevel(kVocals, 0.0f, 0.0); // no time: at once
    CHECK_FALSE(r.deck.stemFading(kVocals));
    CHECK(r.deck.stemLevel(kVocals) == 0.0f);
}

TEST_CASE("Vocal fade: through the engine command, and the state says it's fading", "[engine][stems][vocalfade]")
{
    SetStem plain{0, kVocals, StemParam::Level, 0.5f};
    CHECK(plain.seconds == 0.0f); // the old command: at once
    static_assert(std::is_trivially_copyable_v<SetStem>);

    Rig r;
    AudioEngine e;
    e.prepare(kRate, kBlock);
    std::vector<float> l(kBlock), rr(kBlock);
    float* outs[] = {l.data(), rr.data()};
    e.send(LoadTrack{0, r.track.get(), 1});
    e.send(LoadStems{0, r.track.get(), r.stems.get(), 2});
    e.send(SetStem{0, kVocals, StemParam::Level, 0.0f, 0.5f}); // fade out over 0.5 s
    e.process(outs, 2, kBlock);
    CHECK(e.readState().decks[0].stemFading == (1u << kVocals));
    CHECK(e.readState().decks[0].stemLevel[kVocals] < 1.0f);
    for (int b = 0; b < static_cast<int>(0.6 * kRate / kBlock); ++b)
        e.process(outs, 2, kBlock);
    CHECK(e.readState().decks[0].stemFading == 0);
    CHECK(e.readState().decks[0].stemLevel[kVocals] == 0.0f);

    e.send(SetStem{0, kVocals, StemParam::Level, 1.0f}); // seconds 0: at once
    e.process(outs, 2, kBlock);
    CHECK(e.readState().decks[0].stemLevel[kVocals] == 1.0f);
    CHECK(e.readState().decks[0].stemFading == 0);
}
