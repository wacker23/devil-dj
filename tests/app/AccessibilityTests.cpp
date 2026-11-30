// P8-05: accessibility - a knob is a screen-reader slider with its label and value.

#include "ui/MixerControls.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <catch2/catch_test_macros.hpp>

using namespace devildj;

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
