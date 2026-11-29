#pragma once

#include "engine/AudioDeviceService.h"
#include "engine/AudioEngine.h"
#include "ui/MixerControls.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>

namespace devildj::app
{

// What the app keeps of the microphone (P7-03): the input (opened while `enabled`), talkover depth, the reducer.
struct MicSettings
{
    bool enabled = false;
    juce::String device;
    int channel = 0;
    float talkoverDepthDb = -12.0f;
    bool feedbackReducer = true;
};

// Options > Microphone (P7-03): "Use a microphone" with the input device and channel (opening it restarts the
// audio device for a moment - done here, not with MIC mid-set); MIC and CUE; the mic channel's LEVEL, TRIM and
// EQ; TALKOVER and its depth; the feedback reducer, its notches and RESET; a meter. Changes apply at once;
// onChanged lets the app save them.
class MicSettingsPanel final : public juce::Component, private juce::Timer
{
public:
    MicSettingsPanel(engine::AudioEngine& engine, engine::AudioDeviceService& audio, MicSettings settings);
    ~MicSettingsPanel() override;

    std::function<void(const MicSettings&)> onChanged;
    const MicSettings& current() const noexcept { return settings; }

    // Applies `s` to the device and the engine (also at start, without a panel).
    static void apply(const MicSettings& s, engine::AudioEngine& engine, engine::AudioDeviceService& audio);

    void resized() override;
    void paint(juce::Graphics& g) override;

    juce::ToggleButton& useMicButton() noexcept { return useMic; }
    juce::ComboBox& deviceBox() noexcept { return device; }
    juce::TextButton& resetButton() noexcept { return reset; }

private:
    void timerCallback() override;
    void fillDevices();
    void fillChannels();
    void changed(bool reopen);
    void send(engine::ParamId id, double value);

    engine::AudioEngine& engine;
    engine::AudioDeviceService& audio;
    MicSettings settings;
    juce::ToggleButton useMic{"Use a microphone"}, micOn{"MIC on"}, cue{"CUE (hear it in the headphones)"},
        talkover{"TALKOVER"}, reducer{"Feedback reducer"};
    juce::ComboBox device, channel;
    juce::TextButton reset{"RESET"};
    std::unique_ptr<ui::ValueControl> level, trim, hi, mid, low, depth;
    std::unique_ptr<ui::LevelMeterView> meter;
    juce::String notchText, inputText;
};

} // namespace devildj::app
