// P7-04: Edit mode - pieces of a track cut, copied, pasted and extended on its bars, rendered sample-accurately.

#include "app/EditModePanel.h"
#include "app/TrackEdit.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <numbers>

using namespace devildj;
using namespace devildj::app;

namespace
{
constexpr double kRate = 44100.0;
// 127 BPM from 0.3 s: a beat is 20834.6 samples, so the downbeats fall between samples and are rounded.
const util::Beatgrid kGrid = util::Beatgrid::constant(0.3 * kRate, 127.0, kRate);
const double kBar = 4.0 * 60.0 / 127.0 * kRate;

long long bar(int n) // the source's downbeat n (0 = the first)
{
    return std::llround(kGrid.sampleAt(4.0 * n));
}

// 40 bars and a bit; every sample a different value (left), its negative (right).
std::shared_ptr<engine::TrackBuffer> source(int bars = 40)
{
    auto t = std::make_shared<engine::TrackBuffer>();
    t->sampleRate = kRate;
    const int n = static_cast<int>(bar(bars) + 0.5 * kBar);
    t->audio.setSize(2, n);
    for (int i = 0; i < n; ++i)
    {
        const float v = static_cast<float>((i % 99991) + 1) / 100000.0f;
        t->audio.setSample(0, i, v);
        t->audio.setSample(1, i, -v);
    }
    t->title = "Test";
    return t;
}

// Output position of every piece start.
std::vector<long long> starts(const TrackEdit& e)
{
    std::vector<long long> s;
    for (int i = 0; i < static_cast<int>(e.pieces.size()); ++i)
        s.push_back(e.pieceStart(i));
    return s;
}

// The render is the source bit for bit, except the first `fade` samples after a cut (and at the end).
void checkRender(const engine::TrackBuffer& src, const TrackEdit& e, int fade)
{
    const auto out = renderEdit(src, e, fade);
    REQUIRE(out != nullptr);
    REQUIRE(out->numSamples() == e.length());
    long long offset = 0;
    const EditPiece* previous = nullptr;
    for (const auto& p : e.pieces)
    {
        const bool cut = previous == nullptr ? p.start != 0 : previous->end != p.start;
        const long long from = cut ? fade : 0;
        const long long to = &p == &e.pieces.back() && p.end != src.numSamples() ? p.length() - fade : p.length();
        int wrong = 0;
        for (long long k = from; k < to; ++k)
            for (int c = 0; c < 2; ++c)
                wrong += out->audio.getSample(c, static_cast<int>(offset + k)) !=
                                 src.audio.getSample(c, static_cast<int>(p.start + k))
                             ? 1
                             : 0;
        CHECK(wrong == 0);
        offset += p.length();
        previous = &p;
    }
}
} // namespace

TEST_CASE("Edit mode: downbeats and bar lines are the grid's, rounded to samples", "[app][edit]")
{
    const auto t = source();
    const auto d = downbeats(kGrid, 0, t->numSamples());
    REQUIRE(d.size() == 41);
    for (int i = 0; i < 41; ++i)
        CHECK(d[static_cast<std::size_t>(i)] == bar(i));
    const auto e = TrackEdit::whole(t->numSamples());
    const auto lines = barLines(e, kGrid);
    REQUIRE(lines.size() == 43); // 0, the 41 downbeats, the end
    CHECK(lines.front() == 0);
    CHECK(lines[1] == bar(0));
    CHECK(lines.back() == t->numSamples());
    CHECK(snapToBar(lines, bar(5) + 100) == bar(5));
    CHECK(snapToBar(lines, bar(6) - 100) == bar(6));
}

TEST_CASE("Edit mode: cut, paste and delete move whole pieces of the source", "[app][edit]")
{
    const auto t = source();
    const long long n = t->numSamples();
    auto e = TrackEdit::whole(n);
    CHECK(e.length() == n);
    CHECK(e.sourceAt(1234) == 1234);

    // Bars 8-16 out.
    const auto clip = extract(e, bar(8), bar(16));
    REQUIRE(clip.size() == 1);
    CHECK(clip[0] == EditPiece{bar(8), bar(16)});
    auto cut = erased(e, bar(8), bar(16));
    REQUIRE(cut.pieces.size() == 2);
    CHECK(cut.length() == n - (bar(16) - bar(8)));
    CHECK(cut.sourceAt(bar(8)) == bar(16)); // the cut: bar 16 follows bar 8
    CHECK(cut.sourceAt(bar(8) - 1) == bar(8) - 1);
    // Back where it was: one piece again.
    CHECK(inserted(cut, bar(8), clip) == e);

    // Pasted after bar 24 of the cut edit (bar 32 of the source).
    const long long at = cut.pieceStart(1) + (bar(32) - bar(16));
    auto pasted = inserted(cut, at, clip);
    REQUIRE(pasted.pieces.size() == 4);
    CHECK(pasted.length() == n);
    CHECK(pasted.sourceAt(at) == bar(8));
    CHECK(pasted.sourceAt(at + (bar(16) - bar(8))) == bar(32));
    // The cut lines are bar lines of the output.
    const auto lines = barLines(pasted, kGrid);
    for (const auto s : starts(pasted))
        CHECK(std::binary_search(lines.begin(), lines.end(), s));
    // Delete what was pasted.
    CHECK(erased(pasted, at, at + (bar(16) - bar(8))) == cut);
}

