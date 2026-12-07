#pragma once

#include "engine/EngineState.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <functional>

namespace devildj::ui
{

// P8-12: a deck's VOCAL fader - the singer's level from the separated vocal stem, on its own big control:
//
//   [ VOCAL  ███████░░░  70 % ] [ ▼ FADE ] [ 2 BARS ]
//
//   drag / click on the fader   the vocal level (0 .. 100 %); double-click = 100 %; wheel = steps of 5 %
//   FADE (or Alt+V / Alt+/)     the vocal fades out over the bars shown, in time with the deck's tempo; pressed
//                               again it comes back to where it was (pressed mid-fade: turns round)
//   BARS                        1, 2, 4 or 8 bars (click: longer, right-click: shorter)
// Without stems the fader is dimmed and says why (separating n %, or no stems / no model).
class VocalFader final : public juce::Component, public juce::SettableTooltipClient
{
public:
    static constexpr std::array<int, 4> kBarChoices{1, 2, 4, 8};
    static constexpr float kSilent = 0.02f; // at or below: the vocal counts as out (a fade brings it back)

    std::function<void(float level)> onLevel;           // a level set by hand (at once)
    std::function<void(float target, int bars)> onFade; // a timed fade to target over bars

    void setState(const engine::DeckState& state); // from the deck's refresh, every frame
    void setStatus(const juce::String& text);      // why there are no stems yet ("separating 35 %"); "" = none

    int bars() const noexcept { return kBarChoices[static_cast<std::size_t>(barsIndex)]; }
    void setBars(int bars);
    void cycleBars(int direction);

    // FADE: out when the vocal is up, back in when it's out; a second press during a fade turns it round.
    float fadeTarget() const noexcept;
    void fade();
    float restoreLevel() const noexcept { return restore; }

    enum class Part
    {
        None,
        Fader,
        Fade,
        Bars,
    };
    Part partAt(float x) const noexcept; // public for tests
    juce::Rectangle<float> partBounds(Part part) const noexcept;
    float levelAt(float x) const noexcept; // the fader's level under x

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

private:
    void setByHand(float value);
    bool loaded = false, fading = false, fadingOut = false;
    float level = 1.0f, restore = 1.0f;
    int barsIndex = 1; // 2 bars
    juce::String status;
    Part pressed = Part::None;
};

} // namespace devildj::ui
