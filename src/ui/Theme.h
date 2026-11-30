#pragma once

// Devil-DJ's look (P8-01, the owner's choice: "Graphite"): neutral greys so the waveforms and the music do the
// talking, one red accent from the icon, gold for highlights, Segoe UI for all text. Two themes, dark (default)
// and light (daylight gigs), chosen at start (Options > Theme) before any window is built.
//
// The colours are named roles. The UI's files refer to them by reference (`const juce::Colour& kText =
// theme::text;`), so whatever a file draws follows the theme without copying a value at static-init time.
// Message thread; apply() runs once, before the UI exists.

#include <juce_gui_basics/juce_gui_basics.h>

namespace devildj::ui::theme
{

enum class Mode
{
    Dark,
    Light,
};

// Surfaces, back to front.
inline juce::Colour ground{0xff141418}; // the window
inline juce::Colour panel{0xff1c1c22};  // panels, dialogs, menus
inline juce::Colour raised{0xff26262e}; // buttons, rows, raised controls
inline juce::Colour well{0xff0e0e12};   // sunken: waveform wells, plots
inline juce::Colour line{0xff34343e};   // outlines, dividers
// Text.
inline juce::Colour text{0xffececf1};
inline juce::Colour soft{0xffc9c9d2};   // secondary text
inline juce::Colour dim{0xff9a9aa6};    // labels, hints (4.5:1 on ground)
inline juce::Colour ink{0xffffffff};    // translucent overlays on waveforms (beat lines, playheads)
// Accents.
inline juce::Colour accent{0xffe0383e}; // the icon's red: what plays, what's on, record
inline juce::Colour gold{0xfff0b23c};   // highlights, selection, cue
inline juce::Colour amber{0xfff0a030};
inline juce::Colour green{0xff3cc46a};  // ok, loops, mix in
inline juce::Colour blue{0xff4a8fc0};
// Decks (A red, B blue: different in lightness too; C gold, D green).
inline juce::Colour deckA{0xffe0483c};
inline juce::Colour deckB{0xff4aa8e0};
inline juce::Colour deckC{0xffe8b23c};
inline juce::Colour deckD{0xff5fc38a};
inline juce::Colour tintA{0xff5a2020}; // deck A / B tints behind keys and labels
inline juce::Colour tintB{0xff1f3550};
// The 3-band waveform.
inline juce::Colour bandLow{0xffe0483c};
inline juce::Colour bandMid{0xfff0a030};
inline juce::Colour bandHigh{0xffd8e4f0};

inline Mode current = Mode::Dark;

// Sets every role for `mode`. Call before the UI is built.
inline void apply(Mode mode)
{
    current = mode;
    if (mode == Mode::Light)
    {
        ground = juce::Colour(0xfff4f4f6);
        panel = juce::Colour(0xffffffff);
        raised = juce::Colour(0xffe6e6ec);
        well = juce::Colour(0xffebebef);
        line = juce::Colour(0xffcfcfd8);
        text = juce::Colour(0xff18181c);
        soft = juce::Colour(0xff3c3c44);
        dim = juce::Colour(0xff5e5e68);
        ink = juce::Colour(0xff000000);
        accent = juce::Colour(0xffc62a30);
        gold = juce::Colour(0xffa86a00);
        amber = juce::Colour(0xffb8660c);
        green = juce::Colour(0xff1f8a4c);
        blue = juce::Colour(0xff1d6fa3);
        deckA = juce::Colour(0xffc62a30);
        deckB = juce::Colour(0xff14507a); // darker than deck A, not only bluer
        deckC = juce::Colour(0xffa86a00);
        deckD = juce::Colour(0xff1f8a4c);
        tintA = juce::Colour(0xfff3d3d4);
        tintB = juce::Colour(0xffd0e2ef);
        bandLow = juce::Colour(0xffc62a30);
        bandMid = juce::Colour(0xffb8660c);
        bandHigh = juce::Colour(0xff6a7788);
        return;
    }
    ground = juce::Colour(0xff141418);
    panel = juce::Colour(0xff1c1c22);
    raised = juce::Colour(0xff26262e);
    well = juce::Colour(0xff0e0e12);
    line = juce::Colour(0xff34343e);
    text = juce::Colour(0xffececf1);
    soft = juce::Colour(0xffc9c9d2);
    dim = juce::Colour(0xff9a9aa6);
    ink = juce::Colour(0xffffffff);
    accent = juce::Colour(0xffe0383e);
    gold = juce::Colour(0xfff0b23c);
    amber = juce::Colour(0xfff0a030);
    green = juce::Colour(0xff3cc46a);
    blue = juce::Colour(0xff4a8fc0);
    deckA = juce::Colour(0xffe0483c);
    deckB = juce::Colour(0xff4aa8e0);
    deckC = juce::Colour(0xffe8b23c);
    deckD = juce::Colour(0xff5fc38a);
    tintA = juce::Colour(0xff5a2020);
    tintB = juce::Colour(0xff1f3550);
    bandLow = juce::Colour(0xffe0483c);
    bandMid = juce::Colour(0xfff0a030);
    bandHigh = juce::Colour(0xffd8e4f0);
}

// JUCE's own widgets (menus, combo boxes, scroll bars, text editors, dialogs) in the theme's colours.
inline juce::LookAndFeel_V4::ColourScheme colourScheme()
{
    using U = juce::LookAndFeel_V4::ColourScheme::UIColour;
    juce::LookAndFeel_V4::ColourScheme s = juce::LookAndFeel_V4::getDarkColourScheme();
    s.setUIColour(U::windowBackground, ground);
    s.setUIColour(U::widgetBackground, raised);
    s.setUIColour(U::menuBackground, panel);
    s.setUIColour(U::outline, line);
    s.setUIColour(U::defaultText, text);
    s.setUIColour(U::defaultFill, accent);
    s.setUIColour(U::highlightedText, juce::Colours::white);
    s.setUIColour(U::highlightedFill, accent);
    s.setUIColour(U::menuText, text);
    return s;
}

// The UI's font: Segoe UI, built into Windows (nothing shipped or licensed).
inline constexpr const char* kFontName = "Segoe UI";

} // namespace devildj::ui::theme
