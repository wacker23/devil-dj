#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_events/juce_events.h>

#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <vector>

namespace devildj::app
{

// MIDI devices (P7-02): opens every MIDI input and output, and looks again every 2 s, so a controller plugged in
// mid-set just works. Incoming notes / CCs are handed to the message thread (onMessage); clock, active sensing and
// sysex are dropped here. Never touches the audio thread.
class MidiService final : private juce::MidiInputCallback, private juce::AsyncUpdater, private juce::Timer
{
public:
    MidiService();
    ~MidiService() override;

    std::function<void(const juce::MidiMessage&)> onMessage; // message thread
    // P7-05: clock / Start / Stop / Continue, time-stamped on arrival (seconds on the hi-res ms counter), on the
    // message thread - only while acceptClock(true).
    std::function<void(const juce::MidiMessage&)> onClock;
    void acceptClock(bool accept) noexcept { clockIn.store(accept); }
    // P7-05: the output MIDI clock goes to (a device name; empty = none). Opened even with no controller plugged in
    // (a virtual port to a DAW); when it is also a controller's output, the two share it.
    void setClockOutput(const juce::String& deviceName);
    juce::MidiOutput* clockOutput() noexcept; // nullptr while that device isn't there
    static juce::StringArray clockOutputNames(); // every output but software synths
    // Message thread: a device came (added = true: send it the LEDs) or went (let go of its held buttons).
    std::function<void(bool added)> onDevicesChanged;

    void send(const juce::MidiMessage& m); // to every output (LED feedback)
    juce::String description() const;     // "MIDI in: X, Y - out: X"
    int inputCount() const noexcept { return static_cast<int>(inputs.size()); }
    void rescan();
    static bool isSoftwareSynth(const juce::String& deviceName); // never sent LED feedback

private:
    void handleIncomingMidiMessage(juce::MidiInput* source, const juce::MidiMessage& m) override; // MIDI thread
    void handleAsyncUpdate() override;
    void timerCallback() override { rescan(); }

    std::map<juce::String, std::unique_ptr<juce::MidiInput>> inputs;   // by identifier
    std::map<juce::String, std::unique_ptr<juce::MidiOutput>> outputs; // by identifier
    std::mutex lock; // MIDI thread -> message thread (never the audio thread)
    std::vector<juce::MidiMessage> pending;
    std::vector<juce::MidiMessage> draining;
    std::atomic<bool> clockIn{false};
    juce::String clockName;
    std::unique_ptr<juce::MidiOutput> ownClockOutput; // when it isn't one of `outputs`
    juce::MidiOutput* clockStarted = nullptr;         // the output whose sender thread is running
};

} // namespace devildj::app
