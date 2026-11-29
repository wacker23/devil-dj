#include "MidiClock.h"

#include <algorithm>
#include <cmath>

namespace devildj::app
{

namespace
{
long long floorMod(long long a, long long m) noexcept
{
    const long long r = a % m;
    return r < 0 ? r + m : r;
}

constexpr double kJumpBeats = 0.1;  // a reading this far off the line is a jump, not jitter
constexpr double kSmoothing = 0.05; // how much of a small error one reading corrects
} // namespace

double MidiClockOut::beatAt(double ms) const noexcept
{
    return anchorBeat + (ms - anchorMs) * tempo / 60000.0;
}

double MidiClockOut::msAt(double beat) const noexcept
{
    return anchorMs + (beat - anchorBeat) * 60000.0 / tempo;
}

void MidiClockOut::observe(double heardMs, double beat, double bpm)
{
    if (!(bpm > 0.0) || !std::isfinite(beat) || !std::isfinite(heardMs))
        return;
    if (!anchored)
    {
        anchored = true;
        anchorMs = heardMs;
        anchorBeat = beat;
        tempo = bpm;
        lastTick = static_cast<long long>(std::ceil(beat * kTicksPerBeat)) - 1;
        return;
    }
    const double predicted = beatAt(heardMs);
    const double error = beat - predicted;
    anchorMs = heardMs;
    tempo = bpm;
    if (std::abs(error) <= kJumpBeats)
    {
        anchorBeat = predicted + kSmoothing * error;
        return;
    }
    // A jump: the next tick keeps the count's place in the bar (what a DAW counted), as close as possible to the
    // new beat - the ticks it is behind go out at once, or the next ones wait.
    anchorBeat = beat;
    const auto due = static_cast<long long>(std::floor(beat * kTicksPerBeat));
    long long owed = floorMod(due - lastTick, kTicksPerBar);
    if (owed > kTicksPerBar / 2)
        owed -= kTicksPerBar;
    lastTick = due - owed;
}

void MidiClockOut::requestStart()
{
    if (!isRunning)
        wantStart = true;
}

void MidiClockOut::requestStop()
{
    wantStart = false;
    if (isRunning)
        wantStop = true;
}

std::vector<MidiClockOut::Event> MidiClockOut::schedule(double nowMs, double horizonMs)
{
    std::vector<Event> events;
    if (wantStop)
    {
        events.push_back({juce::MidiMessage::midiStop(), nowMs});
        wantStop = false;
        isRunning = false;
    }
    if (!anchored)
        return events;
    // Stalled for more than a bar (the message thread was busy): skip whole bars, so the phase holds.
    const double behind = beatAt(nowMs) * kTicksPerBeat - static_cast<double>(lastTick + 1);
    if (behind > kTicksPerBar)
        lastTick += kTicksPerBar * static_cast<long long>(behind / kTicksPerBar);
    const double until = nowMs + horizonMs;
    for (int guard = 0; guard < 4 * kTicksPerBar; ++guard)
    {
        const long long k = lastTick + 1;
        const double t = msAt(static_cast<double>(k) / kTicksPerBeat);
        if (t > until)
            break;
        if (wantStart && floorMod(k, kTicksPerBar) == 0)
        {
            events.push_back({juce::MidiMessage::midiStart(), std::max(nowMs, t - 1.0)});
            wantStart = false;
            isRunning = true;
        }
        events.push_back({juce::MidiMessage::midiClock(), std::max(nowMs, t)});
        lastTick = k;
    }
    return events;
}

void MidiClockOut::reset()
{
    *this = MidiClockOut{};
}

void MidiClockIn::clock(double seconds)
{
    if (count > 0)
    {
        const double last = times[static_cast<std::size_t>((head + kWindow - 1) % kWindow)];
        if (seconds - last > 0.5 || seconds < last)
            count = 0; // a gap (or the clock restarted): start measuring again
    }
    times[static_cast<std::size_t>(head)] = seconds;
    head = (head + 1) % kWindow;
    count = std::min(count + 1, kWindow);
}

std::optional<double> MidiClockIn::bpm(double nowSeconds) const
{
    if (count < 13)
        return std::nullopt;
    const double last = times[static_cast<std::size_t>((head + kWindow - 1) % kWindow)];
    const double first = times[static_cast<std::size_t>((head + kWindow - count) % kWindow)];
    if (nowSeconds - last > 0.5)
        return std::nullopt;
    const double interval = (last - first) / (count - 1);
    if (!(interval > 0.0))
        return std::nullopt;
    const double bpm = 60.0 / (interval * MidiClockOut::kTicksPerBeat);
    if (bpm < 20.0 || bpm > 300.0)
        return std::nullopt;
    return bpm;
}

void MidiClockIn::reset() noexcept
{
    count = 0;
    head = 0;
    isRunning = false;
}

} // namespace devildj::app
