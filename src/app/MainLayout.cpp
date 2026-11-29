#include "MainLayout.h"

#include <algorithm>
#include <cmath>

namespace devildj::app
{

static void splitNextTrack(MainLayout& out, bool show)
{
    // The Next Track panel takes the browser's right side when it fits (the browser keeps at least 560 px).
    if (show && out.browser.getWidth() >= 560 + 6 + 380)
    {
        out.nextTrack = out.browser.removeFromRight(std::min(440, out.browser.getWidth() / 3 + 40));
        out.browser.removeFromRight(6);
    }
}

static void placePanel(MainLayout& out, juce::Rectangle<int> panel)
{
    auto tabs = panel.removeFromLeft(64);
    const int th = tabs.getHeight() / 4;
    for (std::size_t i = 0; i < 3; ++i)
        out.tabs[i] = tabs.removeFromTop(th).reduced(0, 1);
    out.tabs[3] = tabs.reduced(0, 1);
    panel.removeFromLeft(4);
    out.panel = panel;
}

// P7-01: A above C, B above D, the 4-channel mixer between; four lanes across below.
static MainLayout fourDeckLayout(juce::Rectangle<int> window, bool browserBig, const LayoutSizes& s, bool nextTrackPanel)
{
    MainLayout out;
    out.fourDecks = true;
    out.wavesVisible = !browserBig;
    out.panelVisible = !browserBig;
    auto area = window.reduced(12).withTrimmedBottom(18); // bottom: the build-info line
    // The decks get their compact height when what is below still fits at its least (the browser 100 px, the
    // panel, four 30 px lanes); smaller windows shrink the decks (to 150 px each), not those.
    const int stacked = 2 * s.compactDeckHeight + 6;
    const int belowLeast = browserBig ? 160 : 100 + 6 + s.panelHeight + 6 + 4 * 30 + 3 * 4 + 8;
    auto top = area.removeFromTop(std::clamp(area.getHeight() - belowLeast, 2 * 150 + 6, stacked));
    area.removeFromTop(8);
    const int mixerWidth = std::min(s.mixer4PreferredWidth, std::max(300, top.getWidth() / 3));
    const int deckWidth = std::max(200, (top.getWidth() - mixerWidth - 12) / 2);
    const int deckHeight = (top.getHeight() - 6) / 2;
    auto left = top.removeFromLeft(deckWidth);
    top.removeFromLeft(6);
    auto right = top.removeFromRight(deckWidth);
    top.removeFromRight(6);
    out.deckA = left.removeFromTop(deckHeight);
    out.deckC = left.withTrimmedTop(6).withHeight(deckHeight);
    out.deckB = right.removeFromTop(deckHeight);
    out.deckD = right.withTrimmedTop(6).withHeight(deckHeight);
    out.mixer = top;
    if (browserBig)
    {
        out.browser = area;
        splitNextTrack(out, nextTrackPanel);
        return out;
    }
    // The lanes get what the browser can spare (at least 4 x 30 px), up to 4 x 64.
    const int panelAndGaps = s.panelHeight + 6 + 6;
    const int lanes = std::clamp(area.getHeight() - panelAndGaps - s.minimumBrowserHeight, 4 * 30 + 3 * 4, 4 * 64 + 3 * 4);
    out.browser = area.removeFromBottom(std::max(100, area.getHeight() - panelAndGaps - lanes));
    splitNextTrack(out, nextTrackPanel);
    area.removeFromBottom(6);
    placePanel(out, area.removeFromBottom(s.panelHeight));
    area.removeFromBottom(6);
    const int laneHeight = (area.getHeight() - 3 * 4) / 4;
    for (auto* lane : {&out.waveA, &out.waveB, &out.waveC, &out.waveD})
    {
        *lane = area.removeFromTop(laneHeight);
        area.removeFromTop(4);
    }
    return out;
}

MainLayout computeLayout(juce::Rectangle<int> window, WaveLayout layout, bool browserBig, const LayoutSizes& s,
                         bool nextTrackPanel, bool fourDecks)
{
    if (fourDecks)
        return fourDeckLayout(window, browserBig, s, nextTrackPanel);
    MainLayout out;
    const bool vertical = layout == WaveLayout::Vertical;
    out.wavesVertical = vertical;
    out.wavesVisible = !browserBig;
    out.panelVisible = !browserBig;
    auto area = window.reduced(12).withTrimmedBottom(18); // bottom: the build-info line
    // The top row: the mixer gives up height first on short windows (down to its minimum), so what is below keeps
    // room - two ~80 px waveform rows (horizontal only), the panel and ~4 browser rows.
    const int below = (vertical ? 0 : 2 * 80 + 6) + 130 + 14 + s.panelHeight + 6;
    const int topHeight = std::clamp(area.getHeight() - below, s.mixerMinimumHeight, s.mixerPreferredHeight);
    auto top = area.removeFromTop(topHeight);
    area.removeFromTop(8);
    const int waveColumns = vertical && !browserBig ? 2 * (s.verticalWaveWidth + 6) : 0;
    const int deckWidth = std::max(200, (top.getWidth() - s.mixerPreferredWidth - 12 - waveColumns) / 2);
    const int deckHeight = std::min(s.deckMaxHeight, top.getHeight());
    out.deckA = top.removeFromLeft(deckWidth).withHeight(deckHeight);
    top.removeFromLeft(6);
    out.deckB = top.removeFromRight(deckWidth).withHeight(deckHeight);
    top.removeFromRight(6);
    if (waveColumns > 0)
    {
        out.waveA = top.removeFromLeft(s.verticalWaveWidth);
        top.removeFromLeft(6);
        out.waveB = top.removeFromRight(s.verticalWaveWidth);
        top.removeFromRight(6);
    }
    out.mixer = top;
    if (browserBig)
    {
        out.browser = area;
        splitNextTrack(out, nextTrackPanel);
        return out;
    }
    const int browserHeight =
        std::max(160, area.getHeight() - (vertical ? 0 : 2 * 100 + 12) - s.panelHeight - 6);
    out.browser = area.removeFromBottom(browserHeight);
    splitNextTrack(out, nextTrackPanel);
    area.removeFromBottom(6);
    placePanel(out, area.removeFromBottom(s.panelHeight));
    if (!vertical)
    {
        area.removeFromBottom(6);
        const int waveHeight = (area.getHeight() - 6) / 2;
        out.waveA = area.removeFromTop(waveHeight);
        area.removeFromTop(6);
        out.waveB = area.removeFromTop(waveHeight);
    }
    return out;
}

juce::AffineTransform verticalWaveTransform(juce::Rectangle<int> column)
{
    // A quarter turn clockwise maps the logical (x, y) to (-y, x); then into the column: x = 0 at its top, the logical
    // top edge (y = 0) at its right.
    return juce::AffineTransform::rotation(juce::MathConstants<float>::halfPi)
        .translated(static_cast<float>(column.getRight()), static_cast<float>(column.getY()));
}

} // namespace devildj::app
