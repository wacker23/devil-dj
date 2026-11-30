// P8-05: the UI language - the choice, the embedded Korean table, TRANS() through it, Korean on screen.

#include "app/AppMenu.h"
#include "app/Language.h"
#include "ui/MixerControls.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <catch2/catch_test_macros.hpp>

using namespace devildj;

namespace
{
// Back to English whatever a test did.
struct EnglishAfter
{
    ~EnglishAfter() { app::applyLanguage(app::Language::English); }
};
} // namespace

TEST_CASE("Language: the setting, else Windows' display language", "[app][language]")
{
    using app::Language;
    CHECK(app::languageFor("ko", "en-US") == Language::Korean);
    CHECK(app::languageFor("en", "ko-KR") == Language::English);
    CHECK(app::languageFor("", "ko-KR") == Language::Korean);
    CHECK(app::languageFor("", "ko") == Language::Korean);
    CHECK(app::languageFor("", "en-GB") == Language::English);
    CHECK(app::languageFor("xx", "de-DE") == Language::English);
    CHECK(app::languageCode(Language::Korean) == "ko");
    CHECK(app::languageName(Language::Korean) == juce::String::fromUTF8("\xed\x95\x9c\xea\xb5\xad\xec\x96\xb4"));
}

TEST_CASE("Language: Korean through TRANS, English back", "[app][language]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    EnglishAfter english;
    CHECK(app::koreanTable().startsWith("language: Korean"));
    CHECK(app::applyLanguage(app::Language::Korean) > 200);
    CHECK(TRANS("Options") == juce::String::fromUTF8("\xec\x98\xb5\xec\x85\x98")); // 옵션
    CHECK(TRANS("Audio settings...") == juce::String::fromUTF8("\xec\x98\xa4\xeb\x94\x94\xec\x98\xa4 \xec\x84\xa4\xec\xa0\x95...")); // 오디오 설정...
    // Line breaks in a key and its translation.
    CHECK(TRANS("Worth a look later:\n    Options > MIDI Learn - map a controller\n    Options > Microphone - talk over the music\n"
                "    Ctrl+Tab - the Beat Maker, the transition editor and the Code deck\n    Options > Setup guide - this guide again")
              .contains("\n"));
    CHECK(TRANS("not in the table") == "not in the table"); // falls back to English
    // The menu bar shows Korean names and still finds its menus.
    app::AppMenu menu({}, false);
    const auto names = menu.getMenuBarNames();
    CHECK(names[0] == juce::String::fromUTF8("\xeb\x8d\xb1")); // 덱
    CHECK(menu.getMenuForIndex(2, names[2]).getNumItems() > 10); // Options
    app::applyLanguage(app::Language::English);
    CHECK(TRANS("Options") == "Options");
    CHECK(app::AppMenu({}, false).getMenuBarNames()[0] == "Decks");
}

TEST_CASE("Language: Korean text is drawn (a Hangul font through fallback)", "[app][language]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::Image image(juce::Image::ARGB, 200, 40, true);
    {
        juce::Graphics g(image);
        g.fillAll(juce::Colours::black);
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(20.0f));
        g.drawText(juce::String::fromUTF8("\xec\x98\xa4\xeb\x94\x94\xec\x98\xa4 \xec\x84\xa4\xec\xa0\x95"), image.getBounds(),
                   juce::Justification::centred);
    }
    int lit = 0;
    for (int y = 0; y < 40; ++y)
        for (int x = 0; x < 200; ++x)
            lit += image.getPixelAt(x, y).getBrightness() > 0.5f ? 1 : 0;
    CHECK(lit > 100); // glyphs, not empty boxes or nothing
}

TEST_CASE("Accessibility: a knob is a slider with its label and value", "[app][accessibility]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    ui::ValueControl knob("TRIM", ui::ValueControl::Style::Knob, 0.5);
    double changed = -1.0;
    knob.onChange = [&](double v) { changed = v; };
    const auto handler = knob.createAccessibilityHandler(); // (JUCE makes it on demand once on screen)
    REQUIRE(handler != nullptr);
    CHECK(handler->getRole() == juce::AccessibilityRole::slider);
    CHECK(handler->getTitle() == "TRIM");
    auto* value = handler->getValueInterface();
    REQUIRE(value != nullptr);
    CHECK(value->getCurrentValue() == 0.5);
    value->setValue(0.75);
    CHECK(knob.getValue() == 0.75);
    CHECK(changed == 0.75);
    knob.setLabel("LEVEL");
    CHECK(handler->getTitle() == "LEVEL");
}
