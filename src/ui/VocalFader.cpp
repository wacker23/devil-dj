#include "ui/VocalFader.h"
#include "ui/StemStrip.h"
#include "ui/Theme.h"

#include <cmath>

namespace devildj::ui
{

namespace
{
constexpr int kVocals = 3; // the stem index (drums, bass, other, vocals)
constexpr float kGap = 4.0f;
constexpr float kFadeWidth = 64.0f;
constexpr float kBarsWidth = 58.0f;
constexpr float kLabelWidth = 50.0f; // "VOCAL" inside the fader, left of the fill's track
} // namespace

void VocalFader::setState(const engine::DeckState& s)
{
    const auto bit = static_cast<std::uint8_t>(1u << kVocals);
    const bool nowLoaded = s.stemsLoaded;
    const float nowLevel = s.stemLevel[kVocals];
    const bool nowFading = (s.stemFading & bit) != 0;
    const bool changed = nowLoaded != loaded || nowLevel != level || nowFading != fading;
    if (nowLoaded != loaded || getTooltip().isEmpty())
        setTooltip(nowLoaded ? "VOCAL: the singer's level (from the separated vocals). Drag to set it, double-click = "
                               "100 %. FADE (Alt+V deck A, Alt+/ deck B) fades the vocal out over the bars shown, in "
                               "time with the beat; press again to bring it back. BARS: click = longer, right-click = "
                               "shorter."
                             : "VOCAL needs the track's stems: they are made in the background when the track is "
                               "loaded (or right-click it in the library > Separate stems).");
    loaded = nowLoaded;
    level = nowLevel;
    fading = nowFading;
    if (changed)
        repaint();
}

void VocalFader::setStatus(const juce::String& text)
{
    if (text == status)
        return;
    status = text;
    repaint();
}

void VocalFader::setBars(int bars)
{
    for (std::size_t i = 0; i < kBarChoices.size(); ++i)
        if (kBarChoices[i] == bars)
        {
            barsIndex = static_cast<int>(i);
            repaint();
            return;
        }
}

void VocalFader::cycleBars(int direction)
{
    const int n = static_cast<int>(kBarChoices.size());
    barsIndex = ((barsIndex + (direction < 0 ? -1 : 1)) % n + n) % n;
    repaint();
}

float VocalFader::fadeTarget() const noexcept
{
    if (fading) // turn round
        return fadingOut ? restore : 0.0f;
    return level > kSilent ? 0.0f : restore;
}

void VocalFader::fade()
{
    if (!loaded)
        return;
    const float target = fadeTarget();
    if (!fading && level > kSilent)
        restore = level; // where it comes back to
    fadingOut = target < level;
    fading = true; // until the engine says it's done
    repaint();
    if (onFade)
        onFade(target, bars());
}

void VocalFader::setByHand(float value)
{
    value = std::clamp(value, 0.0f, 1.0f);
    if (value > kSilent)
        restore = value;
    level = value;
    fading = false;
    repaint();
    if (onLevel)
        onLevel(value);
}

juce::Rectangle<float> VocalFader::partBounds(Part part) const noexcept
{
    auto area = getLocalBounds().toFloat();
    const auto barsArea = area.removeFromRight(kBarsWidth);
    area.removeFromRight(kGap);
    const auto fadeArea = area.removeFromRight(kFadeWidth);
    area.removeFromRight(kGap);
    switch (part)
    {
        case Part::Fader:
            return area;
        case Part::Fade:
            return fadeArea;
        case Part::Bars:
            return barsArea;
        case Part::None:
            break;
    }
    return {};
}

VocalFader::Part VocalFader::partAt(float x) const noexcept
{
    for (const auto p : {Part::Fader, Part::Fade, Part::Bars})
    {
        const auto b = partBounds(p);
        if (x >= b.getX() && x < b.getRight())
            return p;
    }
    return Part::None;
}

float VocalFader::levelAt(float x) const noexcept
{
    const auto track = partBounds(Part::Fader).withTrimmedLeft(kLabelWidth).reduced(4.0f, 0.0f);
    if (track.getWidth() <= 1.0f)
        return level;
    return std::clamp((x - track.getX()) / track.getWidth(), 0.0f, 1.0f);
}

void VocalFader::paint(juce::Graphics& g)
{
    const auto& colour = StemStrip::stemColour(kVocals);
    const auto& panel = ::devildj::ui::theme::panel;
    const auto& dim = ::devildj::ui::theme::dim;
    const auto& text = ::devildj::ui::theme::text;
    const float h = static_cast<float>(getHeight());
    const float fontSize = std::clamp(h * 0.5f, 10.0f, 14.0f);

    // The fader: VOCAL, then the track filled to the level (the fill's width follows the fader's position).
    const auto fader = partBounds(Part::Fader);
    g.setColour(panel);
    g.fillRoundedRectangle(fader, 4.0f);
    auto labelArea = fader.withWidth(kLabelWidth);
    const auto track = fader.withTrimmedLeft(kLabelWidth).reduced(4.0f, h * 0.22f);
    g.setColour(::devildj::ui::theme::well);
    g.fillRoundedRectangle(track, 3.0f);
    if (loaded)
    {
        g.setColour(colour.withAlpha(fading ? 0.65f : 0.9f));
        g.fillRoundedRectangle(track.withWidth(track.getWidth() * std::clamp(level, 0.0f, 1.0f)), 3.0f);
    }
    g.setFont(juce::FontOptions(fontSize, juce::Font::bold));
    g.setColour(loaded ? colour : dim);
    g.drawText("VOCAL", labelArea.reduced(6.0f, 0.0f), juce::Justification::centredLeft);
    g.setFont(juce::FontOptions(fontSize * 0.85f, juce::Font::bold));
    if (loaded)
    {
        g.setColour(text);
        g.drawText(level <= kSilent ? juce::String("OUT") : juce::String(juce::roundToInt(level * 100.0f)) + " %",
                   track.reduced(6.0f, 0.0f), juce::Justification::centredRight);
    }
    else
    {
        g.setColour(dim);
        g.drawText(status.isNotEmpty() ? status : juce::String("no stems"), track.reduced(6.0f, 0.0f),
                   juce::Justification::centred);
    }

    // FADE: an arrow for what it will do (down: out, up: back), lit while fading.
    const auto fadeArea = partBounds(Part::Fade);
    const bool out = fadeTarget() < level;
    g.setColour(fading ? colour.withAlpha(0.85f) : panel);
    g.fillRoundedRectangle(fadeArea, 4.0f);
    g.setColour(!loaded ? dim : fading ? juce::Colours::black : text);
    auto f = fadeArea.reduced(6.0f, 0.0f);
    const auto arrow = f.removeFromLeft(fontSize).withSizeKeepingCentre(fontSize * 0.8f, fontSize * 0.6f);
    juce::Path p;
    if (out)
        p.addTriangle(arrow.getX(), arrow.getY(), arrow.getRight(), arrow.getY(), arrow.getCentreX(), arrow.getBottom());
    else
        p.addTriangle(arrow.getX(), arrow.getBottom(), arrow.getRight(), arrow.getBottom(), arrow.getCentreX(), arrow.getY());
    g.fillPath(p);
    g.drawText("FADE", f, juce::Justification::centred);

    // BARS.
    const auto barsArea = partBounds(Part::Bars);
    g.setColour(panel);
    g.fillRoundedRectangle(barsArea, 4.0f);
    g.setColour(text);
    g.drawText(juce::String(bars()) + (bars() == 1 ? " BAR" : " BARS"), barsArea, juce::Justification::centred);
}

void VocalFader::mouseDown(const juce::MouseEvent& e)
{
    pressed = partAt(e.position.x);
    switch (pressed)
    {
        case Part::Fader:
            if (loaded && !e.mods.isPopupMenu())
                setByHand(levelAt(e.position.x));
            break;
        case Part::Fade:
            fade();
            break;
        case Part::Bars:
            cycleBars(e.mods.isPopupMenu() ? -1 : 1);
            break;
        case Part::None:
            break;
    }
}

void VocalFader::mouseDrag(const juce::MouseEvent& e)
{
    if (pressed == Part::Fader && loaded)
        setByHand(levelAt(e.position.x));
}

void VocalFader::mouseDoubleClick(const juce::MouseEvent& e)
{
    if (partAt(e.position.x) == Part::Fader && loaded)
        setByHand(1.0f);
}

void VocalFader::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (!loaded || partAt(e.position.x) != Part::Fader)
        return;
    const float step = (wheel.deltaY != 0.0f ? wheel.deltaY : wheel.deltaX) > 0.0f ? 0.05f : -0.05f;
    setByHand(std::round((level + step) * 20.0f) / 20.0f);
}

} // namespace devildj::ui
