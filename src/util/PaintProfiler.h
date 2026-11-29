#pragma once

// P8-03: where the message thread's time goes - paint() time per kind of component, summed. A component's paint()
// opens a DEVILDJ_PAINT_TIMER("WaveformView"); the soak test report lists the totals. Two high-resolution counter
// reads per paint; message thread only (no locks).

#include <juce_core/juce_core.h>

#include <algorithm>
#include <string>
#include <vector>

namespace devildj::util
{

struct PaintTotals
{
    std::string name;
    double ms = 0.0;
    long long calls = 0;
};

inline std::vector<PaintTotals>& paintTotals()
{
    static std::vector<PaintTotals> totals;
    return totals;
}

class PaintTimer
{
public:
    explicit PaintTimer(const char* n) noexcept
        : name(n)
        , start(juce::Time::getHighResolutionTicks())
    {
    }
    ~PaintTimer()
    {
        const double ms = 1000.0 * juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - start);
        auto& totals = paintTotals();
        auto it = std::find_if(totals.begin(), totals.end(), [this](const PaintTotals& t) { return t.name == name; });
        if (it == totals.end())
        {
            totals.push_back({name, 0.0, 0});
            it = totals.end() - 1;
        }
        it->ms += ms;
        ++it->calls;
    }
    PaintTimer(const PaintTimer&) = delete;
    PaintTimer& operator=(const PaintTimer&) = delete;

private:
    const char* name;
    juce::int64 start;
};

// "WaveformView 41.2 % (5,120 paints, 1.9 ms each), ..." over `seconds`, the largest first; then cleared.
inline std::string takePaintSummary(double seconds)
{
    auto totals = paintTotals();
    paintTotals().clear();
    std::sort(totals.begin(), totals.end(), [](const auto& a, const auto& b) { return a.ms > b.ms; });
    std::string out;
    for (const auto& t : totals)
    {
        if (!out.empty())
            out += ", ";
        out += t.name + " " + juce::String(100.0 * t.ms / std::max(1e-3, 1000.0 * seconds), 1).toStdString() +
               " % of the time (" + std::to_string(t.calls) + " paints, " +
               juce::String(t.ms / std::max<long long>(1, t.calls), 2).toStdString() + " ms each)";
    }
    return out;
}

} // namespace devildj::util

#define DEVILDJ_PAINT_TIMER(name) const ::devildj::util::PaintTimer devildjPaintTimer_(name)
