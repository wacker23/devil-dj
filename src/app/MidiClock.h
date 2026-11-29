#pragma once

// Tempo sync with other apps (P7-05): MIDI clock out and in. Ableton Link waits for decision D1 (its licence is
// GPL or a commercial agreement), so this is plain MIDI clock: 24 ticks per beat, Start / Stop.
//
// MidiClockOut turns the master clock into timed clock messages. The engine publishes its beat at the end of each
// block with the time that block ends (EngineState::blockEndMs); the app adds the output latency (and the owner's
// offset) so a tick goes out when its beat is heard. observe() follows those readings with a smoothed beat-vs-time
// line (callback jitter doesn't reach the ticks); schedule() hands back the ticks due in the next few ms, with
// their times, for the MIDI output's own sender thread (juce::MidiOutput::sendBlockOfMessages).
//
// The tick count always matches the master beat within a bar (tick k is beat k / 24, a downbeat is k % 96 == 0): when
// the master clock jumps (a new leading deck, a loop), the missing ticks go out at once or the next ones wait, so a
// DAW following the clock keeps the bar's phase. Start goes out just before a downbeat's tick, so the DAW's bar 1 is
// that downbeat.
//
// MidiClockIn measures the tempo of incoming clock (the average tick interval over the last two beats).
//
// Plain classes for the message thread (times in ms on juce::Time::getMillisecondCounterHiRes()'s scale).

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <optional>
#include <vector>

namespace devildj::app
{

class MidiClockOut
{
public:
    static constexpr int kTicksPerBeat = 24;
    static constexpr int kTicksPerBar = 4 * kTicksPerBeat;

    struct Event
    {
        juce::MidiMessage message;
        double timeMs = 0.0;
    };

    // A reading of the master clock: `beat` is heard at `heardMs`, at `bpm`.
    void observe(double heardMs, double beat, double bpm);
    void requestStart(); // a Start just before the next downbeat's tick
    void requestStop();  // a Stop now
    // Messages due up to `nowMs + horizonMs`, in time order; late ones are stamped `nowMs`.
    std::vector<Event> schedule(double nowMs, double horizonMs);
    void reset();

    bool running() const noexcept { return isRunning; }
    bool startPending() const noexcept { return wantStart; }
    double bpm() const noexcept { return tempo; }
    double beatAt(double ms) const noexcept;
    long long ticksSent() const noexcept { return lastTick; }

private:
    double msAt(double beat) const noexcept;

    bool anchored = false;
    double anchorMs = 0.0, anchorBeat = 0.0, tempo = 120.0;
    long long lastTick = 0; // the last tick sent (its beat: lastTick / 24)
    bool isRunning = false, wantStart = false, wantStop = false;
};

class MidiClockIn
{
public:
    void clock(double seconds); // a clock message's time stamp
    void start() noexcept { isRunning = true; }
    void stop() noexcept { isRunning = false; }
    // The tempo, once a dozen ticks came at a steady rate and the last one is under 0.5 s old.
    std::optional<double> bpm(double nowSeconds) const;
    bool running() const noexcept { return isRunning; }
    void reset() noexcept;

private:
    static constexpr int kWindow = 49; // two beats of ticks
    std::array<double, kWindow> times{};
    int count = 0, head = 0; // ring buffer
    bool isRunning = false;
};

} // namespace devildj::app
