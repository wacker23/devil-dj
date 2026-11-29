#pragma once

#include "TrackEdit.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <vector>

namespace devildj::app
{

// Edit mode (P7-04): one track's edit timeline in its own window. The whole edit fits the width; each piece is
// tinted by where it comes from in the track (a repeat has the same colour), with the bar lines and the source's
// waveform. Drag to select whole bars, click to put the cursor on a bar line. CUT / COPY / PASTE / DELETE (also
// Ctrl+X / C / V, Delete), INTRO + / OUTRO + by the chosen bars, UNDO / REDO (Ctrl+Z / Ctrl+Y), the palette of
// the track's sections (a click puts one in at the cursor), RENDER -> onRender with the edit.
class EditModePanel final : public juce::Component
{
public:
    EditModePanel(std::shared_ptr<const engine::TrackBuffer> track, util::Beatgrid grid, library::StoredPhrases phrases,
                  juce::String name);
    ~EditModePanel() override;

    std::function<void(const TrackEdit&)> onRender;

    const TrackEdit& edit() const noexcept { return current; }
    // The selection in output samples (from == to: a cursor).
    long long selectionStart() const noexcept { return selFrom; }
    long long selectionEnd() const noexcept { return selTo; }
    void select(long long from, long long to); // snapped to bar lines
    const EditPieces& palette() const noexcept { return sections; }
    int bars() const noexcept;
    void setBars(int bars);

    // The buttons' actions (public for the tests).
    void cut();
    void copy();
    void paste();
    void remove();
    void undo();
    void redo();
    void extend(bool outro);
    void insertSection(int index);
    void render();
    bool canUndo() const noexcept { return !undoStack.empty(); }
    void setStatus(const juce::String& text);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    bool keyPressed(const juce::KeyPress& key) override;

private:
    void apply(TrackEdit next);
    void changed();
    juce::Rectangle<int> timelineArea() const;
    long long positionAt(int x) const;
    int xAt(long long out) const;
    juce::String timeText(long long samples) const;

    std::shared_ptr<const engine::TrackBuffer> track;
    util::Beatgrid grid;
    juce::String name;
    long long sourceLength = 0;
    TrackEdit current;
    std::vector<TrackEdit> undoStack, redoStack;
    EditPieces clipboard, sections;
    std::vector<long long> lines;
    long long selFrom = 0, selTo = 0, dragAnchor = 0;
    std::vector<float> peaks; // the source, max |sample| per kPeakBlock
    juce::String status;

    juce::TextButton cutButton{"CUT"}, copyButton{"COPY"}, pasteButton{"PASTE"}, deleteButton{"DELETE"},
        undoButton{"UNDO"}, redoButton{"REDO"}, introButton{"INTRO +"}, outroButton{"OUTRO +"},
        renderButton{"RENDER TO LIBRARY"};
    juce::ComboBox barsBox;
    std::vector<std::unique_ptr<juce::TextButton>> sectionButtons;
};

} // namespace devildj::app
