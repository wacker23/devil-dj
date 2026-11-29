#pragma once

#include "engine/AudioEngine.h"
#include "ui/MixerControls.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

#include <array>
#include <memory>
#include <vector>

namespace devildj::ui
{

// Mixer section between the decks (P1-15): per channel (A, B) TRIM, HI / MID / LOW, FILTER, CUE, channel
// fader with a pre-fader meter; in the middle MASTER level with the master meter, headphone MIX and LEVEL;
// the crossfader along the bottom. P7-01: four channels in 4-deck mode (C A | master | B D, the way the decks
// stand), and each channel's crossfader side (A / THRU / B) on a button under its CUE. Every control sends SetParam and shows the engine's current value each
// frame (so keyboard changes and kills show up), except while the user is moving it.
class MixerView final : public juce::Component
{
public:
    explicit MixerView(engine::AudioEngine& engine);
    ~MixerView() override;

    static constexpr int kChannels = 4; // decks A-D; C and D only shown in 4-deck mode (P7-01)
    static constexpr int kPreferredWidth = 372;
    static constexpr int kPreferredWidth4 = 548; // four channels
    static constexpr int kPreferredHeight = 430; // full-size knobs and faders
    static constexpr int kMinimumHeight = 330;   // knob rows shrink, faders keep ~70 px

    void resized() override;
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override; // a right-click on MIC / TALK
    void refresh(); // pull the engine state into the controls (every frame; public for tests)
    void setFourChannels(bool on); // P7-01: show C and D
    bool showsFourChannels() const noexcept { return fourChannels; }
    // The order the channels stand in, left to right: A B, or C A B D.
    std::vector<int> columnOrder() const;
    // "A", "THRU", "B" - what a crossfader-assign button shows, and the next one a click picks (A -> THRU -> B -> A).
    static juce::String assignText(int assign);
    static int nextAssign(int assign) noexcept { return (assign + 1) % 3; }

    // Knob <-> parameter mappings (0..1 knob positions; default 0.5 = 0 dB / off).
    static double trimDb(double knob) noexcept;
    static double trimKnob(double db) noexcept;
    static double eqDb(double knob, bool isolator) noexcept; // left: EQ -26 dB / isolator kill; right: +6 dB
    static double eqKnob(double db, bool isolator) noexcept;
    static double levelDb(double knob) noexcept; // master / headphones: left = silent, centre 0 dB, right +6
    static double levelKnob(double db) noexcept;

    struct Channel
    {
        std::unique_ptr<ValueControl> trim, hi, mid, low, filter, fader;
        std::unique_ptr<juce::TextButton> cue, assign;
        std::unique_ptr<LevelMeterView> meter;
    };
    Channel& channel(int index) noexcept { return channels[static_cast<std::size_t>(index)]; }
    ValueControl& crossfader() noexcept { return *xfader; }
    // Color FX (P3-10): what the FILTER knobs do; the button opens the choice. onColorFx: the user chose one.
    juce::TextButton& colorFxButton() noexcept { return colorButton; }
    std::function<void(int type)> onColorFx;
    // Microphone (P7-03): MIC turns the mic channel on / off and TALK talkover; with no mic input open, MIC asks
    // the app to show the microphone settings (onMicSettings, also on a right-click).
    juce::TextButton& micToggle() noexcept { return micButton; }
    juce::TextButton& talkToggle() noexcept { return talkButton; }
    std::function<void()> onMicSettings;
    void toggleMic();
    void toggleTalkover();
    static juce::String colorKnobText(int type, double knob);
    ValueControl& master() noexcept { return *masterLevel; }
    ValueControl& headphoneMix() noexcept { return *cueMix; }
    ValueControl& headphoneLevel() noexcept { return *phonesLevel; }

private:
    void send(engine::ParamId id, double value);
    static void show(ValueControl& c, double v);

    engine::AudioEngine& engine;
    std::array<Channel, kChannels> channels;
    std::unique_ptr<ValueControl> xfader, masterLevel, cueMix, phonesLevel;
    std::unique_ptr<LevelMeterView> masterMeter;
    juce::TextButton colorButton{"FILTER"};
    juce::TextButton micButton{"MIC"}, talkButton{"TALK"};
    int shownColor = -1;
    std::array<juce::Rectangle<int>, kChannels> headers;
    bool fourChannels = false;
    juce::VBlankAttachment vblank;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MixerView)
};

} // namespace devildj::ui
