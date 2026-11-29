#pragma once

#include "matcher/SmartSort.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <optional>
#include <vector>

namespace devildj::library
{
class Connection;
}

namespace devildj::app
{

// One Smart Sort run (P7-08): the playlist's analyzed tracks ordered, the rest after them as they were.
struct SmartSortOutput
{
    struct Row
    {
        std::int64_t id = 0;
        juce::String title, artist;
        std::optional<double> energy;
        int key = -1;
    };
    std::vector<Row> rows;                 // the analyzed tracks, sorted
    std::vector<std::int64_t> trackIds;    // the whole new playlist: rows, then the others
    int unsorted = 0;                      // not analyzed (or a second copy): at the end, in their order
    matcher::SortResult result;
    double seconds = 0.0;
    juce::String error;
};

// Loads the playlist (unique analyzed tracks in its order, so "keep the first" keeps its first), scores every
// transition and sorts. Any thread with its own reader connection.
SmartSortOutput runSmartSort(library::Connection& db, std::int64_t playlistId, const matcher::Weights& weights,
                             const matcher::SortOptions& options);

// The flow view: the energy line against the arc (dragging on it draws a custom arc), the keys along the bottom,
// one bar per transition (its score) with the weakest ones in red.
class FlowView final : public juce::Component
{
public:
    std::function<void(const matcher::EnergyArc&)> onArcDrawn;
    void setArc(const matcher::EnergyArc& arc);
    void setResult(const SmartSortOutput* output); // null: none yet
    const matcher::EnergyArc& arc() const noexcept { return currentArc; }
    // A point of the custom curve set from a position on the plot (a click or drag; the arc becomes Custom).
    void drawAt(juce::Point<float> at);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;

private:
    juce::Rectangle<float> plot() const;
    matcher::EnergyArc currentArc;
    const SmartSortOutput* output = nullptr;
    std::vector<int> weakest;
};

// The Smart Sort window: the arc, "keep the first track", SORT (on a worker, via onSort), the flow view, the
// weakest transitions, SAVE AS NEW PLAYLIST (onSave; the original playlist is never changed).
class SmartSortPanel final : public juce::Component
{
public:
    SmartSortPanel(juce::String playlistName, int trackCount);
    ~SmartSortPanel() override;

    std::function<void(const matcher::SortOptions&)> onSort;
    std::function<void(const SmartSortOutput&)> onSave;

    void setResult(SmartSortOutput output);
    void setStatus(const juce::String& text);
    matcher::SortOptions options() const;
    const std::optional<SmartSortOutput>& result() const noexcept { return output; }

    juce::ComboBox& arcBox() noexcept { return arcChoice; }
    juce::TextButton& sortButton() noexcept { return sort; }
    juce::TextButton& saveButton() noexcept { return save; }
    FlowView& flow() noexcept { return flowView; }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    juce::String name;
    int count = 0;
    juce::ComboBox arcChoice;
    juce::ToggleButton keepFirst{"Keep the first track first"};
    juce::TextButton sort{"SORT"}, save{"SAVE AS NEW PLAYLIST"};
    FlowView flowView;
    juce::TextEditor weakList;
    std::optional<SmartSortOutput> output;
    juce::String status;
};

} // namespace devildj::app
