#include "MidiClockPanel.h"
#include "ui/Theme.h"

namespace devildj::app
{

namespace
{
const juce::Colour& kBackground = ::devildj::ui::theme::ground;
const juce::Colour& kText = ::devildj::ui::theme::text;
const juce::Colour& kDim = ::devildj::ui::theme::dim;
using Mode = MidiClockSettings::Mode;
} // namespace

MidiClockPanel::MidiClockPanel(MidiClockSettings s)
    : settings(std::move(s))
{
    mode.addItem("Off", 1);
    mode.addItem("Send the master clock (to a DAW, a drum machine...)", 2);
    mode.addItem("Follow another app's clock (its tempo)", 3);
    mode.setSelectedId(static_cast<int>(settings.mode) + 1, juce::dontSendNotification);
    mode.onChange = [this]
    {
        settings.mode = static_cast<Mode>(std::max(0, mode.getSelectedId() - 1));
        changed();
    };
    addAndMakeVisible(mode);

    output.setTextWhenNoChoicesAvailable("No MIDI output (a virtual port, e.g. Windows MIDI Services' loopback)");
    output.setTooltip("Where the clock goes; to reach a DAW on this PC, a virtual MIDI port it listens to");
    output.onChange = [this]
    {
        settings.output = output.getText();
        changed();
    };
    addAndMakeVisible(output);

    offset.setRange(-100.0, 100.0, 1.0);
    offset.setValue(settings.offsetMs, juce::dontSendNotification);
    offset.setTextValueSuffix(" ms");
    offset.setTooltip("Later (+) or earlier (-) than the sound you hear: move it until the DAW's beat sits on the decks'");
    offset.onValueChange = [this]
    {
        settings.offsetMs = offset.getValue();
        changed();
    };
    addAndMakeVisible(offset);

    followDecks.setToggleState(settings.followDecks, juce::dontSendNotification);
    followDecks.setColour(juce::ToggleButton::textColourId, kText);
    followDecks.onClick = [this]
    {
        settings.followDecks = followDecks.getToggleState();
        changed();
    };
    addAndMakeVisible(followDecks);

    start.setTooltip("MIDI Start at the next downbeat (the other app's bar 1 is that downbeat)");
    stop.setTooltip("MIDI Stop now");
    start.onClick = [this]
    {
        if (onStart)
            onStart();
    };
    stop.onClick = [this]
    {
        if (onStop)
            onStop();
    };
    addAndMakeVisible(start);
    addAndMakeVisible(stop);

    updateEnabled();
    startTimerHz(10);
    setSize(560, 240);
}

MidiClockPanel::~MidiClockPanel() = default;

void MidiClockPanel::refreshOutputs()
{
    output.clear(juce::dontSendNotification);
    const auto names = outputNames ? outputNames() : juce::StringArray{};
    for (int i = 0; i < names.size(); ++i)
        output.addItem(names[i], i + 1);
    if (const int i = names.indexOf(settings.output); i >= 0)
        output.setSelectedId(i + 1, juce::dontSendNotification);
    else if (settings.output.isNotEmpty())
        output.setText(settings.output + " (not plugged in)", juce::dontSendNotification);
}

void MidiClockPanel::changed()
{
    updateEnabled();
    if (onChanged)
        onChanged(settings);
}

void MidiClockPanel::updateEnabled()
{
    const bool send = settings.mode == Mode::Send;
    output.setEnabled(send);
    offset.setEnabled(send);
    followDecks.setEnabled(send);
    start.setEnabled(send);
    stop.setEnabled(send);
}

void MidiClockPanel::timerCallback()
{
    if (output.getNumItems() == 0 && outputNames)
        refreshOutputs();
    const auto text = status ? status() : juce::String();
    if (text != statusText)
    {
        statusText = text;
        repaint();
    }
}

void MidiClockPanel::resized()
{
    auto area = getLocalBounds().reduced(12);
    const auto row = [&](int h)
    {
        auto r = area.removeFromTop(h);
        area.removeFromTop(8);
        return r;
    };
    auto r = row(26);
    r.removeFromLeft(80);
    mode.setBounds(r);
    r = row(26);
    r.removeFromLeft(80);
    output.setBounds(r);
    r = row(26);
    r.removeFromLeft(80);
    offset.setBounds(r);
    followDecks.setBounds(row(26));
    r = row(28);
    start.setBounds(r.removeFromLeft(90));
    r.removeFromLeft(8);
    stop.setBounds(r.removeFromLeft(90));
}

void MidiClockPanel::paint(juce::Graphics& g)
{
    g.fillAll(kBackground);
    g.setFont(juce::FontOptions(13.0f));
    g.setColour(kDim);
    auto area = getLocalBounds().reduced(12);
    for (const auto* label : {"MIDI clock", "Output", "Offset"})
    {
        g.drawText(label, area.removeFromTop(26).removeFromLeft(76), juce::Justification::centredLeft);
        area.removeFromTop(8);
    }
    g.setColour(kText);
    g.drawText(statusText, getLocalBounds().reduced(12).removeFromBottom(24), juce::Justification::centredLeft, true);
}

} // namespace devildj::app
