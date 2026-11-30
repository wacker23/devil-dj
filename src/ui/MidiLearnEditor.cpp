#include "ui/MidiLearnEditor.h"
#include "ui/Theme.h"

namespace devildj::ui
{

namespace
{
const juce::Colour& kBackground = ::devildj::ui::theme::ground;
const juce::Colour& kPanel = ::devildj::ui::theme::panel;
const juce::Colour& kText = ::devildj::ui::theme::text;
const juce::Colour& kDim = ::devildj::ui::theme::dim;
const juce::Colour& kAccent = ::devildj::ui::theme::accent;
} // namespace

MidiLearnEditor::MidiLearnEditor(MidiMap& m)
    : map(m)
{
    for (const auto c : allCommands())
        all.push_back(c);
    for (const auto& p : allMidiParams())
        all.push_back(p);

    filter.setTextToShowWhenEmpty("Filter (e.g. play, deck B, fader, crossfader)", kDim);
    filter.onTextChange = [this] { refilter(); };
    addAndMakeVisible(filter);
    list.setRowHeight(22);
    list.setColour(juce::ListBox::backgroundColourId, kPanel);
    addAndMakeVisible(list);
    for (auto* b : {&learn, &clear, &loadButton, &saveButton})
    {
        b->setColour(juce::TextButton::buttonColourId, kPanel);
        b->setColour(juce::TextButton::textColourOffId, kText);
        b->setWantsKeyboardFocus(false);
        addAndMakeVisible(*b);
    }
    learn.setColour(juce::TextButton::buttonColourId, kAccent.darker(0.3f));
    learn.setTooltip("Then press a pad or move a knob on your MIDI device");
    learn.onClick = [this] { beginLearn(); };
    clear.onClick = [this]
    {
        if (const auto t = selected())
        {
            map.cancelLearn();
            map.clear(*t);
            status = juce::String(midiTargetName(*t)) + ": no MIDI control";
            refresh();
        }
    };
    loadButton.onClick = [this]
    {
        if (onLoadFile)
            onLoadFile();
    };
    saveButton.onClick = [this]
    {
        if (onSaveFile)
            onSaveFile();
    };
    soft.setColour(juce::ToggleButton::textColourId, kText);
    soft.setToggleState(map.softTakeoverOn(), juce::dontSendNotification);
    soft.setTooltip("A knob only takes over once it reaches the value on screen, so the sound never jumps");
    soft.onClick = [this] { map.setSoftTakeover(soft.getToggleState()); };
    addAndMakeVisible(soft);
    preset.addItem("Preset...", 1);
    const auto names = MidiMap::presetNames();
    for (int i = 0; i < static_cast<int>(names.size()); ++i)
        preset.addItem(names[static_cast<std::size_t>(i)], i + 2);
    preset.setSelectedId(1, juce::dontSendNotification);
    preset.onChange = [this]
    {
        const int i = preset.getSelectedId() - 2;
        const auto names2 = MidiMap::presetNames();
        if (i >= 0 && i < static_cast<int>(names2.size()))
        {
            map.fromJson(MidiMap::presetJson(names2[static_cast<std::size_t>(i)]));
            status = juce::String("Loaded the preset ") + names2[static_cast<std::size_t>(i)];
            soft.setToggleState(map.softTakeoverOn(), juce::dontSendNotification);
            refresh();
        }
        preset.setSelectedId(1, juce::dontSendNotification);
    };
    addAndMakeVisible(preset);
    refilter();
    startTimerHz(4);
    timerCallback();
    setSize(720, 560);
}

MidiLearnEditor::~MidiLearnEditor()
{
    map.cancelLearn();
}

void MidiLearnEditor::refilter()
{
    const auto text = filter.getText().trim().toLowerCase();
    shown.clear();
    for (const auto& t : all)
    {
        const auto name = juce::String(midiTargetName(t)).toLowerCase();
        if (text.isEmpty() || name.contains(text) || juce::String(midiTargetKey(t)).toLowerCase().contains(text))
            shown.push_back(t);
    }
    list.updateContent();
    list.repaint();
}

void MidiLearnEditor::setFilter(const juce::String& text)
{
    filter.setText(text, true);
    refilter();
}

void MidiLearnEditor::selectTarget(const MidiTarget& target)
{
    const auto it = std::find(shown.begin(), shown.end(), target);
    if (it != shown.end())
        list.selectRow(static_cast<int>(it - shown.begin()));
}

std::optional<MidiTarget> MidiLearnEditor::selected() const
{
    const int row = list.getSelectedRow();
    if (row < 0 || row >= static_cast<int>(shown.size()))
        return std::nullopt;
    return shown[static_cast<std::size_t>(row)];
}

void MidiLearnEditor::beginLearn()
{
    const auto t = selected();
    if (!t)
    {
        status = "Pick an action or a knob first";
        repaint();
        return;
    }
    map.learn(*t);
    status = "Press a pad or move a knob for " + juce::String(midiTargetName(*t)) + " ...";
    repaint();
}

void MidiLearnEditor::refresh()
{
    list.repaint();
    repaint();
}

void MidiLearnEditor::timerCallback()
{
    if (devices)
        if (const auto line = devices(); line != deviceLine)
        {
            deviceLine = line;
            repaint();
        }
    if (!map.learningTarget() && status.endsWith("..."))
    {
        if (const auto t = selected())
            if (const auto c = map.controlFor(*t))
                status = juce::String(midiTargetName(*t)) + ": " + midiControlText(*c);
        refresh();
    }
}

void MidiLearnEditor::paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool selectedRow)
{
    if (row < 0 || row >= static_cast<int>(shown.size()))
        return;
    const auto& t = shown[static_cast<std::size_t>(row)];
    if (selectedRow)
        g.fillAll(kAccent.withAlpha(0.35f));
    g.setColour(kText);
    g.setFont(juce::FontOptions(13.0f));
    g.drawText(midiTargetName(t), 6, 0, width * 2 / 3 - 8, height, juce::Justification::centredLeft, true);
    const auto c = map.controlFor(t);
    const bool waiting = map.learningTarget() == std::optional<MidiTarget>{t};
    g.setColour(waiting ? kAccent : c ? kText : kDim);
    g.drawText(waiting ? "waiting..." : c ? juce::String(midiControlText(*c)) : juce::String("-"), width * 2 / 3, 0,
               width / 3 - 6, height, juce::Justification::centredRight, true);
}

