#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace devildj::app
{

// What the app keeps of MIDI clock (P7-05).
struct MidiClockSettings
{
    enum class Mode
    {
        Off,
        Send,   // the master clock out to `output`
        Follow, // the master tempo from incoming clock
    };
    Mode mode = Mode::Off;
    juce::String output;     // a MIDI output's name
    double offsetMs = 0.0;   // + = later, - = earlier (the other app's own latency)
    bool followDecks = true; // Start at the next downbeat when a deck leads the clock, Stop when it stops
};

// Options > MIDI clock (P7-05): send the master clock to another app (a DAW, a drum machine) through a MIDI
// output, or follow another app's clock. START / STOP send the transport by hand; the status line says what is
// going on. Changes apply at once; onChanged lets the app save them.
class MidiClockPanel final : public juce::Component, private juce::Timer
{
public:
    explicit MidiClockPanel(MidiClockSettings settings);
    ~MidiClockPanel() override;

    std::function<void(const MidiClockSettings&)> onChanged;
    std::function<void()> onStart, onStop;
    std::function<juce::String()> status; // the line under the settings, refreshed 10 times a second
    std::function<juce::StringArray()> outputNames;

    const MidiClockSettings& current() const noexcept { return settings; }
    void refreshOutputs();

    juce::ComboBox& modeBox() noexcept { return mode; }
    juce::ComboBox& outputBox() noexcept { return output; }
    juce::Slider& offsetSlider() noexcept { return offset; }

    void resized() override;
    void paint(juce::Graphics& g) override;

private:
    void timerCallback() override;
    void changed();
    void updateEnabled();

    MidiClockSettings settings;
    juce::ComboBox mode, output;
    juce::Slider offset{juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight};
    juce::ToggleButton followDecks{"Start / stop with the decks (Start at the next downbeat)"};
    juce::TextButton start{"START"}, stop{"STOP"};
    juce::String statusText;
};

} // namespace devildj::app
