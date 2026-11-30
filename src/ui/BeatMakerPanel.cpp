#include "ui/BeatMakerPanel.h"
#include "ui/Theme.h"

#include <algorithm>

namespace devildj::ui
{

namespace
{
const juce::Colour& kBackground = ::devildj::ui::theme::ground;
const juce::Colour& kPanel = ::devildj::ui::theme::panel;
const juce::Colour& kText = ::devildj::ui::theme::text;
const juce::Colour& kAccent = ::devildj::ui::theme::accent;

// Roughly how many bytes a project copy holds (the history's budget is counted in these).
int projectBytes(const beatmaker::Project& p)
{
    std::size_t n = sizeof(beatmaker::Project) + p.unknown.size();
    for (const auto& pat : p.patterns)
    {
        n += pat.unknown.size();
        for (const auto& d : pat.drums)
            n += sizeof(d) + d.steps.size() * sizeof(beatmaker::Step) + d.sound.params.size() * 48 + d.unknown.size();
        for (const auto& s : pat.synths)
            n += sizeof(s) + s.notes.size() * sizeof(beatmaker::Note) + s.preset.params.size() * 48 + s.unknown.size();
    }
    return static_cast<int>(std::min<std::size_t>(n, 1u << 30));
}

// One edit: the whole project before and after (a project is a few kilobytes). Within one transaction (a drag)
// the snapshots coalesce into one: the first "before", the last "after".
class Snapshot final : public juce::UndoableAction
{
public:
    Snapshot(beatmaker::Project& target, beatmaker::Project before, beatmaker::Project after)
        : project(target)
        , was(std::move(before))
        , now(std::move(after))
    {
    }
    bool perform() override
    {
        project = now;
        return true;
    }
    bool undo() override
    {
        project = was;
        return true;
    }
    int getSizeInUnits() override { return projectBytes(was) + projectBytes(now); }
    juce::UndoableAction* createCoalescedAction(juce::UndoableAction* next) override
    {
        if (auto* later = dynamic_cast<Snapshot*>(next); later != nullptr && &later->project == &project)
            return new Snapshot(project, was, later->now);
        return nullptr;
    }

private:
    beatmaker::Project& project;
    beatmaker::Project was, now;
};
} // namespace

BeatMakerPanel::BeatMakerPanel()
{
    for (auto* b : {&drumsTab, &synthTab})
    {
        b->setColour(juce::TextButton::buttonColourId, kPanel);
        b->setColour(juce::TextButton::buttonOnColourId, kAccent);
        b->setColour(juce::TextButton::textColourOffId, kText);
        b->setWantsKeyboardFocus(false);
        addAndMakeVisible(*b);
    }
    drumsTab.setTooltip("The drum tracks' step grid (Tab switches)");
    synthTab.setTooltip("The synth tracks' piano roll (Tab switches)");
    drumsTab.onClick = [this] { showView(0); };
    synthTab.onClick = [this] { showView(1); };
    addAndMakeVisible(stepGrid);
    addChildComponent(pianoRoll);
    stepGrid.onChanged = [this] { record(); };
    pianoRoll.onChanged = [this] { record(); };
    stepGrid.onPattern = [this](int p)
    {
        pianoRoll.setPattern(p);
        // A pattern shown for the first time got its 8 rows: part of the state, not an edit of its own.
        if (project != nullptr)
            snapshot = *project;
        if (onPatternShown)
            onPatternShown(p);
    };
    stepGrid.onPlayStop = [this]
    {
        if (onPlayStop)
            onPlayStop();
    };
    showView(0);
}

void BeatMakerPanel::setProject(beatmaker::Project* p)
{
    project = p;
    stepGrid.setProject(p);
    pianoRoll.setProject(p);
    pianoRoll.setPattern(stepGrid.pattern());
    projectReplaced();
}

void BeatMakerPanel::projectReplaced()
{
    undo.clearUndoHistory();
    if (project != nullptr)
        snapshot = *project;
    dragging = false;
}

void BeatMakerPanel::edit(const std::function<void(beatmaker::Project&)>& change)
{
    if (project == nullptr)
        return;
    dragging = false;
    change(*project);
    record();
}

void BeatMakerPanel::record()
{
    if (project == nullptr || *project == snapshot)
        return;
    // A drag is one step: a new transaction when it starts, the rest merged into it.
    const bool drag = stepGrid.isDragging() || pianoRoll.isDragging();
    const int gesture = stepGrid.gesture() + pianoRoll.gesture();
    if (!drag || !dragging || gesture != lastGesture)
        undo.beginNewTransaction();
    dragging = drag;
    lastGesture = gesture;
    undo.perform(new Snapshot(*project, snapshot, *project));
    snapshot = *project;
    if (onChanged)
        onChanged();
}

void BeatMakerPanel::afterHistory()
{
    dragging = false;
    stepGrid.modelChanged();
    pianoRoll.modelChanged();
    if (project != nullptr) // after the views (a pattern shown first fills in its rows): not an edit of its own
        snapshot = *project;
    if (onChanged)
        onChanged();
}

bool BeatMakerPanel::undoLast()
{
    if (!undo.undo())
        return false;
    afterHistory();
    return true;
}

bool BeatMakerPanel::redoLast()
{
    if (!undo.redo())
        return false;
    afterHistory();
    return true;
}

void BeatMakerPanel::showView(int v)
{
    shownView = v == 1 ? 1 : 0;
    stepGrid.setVisible(shownView == 0);
    pianoRoll.setVisible(shownView == 1);
    drumsTab.setToggleState(shownView == 0, juce::dontSendNotification);
    synthTab.setToggleState(shownView == 1, juce::dontSendNotification);
    if (isShowing())
        (shownView == 0 ? static_cast<juce::Component&>(stepGrid) : pianoRoll).grabKeyboardFocus();
}

bool BeatMakerPanel::perform(GlobalAction a)
{
    using GA = GlobalAction;
    switch (a)
    {
        case GA::BeatMakerUndo:
            undoLast();
            return true;
        case GA::BeatMakerRedo:
            redoLast();
            return true;
        case GA::BeatMakerView:
            showView(1 - shownView);
            return true;
        default:
            break;
    }
    // A key press is its own undo step even if a drag is somehow still marked.
    dragging = false;
    if (shownView == 0)
        return stepGrid.perform(a);
    // Pattern keys and start / stop work the same in both views (through the grid, which owns the pattern).
    const int ai = static_cast<int>(a);
    if ((ai >= static_cast<int>(GA::BeatMakerPattern1) && ai <= static_cast<int>(GA::BeatMakerPattern8)) ||
        a == GA::BeatMakerStartStop || a == GA::BeatMakerLength || a == GA::BeatMakerSwingDown || a == GA::BeatMakerSwingUp)
        return stepGrid.perform(a);
    if (a == GA::BeatMakerCopy || a == GA::BeatMakerPaste)
    {
        auto* t = pianoRoll.current();
        if (a == GA::BeatMakerCopy && t != nullptr)
            noteClipboard = t->notes;
        else if (a == GA::BeatMakerPaste && !noteClipboard.empty() && project != nullptr)
        {
            pianoRoll.ensureCurrent().notes = noteClipboard;
            record();
            pianoRoll.modelChanged();
        }
        return true;
    }
    return pianoRoll.perform(a);
}

void BeatMakerPanel::resized()
{
    auto area = getLocalBounds();
    auto tabs = area.removeFromLeft(64).reduced(2);
    drumsTab.setBounds(tabs.removeFromTop(40).reduced(1));
    synthTab.setBounds(tabs.removeFromTop(40).reduced(1));
    stepGrid.setBounds(area);
    pianoRoll.setBounds(area);
}

void BeatMakerPanel::paint(juce::Graphics& g)
{
    g.fillAll(kBackground);
}

} // namespace devildj::ui