TEST_CASE("Edit mode: the render is sample-accurate at the cut points", "[app][edit]")
{
    const auto t = source();
    auto e = TrackEdit::whole(t->numSamples());
    e = erased(e, bar(4), bar(12));                              // 8 bars out
    e = inserted(e, bar(2), extract(TrackEdit::whole(t->numSamples()), bar(20), bar(24))); // 4 bars in
    e = extendIntro(e, kGrid, 2);
    e = extendOutro(e, kGrid, 4);
    REQUIRE(e.pieces.size() >= 5);

    SECTION("without crossfades, every sample is the source's")
    {
        checkRender(*t, e, 0);
    }
    SECTION("with the 64-sample crossfade, only the samples right after a cut are mixed")
    {
        checkRender(*t, e, 64);
        // The new piece starts exactly at the cut: 64 samples in, it is the source; the sample at the cut is mostly
        // the old piece's continuation.
        const auto out = renderEdit(*t, e, 64);
        const auto s = starts(e);
        for (std::size_t i = 1; i < s.size(); ++i)
        {
            const auto& p = e.pieces[i];
            if (e.pieces[i - 1].end == p.start)
                continue;
            const float atCut = out->audio.getSample(0, static_cast<int>(s[i]));
            const float oldTail = t->audio.getSample(0, static_cast<int>(e.pieces[i - 1].end));
            const float newHead = t->audio.getSample(0, static_cast<int>(p.start));
            CHECK(std::abs(atCut - oldTail) < std::abs(atCut - newHead));
            CHECK(out->audio.getSample(0, static_cast<int>(s[i] + 64)) == t->audio.getSample(0, static_cast<int>(p.start + 64)));
        }
    }
}

TEST_CASE("Edit mode: a cut in a sine doesn't click with the crossfade", "[app][edit]")
{
    auto t = std::make_shared<engine::TrackBuffer>();
    t->sampleRate = kRate;
    const int n = static_cast<int>(bar(12));
    t->audio.setSize(2, n);
    for (int i = 0; i < n; ++i)
        for (int c = 0; c < 2; ++c)
            t->audio.setSample(c, i, 0.5f * static_cast<float>(std::sin(2.0 * std::numbers::pi * 997.0 * i / kRate)));
    const auto e = erased(TrackEdit::whole(n), bar(3), bar(5) + 11); // a cut at an odd phase
    const auto step = [&](int fade)
    {
        const auto out = renderEdit(*t, e, fade);
        float worst = 0.0f;
        for (int i = 1; i < out->numSamples(); ++i)
            worst = std::max(worst, std::abs(out->audio.getSample(0, i) - out->audio.getSample(0, i - 1)));
        return worst;
    };
    const float smooth = 0.5f * static_cast<float>(2.0 * std::numbers::pi * 997.0 / kRate); // the sine's own steepest step
    CHECK(step(0) > 2.0f * smooth);
    CHECK(step(64) < 1.4f * smooth);
}

TEST_CASE("Edit mode: INTRO + and OUTRO + repeat whole bars", "[app][edit]")
{
    const auto t = source();
    const long long n = t->numSamples();
    const auto e = TrackEdit::whole(n);

    const auto intro = extendIntro(e, kGrid, 8);
    CHECK(intro.length() == n + (bar(8) - bar(0)));
    CHECK(intro.sourceAt(bar(8)) == bar(0)); // bars 0-8 again right after themselves
    CHECK(intro.sourceAt(bar(8) + (bar(8) - bar(0))) == bar(8));

    const auto outro = extendOutro(e, kGrid, 4);
    CHECK(outro.length() == n + (bar(40) - bar(36)));
    CHECK(outro.sourceAt(bar(40)) == bar(36));
    CHECK(outro.sourceAt(outro.length() - 1) == n - 1); // the tail after the last downbeat still ends it

    CHECK(extendIntro(e, kGrid, 64) == e); // not that many bars: nothing
    CHECK(extendOutro(TrackEdit{}, kGrid, 4) == TrackEdit{});
}

