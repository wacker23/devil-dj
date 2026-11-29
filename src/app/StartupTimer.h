#pragma once

// P8-03: how long start-up takes, from the moment Windows created the process (so the loader, the DLLs and the
// static initialisers count too) to each stage and the first frame on screen. Message thread.

#include <juce_core/juce_core.h>

#include <string>
#include <vector>

#if JUCE_WINDOWS
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
#endif

namespace devildj::app::startup
{

// Milliseconds since the process was created (0 if it can't be told).
inline double msSinceProcessStart()
{
#if JUCE_WINDOWS
    FILETIME created{}, exited{}, kernel{}, user{};
    if (!GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user))
        return 0.0;
    FILETIME now{};
    GetSystemTimePreciseAsFileTime(&now);
    const auto toTicks = [](const FILETIME& f) { return (static_cast<unsigned long long>(f.dwHighDateTime) << 32) | f.dwLowDateTime; };
    return static_cast<double>(toTicks(now) - toTicks(created)) / 10000.0; // 100 ns units
#else
    return 0.0;
#endif
}

// The stages, for one line in the log at the first frame.
inline std::vector<std::pair<std::string, double>>& stages()
{
    static std::vector<std::pair<std::string, double>> s;
    return s;
}

inline void mark(const std::string& stage)
{
    stages().push_back({stage, msSinceProcessStart()});
}

// "settings 41 ms, audio 210 ms, ..., first frame 1,480 ms" (each the time since the process started).
inline std::string summary()
{
    std::string out;
    for (const auto& [name, ms] : stages())
        out += (out.empty() ? "" : ", ") + name + " " + std::to_string(static_cast<long long>(ms + 0.5)) + " ms";
    return out;
}

} // namespace devildj::app::startup
