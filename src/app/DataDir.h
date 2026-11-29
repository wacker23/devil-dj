#pragma once

#include <juce_core/juce_core.h>

namespace devildj::app
{

// Where the library, settings and backups live (ARCHITECTURE §8): %APPDATA%\Devil-DJ, or the folder named by the
// environment variable DEVILDJ_PROFILE_DIR (P8-03: a test profile - the performance runs use a generated 20,000-track
// library there without touching the real one). Logs and caches stay in %LOCALAPPDATA%.
inline juce::File appDataDir()
{
    const auto profile = juce::SystemStats::getEnvironmentVariable("DEVILDJ_PROFILE_DIR", {});
    if (profile.isNotEmpty() && juce::File::isAbsolutePath(profile))
        return juce::File(profile);
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Devil-DJ");
}

} // namespace devildj::app