TEST_CASE("Edit mode: the palette is the track's phrases on its bars (or every 8 bars)", "[app][edit]")
{
    const auto t = source();
    const long long n = t->numSamples();
    library::StoredPhrases phrases;
    // Phrase starts a little off their bars: they snap.
    phrases.phrases = {{bar(0) / kRate + 0.01, 16, 0.3}, {bar(16) / kRate - 0.02, 16, 0.8}, {bar(32) / kRate, 8, 0.5}};
    const auto p = paletteSections(phrases, kGrid, kRate, n);
    REQUIRE(p.size() == 3);
    CHECK(p[0] == EditPiece{bar(0), bar(16)});
    CHECK(p[1] == EditPiece{bar(16), bar(32)});
    CHECK(p[2] == EditPiece{bar(32), bar(40)});

    const auto every8 = paletteSections({}, kGrid, kRate, n);
    REQUIRE(every8.size() == 5);
    CHECK(every8[4] == EditPiece{bar(32), bar(40)});
    CHECK(paletteSections({}, util::Beatgrid{}, kRate, n).empty());
}

TEST_CASE("Edit mode window: select bars, cut, undo, paste, a section, render", "[app][edit]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto t = source();
    const long long n = t->numSamples();
    EditModePanel panel(t, kGrid, {}, "Test");
    REQUIRE(panel.palette().size() == 5);

    panel.select(bar(8) + 500, bar(16) - 700); // snapped to the bars
    CHECK(panel.selectionStart() == bar(8));
    CHECK(panel.selectionEnd() == bar(16));
    panel.cut();
    CHECK(panel.edit().length() == n - (bar(16) - bar(8)));
    CHECK(panel.selectionStart() == bar(8));
    CHECK(panel.selectionEnd() == bar(8));
    panel.undo();
    CHECK(panel.edit() == TrackEdit::whole(n));
    panel.redo();
    CHECK(panel.edit().length() == n - (bar(16) - bar(8)));

    panel.select(0, 0);
    panel.paste(); // the cut bars at the very start
    CHECK(panel.edit().length() == n);
    CHECK(panel.edit().sourceAt(0) == bar(8));

    panel.select(bar(4), bar(4)); // the output's bar line nearest that
    panel.insertSection(0);       // bars 0-8 of the source
    CHECK(panel.edit().length() == n + (bar(8) - bar(0)));
    CHECK(panel.selectionEnd() - panel.selectionStart() == bar(8) - bar(0)); // selected: what went in
    CHECK(panel.edit().sourceAt(panel.selectionStart()) == bar(0));

    panel.setBars(4);
    const auto before = panel.edit().length();
    panel.extend(true);
    CHECK(panel.edit().length() == before + (bar(4) - bar(0)));

    std::optional<TrackEdit> rendered;
    panel.onRender = [&](const TrackEdit& e) { rendered = e; };
    panel.render();
    REQUIRE(rendered.has_value());
    CHECK(*rendered == panel.edit());
    checkRender(*t, *rendered, 64);

    // Keys.
    panel.select(bar(2), bar(3));
    const auto selected = panel.selectionEnd() - panel.selectionStart();
    CHECK(std::abs(static_cast<double>(selected) - kBar) < 2.0); // one bar of the output
    CHECK(panel.keyPressed(juce::KeyPress(juce::KeyPress::deleteKey)));
    CHECK(panel.edit().length() == before + (bar(4) - bar(0)) - selected);
    CHECK(panel.keyPressed(juce::KeyPress('z', juce::ModifierKeys::ctrlModifier, 0)));
    CHECK(panel.edit().length() == before + (bar(4) - bar(0)));
}

// Hidden (run by name): the window drawn to the PNG named by DEVILDJ_SNAPSHOT, to look at the layout.
TEST_CASE("Edit mode window: snapshot", "[.][snapshot]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    auto t = source();
    juce::Random random(7);
    for (int i = 0; i < t->numSamples(); ++i) // louder on each beat, quieter in bars 16-24 (a breakdown)
    {
        const double beat = kGrid.beatAt(i);
        const double env = std::exp(-6.0 * (beat - std::floor(beat))) * (beat >= 64 && beat < 96 ? 0.3 : 0.9);
        const float v = static_cast<float>(env * (random.nextFloat() * 2.0 - 1.0));
        t->audio.setSample(0, i, v);
        t->audio.setSample(1, i, v);
    }
    library::StoredPhrases phrases;
    phrases.phrases = {{bar(0) / kRate, 16, 0.3}, {bar(16) / kRate, 8, 0.3}, {bar(24) / kRate, 16, 0.8}};
    EditModePanel panel(t, kGrid, phrases, "Artist - Test track");
    panel.select(bar(16), bar(24));
    panel.cut();
    panel.setBars(4);
    panel.extend(false);
    panel.select(bar(4), bar(8));
    panel.setStatus("Copied 0:07.6");
    const auto file = juce::File(juce::SystemStats::getEnvironmentVariable("DEVILDJ_SNAPSHOT", ""));
    if (file == juce::File())
        return;
    const auto image = panel.createComponentSnapshot(panel.getLocalBounds());
    juce::FileOutputStream out(file);
    out.setPosition(0);
    out.truncate();
    juce::PNGImageFormat().writeImageToStream(image, out);
}