void MidiLearnEditor::selectedRowsChanged(int)
{
    map.cancelLearn();
    if (const auto t = selected())
    {
        const auto c = map.controlFor(*t);
        status = juce::String(midiTargetName(*t)) + ": " + (c ? juce::String(midiControlText(*c)) : "no MIDI control");
    }
    refresh();
}

void MidiLearnEditor::resized()
{
    auto area = getLocalBounds().reduced(10);
    filter.setBounds(area.removeFromTop(26));
    area.removeFromTop(6);
    auto buttons = area.removeFromBottom(30);
    area.removeFromBottom(44); // the message and device lines
    list.setBounds(area);
    const int w = buttons.getWidth() / 7;
    learn.setBounds(buttons.removeFromLeft(w).reduced(2));
    clear.setBounds(buttons.removeFromLeft(w).reduced(2));
    soft.setBounds(buttons.removeFromLeft(w + w / 2).reduced(2));
    preset.setBounds(buttons.removeFromLeft(w + w / 2).reduced(2));
    loadButton.setBounds(buttons.removeFromLeft(w).reduced(2));
    saveButton.setBounds(buttons.removeFromLeft(w).reduced(2));
}

void MidiLearnEditor::paint(juce::Graphics& g)
{
    g.fillAll(kBackground);
    auto lines = getLocalBounds().reduced(10).removeFromBottom(74).removeFromTop(44);
    g.setFont(juce::FontOptions(13.0f));
    g.setColour(map.learningTarget() ? kAccent : kText);
    g.drawText(status, lines.removeFromTop(22), juce::Justification::centredLeft, true);
    g.setColour(kDim);
    g.drawText(deviceLine.isEmpty() ? juce::String("No MIDI device connected") : deviceLine, lines,
               juce::Justification::centredLeft, true);
}

} // namespace devildj::ui
