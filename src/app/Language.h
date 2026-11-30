#pragma once

// The UI language (P8-05): English, or Korean from the table in src/app/lang/ko.txt (JUCE's LocalisedStrings
// format, embedded). Strings shown to the owner are wrapped in TRANS() in the code; the Korean table maps
// each one (tools/check_translations.py fails when one is missing). Chosen at start, before the UI is built:
// a change in Options > Language applies at the next start.

#include <juce_core/juce_core.h>

namespace devildj::app
{

enum class Language
{
    English,
    Korean,
};

// "en" / "ko" from the settings; empty: Windows' display language (Korean if it is, else English).
Language languageFor(const juce::String& code, const juce::String& systemLanguage);
juce::String languageCode(Language language); // "en" / "ko"
juce::String languageName(Language language); // "English" / "한국어" (each in its own language)
// Installs the language's strings for TRANS() (English: none). Returns the number of Korean entries.
int applyLanguage(Language language);
// The embedded Korean table (for the tests and the checker).
juce::String koreanTable();

} // namespace devildj::app
