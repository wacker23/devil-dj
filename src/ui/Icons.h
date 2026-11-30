#pragma once

// Devil-DJ's icon set (P8-01, Graphite): line icons on a 24-unit grid, drawn with 1.6-unit rounded strokes in
// the text colour (play and record are filled). Our own drawings, no icon font or library.

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <optional>

namespace devildj::ui::icons
{

enum class Icon
{
    Play,
    Pause,
    Cue,
    Sync,
    Loop,
    Fx,
    Mic,
    Record,
    Phones,
    Settings,
};
inline constexpr int kIconCount = 10;

// The SVG path data (24 x 24 viewBox).
inline const char* pathData(Icon icon) noexcept
{
    switch (icon)
    {
        case Icon::Play: return "M8 5v14l11-7z";
        case Icon::Pause: return "M9 5v14M15 5v14";
        case Icon::Cue: return "M5 12a7 7 0 1 0 14 0a7 7 0 1 0-14 0M12 9v6";
        case Icon::Sync: return "M4 12a8 8 0 0 1 14-5M20 12a8 8 0 0 1-14 5M18 3v4h-4M6 21v-4h4";
        case Icon::Loop: return "M7 8h10a4 4 0 0 1 0 8H7a4 4 0 0 1 0-8zM14 5l3 3-3 3";
        case Icon::Fx: return "M5 19L19 5M7 4v5M4.5 6.5h5M17 15v5M14.5 17.5h5";
        case Icon::Mic: return "M12 4a3 3 0 0 1 3 3v5a3 3 0 0 1-6 0V7a3 3 0 0 1 3-3zM6 11a6 6 0 0 0 12 0M12 17v3";
        case Icon::Record: return "M12 7a5 5 0 1 0 0 10a5 5 0 1 0 0-10z";
        case Icon::Phones: return "M4 15v-3a8 8 0 0 1 16 0v3M4 15h3v5H4zM17 15h3v5h-3z";
        case Icon::Settings: return "M4 7h10M18 7h2M4 17h4M12 17h8M16 5v4M10 15v4";
    }
    return "";
}

inline bool filled(Icon icon) noexcept { return icon == Icon::Play || icon == Icon::Record; }

// The parsed path, in 24-unit coordinates (parsed once per icon, message thread).
inline const juce::Path& path(Icon icon)
{
    static std::array<std::optional<juce::Path>, kIconCount> cache;
    auto& slot = cache[static_cast<std::size_t>(icon)];
    if (!slot)
        slot = juce::Drawable::parseSVGPath(pathData(icon));
    return *slot;
}

// Draws `icon` fitted into `area` (kept square, centred).
inline void draw(juce::Graphics& g, Icon icon, juce::Rectangle<float> area, juce::Colour colour)
{
    const float side = std::min(area.getWidth(), area.getHeight());
    if (side <= 1.0f)
        return;
    const auto box = area.withSizeKeepingCentre(side, side);
    const float scale = side / 24.0f;
    auto p = path(icon);
    p.applyTransform(juce::AffineTransform::scale(scale).translated(box.getX(), box.getY()));
    g.setColour(colour);
    if (filled(icon))
        g.fillPath(p);
    else
        g.strokePath(p, juce::PathStrokeType(std::max(1.0f, 1.6f * scale), juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));
}

// Buttons carry their icon as a property; the look-and-feel draws it beside the label.
inline const juce::Identifier kIconProperty{"devildjIcon"};
inline void setIcon(juce::Component& c, Icon icon)
{
    c.getProperties().set(kIconProperty, static_cast<int>(icon));
}
inline std::optional<Icon> iconOf(const juce::Component& c)
{
    const auto* v = c.getProperties().getVarPointer(kIconProperty);
    if (v == nullptr)
        return std::nullopt;
    const int i = static_cast<int>(*v);
    if (i < 0 || i >= kIconCount)
        return std::nullopt;
    return static_cast<Icon>(i);
}

} // namespace devildj::ui::icons
