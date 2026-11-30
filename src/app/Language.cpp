#include "Language.h"

#include "DevilDJLang.h"

namespace devildj::app
{

Language languageFor(const juce::String& code, const juce::String& systemLanguage)
{
    if (code == "ko")
        return Language::Korean;
    if (code == "en")
        return Language::English;
    return systemLanguage.startsWithIgnoreCase("ko") ? Language::Korean : Language::English;
}

juce::String languageCode(Language language)
{
    return language == Language::Korean ? "ko" : "en";
}

juce::String languageName(Language language)
{
    return language == Language::Korean ? juce::String::fromUTF8("\xed\x95\x9c\xea\xb5\xad\xec\x96\xb4") // 한국어
                                        : juce::String("English");
}

juce::String koreanTable()
{
    return juce::String::fromUTF8(DevilDJLang::ko_txt, DevilDJLang::ko_txtSize);
}

int applyLanguage(Language language)
{
    if (language == Language::English)
    {
        juce::LocalisedStrings::setCurrentMappings(nullptr);
        return 0;
    }
    auto* strings = new juce::LocalisedStrings(koreanTable(), false); // JUCE owns it
    const int count = strings->getMappings().size();
    juce::LocalisedStrings::setCurrentMappings(strings);
    return count;
}

} // namespace devildj::app
