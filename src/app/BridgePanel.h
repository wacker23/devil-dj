#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <vector>

namespace devildj::app
{

// Bridge (P7-09): "Get me to..." - up to three ways from the playing track to the chosen one, each a row of
// tracks with every hop's score; LOAD NEXT puts the path's next track on the idle deck, SAVE AS PLAYLIST keeps it.
class BridgePanel final : public juce::Component
{
public:
    struct Path
    {
        juce::StringArray names; // from the playing track to the target
        std::vector<double> scores; // each hop's S
        double quality = 0.0;       // geometric mean of the hops
    };

    BridgePanel(juce::String from, juce::String to, std::vector<Path> paths, juce::String status);
    ~BridgePanel() override;

    std::function<void(int path)> onLoadNext, onSave;
    void setStatus(const juce::String& text);
    int pathCount() const noexcept { return static_cast<int>(paths.size()); }
    juce::TextButton& loadButton(int path) { return *loads[static_cast<std::size_t>(path)]; }
    juce::TextButton& saveButton(int path) { return *saves[static_cast<std::size_t>(path)]; }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    juce::Rectangle<int> rowArea(int index) const;
    juce::String from, to;
    std::vector<Path> paths;
    juce::String status;
    std::vector<std::unique_ptr<juce::TextButton>> loads, saves;
};

} // namespace devildj::app
