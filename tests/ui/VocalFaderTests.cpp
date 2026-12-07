// P8-12: a deck's VOCAL fader - the level by hand, FADE out / back over 1-8 bars, nothing without stems.

#include "ui/DeckView.h"
#include "ui/VocalFader.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <vector>

using devildj::ui::VocalFader;

namespace
{
juce::MouseEvent event(VocalFader& f, juce::Point<float> pos, juce::ModifierKeys mods = {})
{
    return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), pos, mods, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                            &f, &f, juce::Time::getCurrentTime(), pos, juce::Time::getCurrentTime(), 1, false);
}

struct Rig
{
    juce::ScopedJuceInitialiser_GUI gui;
    VocalFader fader;
    std::vector<float> levels;
    struct Fade
    {
        float target;
        int bars;
    };
    std::vector<Fade> fades;
    devildj::engine::DeckState state;
    Rig()
    {
        fader.setBounds(0, 0, 420, 30);
        fader.onLevel = [this](float v) { levels.push_back(v); };
        fader.onFade = [this](float t, int b) { fades.push_back({t, b}); };
        state.stemsLoaded = true;
        fader.setState(state);
    }
    void engineAt(float level, bool fading)
    {
        state.stemLevel[3] = level;
        state.stemFading = fading ? 0x08 : 0;
        fader.setState(state);
    }
    void click(VocalFader::Part part, juce::ModifierKeys mods = {})
    {
        const auto p = fader.partBounds(part).getCentre();
        fader.mouseDown(event(fader, p, mods));
    }
};
} // namespace

TEST_CASE("Vocal fader: parts, and the level from where you click or drag", "[ui][stems][vocalfade]")
{
    Rig r;
    using P = VocalFader::Part;
    for (const auto p : {P::Fader, P::Fade, P::Bars})
        CHECK(r.fader.partAt(r.fader.partBounds(p).getCentreX()) == p);
    CHECK(r.fader.partBounds(P::Fader).getRight() < r.fader.partBounds(P::Fade).getX());
    CHECK(r.fader.partBounds(P::Bars).getRight() == 420.0f);

    const auto fader = r.fader.partBounds(P::Fader);
    const float y = fader.getCentreY();
    r.fader.mouseDown(event(r.fader, {fader.getRight() - 1.0f, y}));
    REQUIRE(r.levels.size() == 1);
    CHECK(r.levels.back() == 1.0f);
    r.fader.mouseDrag(event(r.fader, {fader.getX() + 2.0f, y})); // over the label: the far left is 0
    CHECK(r.levels.back() == 0.0f);
    const float mid = r.fader.levelAt(fader.getRight() - 40.0f);
    CHECK(mid > 0.5f);
    CHECK(mid < 1.0f);
    r.fader.mouseDoubleClick(event(r.fader, {fader.getCentreX(), y}));
    CHECK(r.levels.back() == 1.0f);
}

TEST_CASE("Vocal fader: FADE takes the vocal out, then back to where it was", "[ui][stems][vocalfade]")
{
    Rig r;
    r.engineAt(0.7f, false);
    r.fader.mouseDown(event(r.fader, {r.fader.partBounds(VocalFader::Part::Fader).getX() + 60.0f, 15.0f}));
    r.engineAt(r.levels.back(), false);
    const float before = r.levels.back();

    r.click(VocalFader::Part::Fade);
    REQUIRE(r.fades.size() == 1);
    CHECK(r.fades[0].target == 0.0f);
    CHECK(r.fades[0].bars == 2); // the default length

    r.engineAt(0.1f, true); // the engine part way
    r.engineAt(0.0f, false); // and done
    r.click(VocalFader::Part::Fade);
    REQUIRE(r.fades.size() == 2);
    CHECK(r.fades[1].target == Catch::Approx(before)); // back where it was, not 100 %
}

TEST_CASE("Vocal fader: FADE again mid-fade turns it round", "[ui][stems][vocalfade]")
{
    Rig r;
    r.engineAt(1.0f, false);
    r.click(VocalFader::Part::Fade);
    r.engineAt(0.4f, true); // going down
    r.click(VocalFader::Part::Fade);
    REQUIRE(r.fades.size() == 2);
    CHECK(r.fades[1].target == 1.0f); // back up
    r.engineAt(0.6f, true); // going up
    r.click(VocalFader::Part::Fade);
    CHECK(r.fades.back().target == 0.0f); // down again
}

TEST_CASE("Vocal fader: the fade length, and nothing without stems", "[ui][stems][vocalfade]")
{
    Rig r;
    CHECK(r.fader.bars() == 2);
    r.click(VocalFader::Part::Bars);
    CHECK(r.fader.bars() == 4);
    r.click(VocalFader::Part::Bars);
    CHECK(r.fader.bars() == 8);
    r.click(VocalFader::Part::Bars);
    CHECK(r.fader.bars() == 1);
    r.click(VocalFader::Part::Bars, juce::ModifierKeys::rightButtonModifier); // right-click: shorter
    CHECK(r.fader.bars() == 8);
    r.fader.setBars(4);
    r.click(VocalFader::Part::Fade);
    CHECK(r.fades.back().bars == 4);

    r.state.stemsLoaded = false;
    r.fader.setState(r.state);
    r.fader.setStatus("separating 35 %");
    const auto n = r.fades.size();
    r.click(VocalFader::Part::Fade);
    r.click(VocalFader::Part::Fader);
    CHECK(r.fades.size() == n);
    CHECK(r.levels.empty());
    CHECK(r.fader.getTooltip().contains("stems"));

    // Paints in both states without trouble.
    juce::Image img(juce::Image::ARGB, 420, 30, true);
    juce::Graphics g(img);
    r.fader.paint(g);
    r.state.stemsLoaded = true;
    r.fader.setState(r.state);
    r.fader.paint(g);
}

TEST_CASE("Vocal fader: bars to seconds at the deck's tempo", "[ui][stems][vocalfade]")
{
    devildj::engine::DeckState s;
    using devildj::ui::DeckView;
    CHECK(DeckView::barsSeconds(s, 2) == Catch::Approx(4.0)); // no grid: 120 BPM, 2 s a bar
    s.hasGrid = true;
    s.gridBpm = 128.0;
    CHECK(DeckView::barsSeconds(s, 1) == Catch::Approx(4 * 60.0 / 128.0));
    s.tempoPercent = 10.0; // played faster: shorter
    CHECK(DeckView::barsSeconds(s, 4) == Catch::Approx(16 * 60.0 / (128.0 * 1.1)));
}
