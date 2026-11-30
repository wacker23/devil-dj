// P8-01: the Graphite theme (dark + light), the icon set and the look-and-feel that draws them.

#include "ui/GraphiteLookAndFeel.h"
#include "ui/Icons.h"
#include "ui/Theme.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>

namespace theme = devildj::ui::theme;
namespace icons = devildj::ui::icons;

namespace
{
double luminance(juce::Colour c)
{
    auto lin = [](float v)
    {
        const double x = v;
        return x <= 0.04045 ? x / 12.92 : std::pow((x + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * lin(c.getFloatRed()) + 0.7152 * lin(c.getFloatGreen()) + 0.0722 * lin(c.getFloatBlue());
}

double contrast(juce::Colour a, juce::Colour b)
{
    const double la = luminance(a), lb = luminance(b);
    return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

// Restores the dark theme (the default every other test draws with).
struct ThemeGuard
{
    ~ThemeGuard() { theme::apply(theme::Mode::Dark); }
};

void checkReadable()
{
    // WCAG: body text 4.5:1 at least; ours is well above. Labels (dim) 4.5:1 on every surface they sit on.
    for (const auto surface : {theme::ground, theme::panel, theme::raised, theme::well})
    {
        CHECK(contrast(theme::text, surface) >= 7.0);
        CHECK(contrast(theme::soft, surface) >= 4.5);
        CHECK(contrast(theme::dim, surface) >= 3.9);
    }
    CHECK(contrast(theme::dim, theme::ground) >= 4.5);
    // The accent is readable as text and as a marker on the window.
    CHECK(contrast(theme::accent, theme::ground) >= 3.0);
    // Decks A and B differ in lightness too, not only in hue (colour-blind safe).
    CHECK(std::abs(luminance(theme::deckA) - luminance(theme::deckB)) >= 0.05);
    // Surfaces are ordered and distinct.
    CHECK(theme::ground != theme::panel);
    CHECK(theme::panel != theme::raised);
    // Waveform bands stand out from the well they are drawn in.
    for (const auto band : {theme::bandLow, theme::bandMid, theme::bandHigh})
        CHECK(contrast(band, theme::well) >= 2.5);
}
} // namespace

TEST_CASE("Graphite dark theme is readable", "[theme]")
{
    ThemeGuard guard;
    theme::apply(theme::Mode::Dark);
    CHECK(theme::current == theme::Mode::Dark);
    CHECK(theme::ground == juce::Colour(0xff141418));
    CHECK(theme::accent == juce::Colour(0xffe0383e));
    CHECK(luminance(theme::ground) < luminance(theme::text));
    checkReadable();
}

TEST_CASE("Graphite light theme is readable", "[theme]")
{
    ThemeGuard guard;
    theme::apply(theme::Mode::Light);
    CHECK(theme::current == theme::Mode::Light);
    CHECK(luminance(theme::ground) > luminance(theme::text));
    CHECK(theme::ink == juce::Colours::black); // overlays darken a light well
    checkReadable();
}

TEST_CASE("Colour references follow the theme", "[theme]")
{
    ThemeGuard guard;
    // The UI's files hold references (const juce::Colour& kText = theme::text), so a switch reaches them.
    const juce::Colour& kText = theme::text;
    theme::apply(theme::Mode::Light);
    CHECK(kText == juce::Colour(0xff18181c));
    theme::apply(theme::Mode::Dark);
    CHECK(kText == juce::Colour(0xffececf1));
}

TEST_CASE("Look-and-feel takes the theme's colours", "[theme]")
{
    ThemeGuard guard;
    theme::apply(theme::Mode::Light);
    devildj::ui::GraphiteLookAndFeel lf;
    CHECK(lf.findColour(juce::ResizableWindow::backgroundColourId) == theme::ground);
    CHECK(lf.findColour(juce::TextButton::buttonColourId) == theme::raised);
    CHECK(lf.findColour(juce::Label::textColourId) == theme::text);
    CHECK(lf.getCurrentColourScheme().getUIColour(juce::LookAndFeel_V4::ColourScheme::UIColour::windowBackground) ==
          theme::ground);
}

TEST_CASE("Every icon parses to a path inside the 24-unit grid", "[theme]")
{
    for (int i = 0; i < icons::kIconCount; ++i)
    {
        const auto icon = static_cast<icons::Icon>(i);
        const auto& p = icons::path(icon);
        INFO("icon " << i);
        REQUIRE(!p.isEmpty());
        const auto b = p.getBounds();
        CHECK(b.getX() >= 0.0f);
        CHECK(b.getY() >= 0.0f);
        CHECK(b.getRight() <= 24.0f);
        CHECK(b.getBottom() <= 24.0f);
        CHECK(b.getWidth() >= 6.0f);
    }
}

TEST_CASE("A button with an icon draws it beside its label", "[theme]")
{
    ThemeGuard guard;
    theme::apply(theme::Mode::Dark);
    devildj::ui::GraphiteLookAndFeel lf;

    auto render = [&lf](bool withIcon)
    {
        juce::TextButton b("PLAY");
        b.setLookAndFeel(&lf);
        b.setSize(110, 32);
        if (withIcon)
            icons::setIcon(b, icons::Icon::Play);
        juce::Image img(juce::Image::ARGB, 110, 32, true);
        {
            juce::Graphics g(img);
            b.paintEntireComponent(g, false);
        }
        b.setLookAndFeel(nullptr);
        return img;
    };
    const auto plain = render(false);
    const auto withIcon = render(true);
    REQUIRE(icons::iconOf(juce::TextButton()) == std::nullopt);

    // The play triangle is filled in the text colour left of the label: the left part of the button gains bright
    // pixels the plain one does not have there.
    auto brightPixels = [](const juce::Image& img, int x0, int x1)
    {
        int n = 0;
        for (int y = 0; y < img.getHeight(); ++y)
            for (int x = x0; x < x1; ++x)
                if (img.getPixelAt(x, y).getBrightness() > 0.7f)
                    ++n;
        return n;
    };
    CHECK(brightPixels(withIcon, 0, 40) > brightPixels(plain, 0, 40) + 20);
}
