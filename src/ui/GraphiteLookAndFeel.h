#pragma once

// The app's look-and-feel (P8-01, Graphite): JUCE's V4 widgets in the theme's colours, Segoe UI, 6-unit corners,
// and the icon set beside button labels (icons::setIcon). Message thread.

#include "ui/Icons.h"
#include "ui/Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace devildj::ui
{

class GraphiteLookAndFeel : public juce::LookAndFeel_V4
{
public:
    GraphiteLookAndFeel() { refresh(); }

    // Takes the current theme (after theme::apply).
    void refresh()
    {
        setColourScheme(theme::colourScheme());
        setDefaultSansSerifTypefaceName(theme::kFontName);
        setColour(juce::TextButton::buttonColourId, theme::raised);
        setColour(juce::TextButton::buttonOnColourId, theme::accent);
        setColour(juce::TextButton::textColourOffId, theme::text);
        setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        setColour(juce::ComboBox::backgroundColourId, theme::raised);
        setColour(juce::ComboBox::outlineColourId, theme::line);
        setColour(juce::TextEditor::backgroundColourId, theme::well);
        setColour(juce::TextEditor::outlineColourId, theme::line);
        setColour(juce::TextEditor::focusedOutlineColourId, theme::accent);
        setColour(juce::ListBox::backgroundColourId, theme::panel);
        setColour(juce::ScrollBar::thumbColourId, theme::line.brighter(0.2f));
        setColour(juce::TooltipWindow::backgroundColourId, theme::raised);
        setColour(juce::TooltipWindow::textColourId, theme::text);
        setColour(juce::TooltipWindow::outlineColourId, theme::line);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, theme::accent);
        setColour(juce::Label::textColourId, theme::text);
        setColour(juce::ToggleButton::textColourId, theme::text);
        setColour(juce::ToggleButton::tickColourId, theme::accent);
        setColour(juce::AlertWindow::backgroundColourId, theme::panel);
        setColour(juce::AlertWindow::textColourId, theme::text);
        setColour(juce::AlertWindow::outlineColourId, theme::line);
        setColour(juce::ResizableWindow::backgroundColourId, theme::ground);
        setColour(juce::DocumentWindow::textColourId, theme::text);
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour& background,
                              bool highlighted, bool down) override
    {
        auto r = button.getLocalBounds().toFloat().reduced(0.5f);
        const float corner = std::min(6.0f, r.getHeight() * 0.3f);
        auto fill = background.withMultipliedAlpha(button.isEnabled() ? 1.0f : 0.5f);
        if (down)
            fill = fill.contrasting(0.12f);
        else if (highlighted)
            fill = fill.contrasting(0.06f);
        g.setColour(fill);
        g.fillRoundedRectangle(r, corner);
        g.setColour(theme::line.withMultipliedAlpha(button.isEnabled() ? 1.0f : 0.5f));
        g.drawRoundedRectangle(r, corner, 1.0f);
    }

    void drawButtonText(juce::Graphics& g, juce::TextButton& button, bool highlighted, bool down) override
    {
        const auto icon = icons::iconOf(button);
        if (!icon)
        {
            juce::LookAndFeel_V4::drawButtonText(g, button, highlighted, down);
            return;
        }
        const auto colour =
            button.findColour(button.getToggleState() ? juce::TextButton::textColourOnId : juce::TextButton::textColourOffId)
                .withMultipliedAlpha(button.isEnabled() ? 1.0f : 0.5f);
        auto r = button.getLocalBounds().toFloat().reduced(4.0f, 3.0f);
        const float side = std::min(r.getHeight(), 18.0f);
        const auto text = button.getButtonText();
        const auto font = getTextButtonFont(button, button.getHeight());
        const float textWidth = text.isEmpty() ? 0.0f : juce::GlyphArrangement::getStringWidth(font, text);
        const float gap = text.isEmpty() ? 0.0f : 5.0f;
        if (side + gap + textWidth > r.getWidth())
        {
            // Too narrow for both: the icon alone (the label is still the button's name and tooltip).
            icons::draw(g, *icon, r, colour);
            return;
        }
        const float x = r.getCentreX() - (side + gap + textWidth) * 0.5f;
        icons::draw(g, *icon, {x, r.getCentreY() - side * 0.5f, side, side}, colour);
        g.setFont(font);
        g.setColour(colour);
        g.drawText(text, juce::Rectangle<float>(x + side + gap, r.getY(), textWidth + 1.0f, r.getHeight()),
                   juce::Justification::centredLeft, false);
    }
};

} // namespace devildj::ui
