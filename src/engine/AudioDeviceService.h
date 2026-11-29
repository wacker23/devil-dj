#pragma once

#include <juce_audio_devices/juce_audio_devices.h>

#include <functional>
#include <memory>

namespace devildj::engine
{

// Snapshot of the open audio device, for settings pages, the debug overlay and logs.
struct AudioDeviceStatus
{
    bool isOpen = false;
    juce::String typeName; // "Windows Audio", "Windows Audio (Exclusive Mode)", "Windows Audio (Low Latency Mode)",
                           // "DirectSound"
    juce::String deviceName;
    double sampleRate = 0.0;
    int bufferSize = 0;                // samples per callback
    int outputLatencySamples = 0;      // as reported by the driver
    double bufferMs = 0.0;             // bufferSize / sampleRate
    double outputLatencyMs = 0.0;      // driver-reported output latency
    double totalOutputLatencyMs = 0.0; // buffer + driver latency: roughly key press -> sound
    int xruns = 0;        // under/overruns since the device started (driver count, or callbacks over budget)
    double cpuLoad = 0.0; // 0..1 share of the buffer time spent in the audio callback
    juce::String lastError;
};

// One-line description for logs, e.g. "Windows Audio / Speakers (Realtek(R) Audio), 48000 Hz, 512 samples ...".
juce::String describeStatus(const AudioDeviceStatus& status);

// Owns the juce::AudioDeviceManager (P1-01): device type, device, sample rate and buffer size; saving and
// restoring the choice as XML; xrun and latency reporting. Message thread only.
//
// The audio engine (P1-02) plugs in with setAudioCallback(); until then the device plays silence.
class AudioDeviceService : private juce::ChangeListener
{
public:
    static constexpr int kNumOutputChannels = 2; // stereo for now; 4-channel cue layouts come in P1-03

    AudioDeviceService();
    ~AudioDeviceService() override;

    AudioDeviceService(const AudioDeviceService&) = delete;
    AudioDeviceService& operator=(const AudioDeviceService&) = delete;

    // Tests: register device types before initialise(). If any type is added, the platform's default
    // types (Windows Audio, DirectSound, ...) are not created.
    void addDeviceType(std::unique_ptr<juce::AudioIODeviceType> type);

    // Opens the device described by savedStateXml (from getStateXml()), or the default device if that's
    // empty or no longer available. Returns an error message, or empty on success.
    juce::String initialise(const juce::String& savedStateXml);

    // The user's explicit choice as XML, or empty if they never changed the default.
    juce::String getStateXml() const;

    juce::StringArray getDeviceTypeNames();
    juce::String getCurrentDeviceType() const;
    juce::StringArray getOutputDeviceNames(const juce::String& typeName);

    // Each returns an error message, or empty on success. The change applies immediately (no restart).
    juce::String setDeviceType(const juce::String& typeName);
    juce::String setOutputDevice(const juce::String& deviceName);
    juce::String setSampleRate(double sampleRate);
    juce::String setBufferSize(int samples);

    // Opens the first 'count' outputs of the current device (2 for stereo/split, 4 for 4-channel cue).
    // Devices with fewer outputs open as many as they have.
    juce::String setOutputChannelCount(int count);
    int getActiveOutputChannelCount() const;
    int getMaxOutputChannelCount() const;

    // P7-03: the microphone - one channel (0-based) of an input device of the current type; an empty name closes
    // the input. The input stays open while the mic is in use (opening it restarts the device: not mid-set).
    juce::String setMicInput(const juce::String& deviceName, int channel);
    juce::StringArray getInputDeviceNames();
    juce::String getMicInputDevice() const;           // the open input device, or empty
    int getMicChannel() const;                        // -1: none
    juce::StringArray getMicInputChannelNames() const; // of the open input device

    juce::Array<double> getAvailableSampleRates() const;
    juce::Array<int> getAvailableBufferSizes() const;

    AudioDeviceStatus getStatus() const;

    // The engine's callback; nullptr = silence. Replaces any previous callback.
    void setAudioCallback(juce::AudioIODeviceCallback* callback);

    // Called on the message thread after any device change (type, device, rate, buffer, device lost).
    std::function<void()> onDeviceChanged;

    // P8-04: the device the owner chose, and what happens when it goes. Unplugged mid-set, JUCE opens the default
    // device; this keeps the chosen device's sample rate on it when it can (so the loaded tracks keep their pitch),
    // says so through onNotice, and goes back to the chosen device as soon as it is there again. While on a fallback
    // device, getStateXml() isn't the owner's choice: don't save it (see onFallbackDevice()). Started without the
    // chosen device (the interface not plugged in yet), it is the same: back to it when it appears.
    bool onFallbackDevice() const noexcept { return fallback; }
    juce::String chosenDeviceName() const { return chosen.outputDeviceName; }
    std::function<void(const juce::String& message)> onNotice;

    // For JUCE's device selector component.
    juce::AudioDeviceManager& getDeviceManager() noexcept { return deviceManager; }

private:
    void changeListenerCallback(juce::ChangeBroadcaster*) override;
    juce::String applySetup(const juce::AudioDeviceManager::AudioDeviceSetup& setup);
    void rememberChoice();      // the current device and setup become the owner's choice (P8-04)
    bool chosenAvailable();     // the chosen device is in its type's list
    void followChoice();        // after a device change: fall back, keep the rate, or go back
    void notice(const juce::String& message);

    juce::AudioDeviceManager deviceManager;
    juce::AudioIODeviceCallback* currentCallback = nullptr;
    bool customTypesAdded = false;
    juce::String lastLoggedDescription;
    juce::AudioDeviceManager::AudioDeviceSetup chosen; // P8-04
    juce::String chosenType;
    bool fallback = false, switching = false;
};

} // namespace devildj::engine
