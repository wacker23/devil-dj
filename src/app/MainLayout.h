#pragma once

#include <juce_graphics/juce_graphics.h>

#include <array>

namespace devildj::app
{

// Where everything goes in the main window (P3-23). Pure: the window's bounds and the layout in, rectangles out
// (MainComponent applies them; tests check them).
//   Horizontal (default) - deck A | mixer | deck B on top; the FX / sampler / ... panel; the two waveforms one above
//                          the other; the browser at the bottom.
//   Vertical             - the waveforms as two tall columns beside the mixer (time running down), so the browser
//                          gets their rows.
//   browserBig (Ctrl+B)  - either layout without the waveforms and the panel: the browser takes their room.
//   fourDecks (P7-01)    - A above C on the left, B above D on the right (compact decks), the 4-channel mixer
//                          between them, four waveform lanes across (A, B, C, D); upright waveforms are 2-deck only.
enum class WaveLayout
{
    Horizontal,
    Vertical,
};

struct MainLayout
{
    juce::Rectangle<int> deckA, deckB, mixer;
    juce::Rectangle<int> waveA, waveB; // in the window; vertical ones are columns (draw them rotated)
    juce::Rectangle<int> deckC, deckD, waveC, waveD; // P7-01: empty in 2-deck mode
    bool fourDecks = false;
    bool wavesVisible = true, wavesVertical = false;
    juce::Rectangle<int> panel;                                     // FX / sampler / recorder / automix
    std::array<juce::Rectangle<int>, 4> tabs;                       // its tab buttons
    bool panelVisible = true;
    juce::Rectangle<int> browser;
    juce::Rectangle<int> nextTrack; // P3-24: the Next Track panel (empty when hidden / no room)
};

struct LayoutSizes
{
    int mixerPreferredWidth = 372;
    int mixerMinimumHeight = 330, mixerPreferredHeight = 430;
    int deckMaxHeight = 402;          // ui::DeckView::kPreferredHeight
    int panelHeight = 96;
    int verticalWaveWidth = 120;
    int compactDeckHeight = 224;     // ui::DeckView::kCompactHeight (P7-01)
    int mixer4PreferredWidth = 548;  // ui::MixerView with four channels
    int minimumBrowserHeight = 140;  // 4-deck mode: the browser keeps ~4 rows, the lanes give way
};

MainLayout computeLayout(juce::Rectangle<int> window, WaveLayout layout, bool browserBig, const LayoutSizes& sizes = {},
                         bool nextTrackPanel = false, bool fourDecks = false);

// The transform that shows a WaveformView of logical size (length x width) as a column `column` with time running
// down (a quarter turn clockwise). Give the component bounds (0, 0, column.height, column.width) and this transform.
juce::AffineTransform verticalWaveTransform(juce::Rectangle<int> column);

} // namespace devildj::app
