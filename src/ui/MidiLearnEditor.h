#pragma once

#include "ui/MidiMap.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <vector>

namespace devildj::ui
{

// MIDI Learn (P7-02): every action and every knob / fader in one list (a filter box above it) with the MIDI control
// bound to it. Pick a row, LEARN, move a control on the device: bound (and taken from whatever had it). CLEAR,
// SOFT TAKEOVER, a preset, LOAD / SAVE mapping files. Works on the app's live map: a change applies straight away
// (the app saves it). Mouse, touch and the keyboard.
class MidiLearnEditor final : public juce::Component, private juce::ListBoxModel, private juce::Timer
{
public:
    explicit MidiLearnEditor(MidiMap& map);
    ~MidiLearnEditor() override;

    std::function<void()> onLoadFile;  // the app asks for a file and loads it into the map
    std::function<void()> onSaveFile;  // the app asks for a file name and writes the map
    std::function<juce::String()> devices; // "MIDI in: X, Y" for the status line

    void setFilter(const juce::String& text);
    void selectTarget(const MidiTarget& target);
    std::optional<MidiTarget> selected() const;
    void beginLearn();
    int visibleRows() const noexcept { return static_cast<int>(shown.size()); }
    const juce::String& message() const noexcept { return status; }
    void refresh(); // the map changed

    void resized() override;
    void paint(juce::Graphics& g) override;

    juce::TextButton& learnButton() noexcept { return learn; }
    juce::TextButton& clearButton() noexcept { return clear; }
    juce::ToggleButton& softTakeoverButton() noexcept { return soft; }
    juce::ComboBox& presetBox() noexcept { return preset; }

private:
    int getNumRows() override { return static_cast<int>(shown.size()); }
    void paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool selectedRow) override;
    void selectedRowsChanged(int lastRowSelected) override;
    void timerCallback() override; // the learn indicator and the device line
    void refilter();

    MidiMap& map;
    std::vector<MidiTarget> all, shown;
    juce::TextEditor filter;
    juce::ListBox list{"MIDI targets", this};
    juce::TextButton learn{"LEARN"}, clear{"CLEAR"}, loadButton{"LOAD..."}, saveButton{"SAVE..."};
    juce::ToggleButton soft{"Soft takeover"};
    juce::ComboBox preset;
    juce::String status, deviceLine;
};

} // namespace devildj::ui
