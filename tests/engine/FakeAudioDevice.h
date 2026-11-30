#pragma once

#include "util/ThreadPriority.h"

// A fake audio device type for tests: no hardware, a thread calls the audio callback once per buffer period.

#include <juce_audio_devices/juce_audio_devices.h>

#include <atomic>
#include <chrono>
#include <map>
#include <thread>

namespace devildj::test
{

class FakeAudioDevice final : public juce::AudioIODevice
{
public:
    FakeAudioDevice(const juce::String& deviceName, const juce::String& typeName, int outputChannels = 2,
                    juce::Array<double> sampleRates = {44100.0, 48000.0})
        : AudioIODevice(deviceName, typeName)
        , numOutputs(outputChannels)
        , rates(std::move(sampleRates))
    {
    }

    ~FakeAudioDevice() override { close(); }

    juce::StringArray getOutputChannelNames() override
    {
        juce::StringArray names;
        for (int i = 0; i < numOutputs; ++i)
            names.add("Out " + juce::String(i + 1));
        return names;
    }
    juce::StringArray getInputChannelNames() override { return {}; }
    juce::Array<double> getAvailableSampleRates() override { return rates; }
    juce::Array<int> getAvailableBufferSizes() override { return {128, 256, 512}; }
    int getDefaultBufferSize() override { return 256; }

    juce::String open(const juce::BigInteger& /*inputs*/, const juce::BigInteger& outputs, double rate,
                      int bufferSize) override
    {
        sampleRate = rate > 0 ? rate : 48000.0;
        bufferSamples = bufferSize > 0 ? bufferSize : getDefaultBufferSize();
        activeOutputs = outputs;
        opened = true;
        return {};
    }

    void close() override
    {
        stop();
        opened = false;
    }

    bool isOpen() override { return opened; }

    void start(juce::AudioIODeviceCallback* cb) override
    {
        if (!opened || cb == nullptr || running)
            return;
        callback = cb;
        callback->audioDeviceAboutToStart(this);
        running = true;
        thread = std::thread([this] { run(); });
    }

    void stop() override
    {
        if (!running)
            return;
        running = false;
        thread.join();
        if (callback != nullptr)
            callback->audioDeviceStopped();
        callback = nullptr;
    }

    bool isPlaying() override { return running; }
    juce::String getLastError() override { return {}; }
    int getCurrentBufferSizeSamples() override { return bufferSamples; }
    double getCurrentSampleRate() override { return sampleRate; }
    int getCurrentBitDepth() override { return 32; }
    juce::BigInteger getActiveOutputChannels() const override { return activeOutputs; }
    juce::BigInteger getActiveInputChannels() const override { return {}; }
    int getOutputLatencyInSamples() override { return 64; }
    int getInputLatencyInSamples() override { return 0; }

    std::atomic<int> callbacks{0};

private:
    void run()
    {
        // Like a real driver's callback thread: highest priority, so the test sees what the app sees.
        devildj::util::setCurrentThreadPriority(devildj::util::audioThreadPriority());
        const int channels = juce::jmax(1, activeOutputs.countNumberOfSetBits());
        juce::AudioBuffer<float> buffer(channels, bufferSamples);
        const auto period = std::chrono::duration<double>(bufferSamples / sampleRate);
        auto next = std::chrono::steady_clock::now();
        const juce::AudioIODeviceCallbackContext context{};
        while (running)
        {
            buffer.clear();
            callback->audioDeviceIOCallbackWithContext(nullptr, 0, buffer.getArrayOfWritePointers(), channels,
                                                       bufferSamples, context);
            ++callbacks;
            next += std::chrono::duration_cast<std::chrono::steady_clock::duration>(period);
            std::this_thread::sleep_until(next);
        }
    }

    int numOutputs = 2;
    juce::Array<double> rates;
    double sampleRate = 48000.0;
    int bufferSamples = 256;
    juce::BigInteger activeOutputs;
    bool opened = false;
    std::atomic<bool> running{false};
    juce::AudioIODeviceCallback* callback = nullptr;
    std::thread thread;
};

// A callback attached to a device for one scope. Declare it right where the callback is attached (after the
// callback, its tracks and the device): it is destroyed first, so when the test ends - or a REQUIRE throws and
// the stack unwinds - the device stops calling the callback before the callback and what it plays are gone.
// Without it, a failed check turned into a use-after-free on the device thread (a segfault, not a failure).
template <typename Service>
class ScopedAudioCallback
{
public:
    ScopedAudioCallback(Service& s, juce::AudioIODeviceCallback* callback)
        : service(s)
    {
        service.setAudioCallback(callback);
    }
    ~ScopedAudioCallback() { service.setAudioCallback(nullptr); }
    ScopedAudioCallback(const ScopedAudioCallback&) = delete;
    ScopedAudioCallback& operator=(const ScopedAudioCallback&) = delete;

private:
    Service& service;
};

class FakeAudioDeviceType final : public juce::AudioIODeviceType
{
public:
    FakeAudioDeviceType(const juce::String& typeName, juce::StringArray deviceNames, int outputChannels = 2)
        : AudioIODeviceType(typeName)
        , names(std::move(deviceNames))
        , numOutputs(outputChannels)
    {
    }

    void scanForDevices() override {}
    juce::StringArray getDeviceNames(bool wantInputNames) const override
    {
        return wantInputNames ? juce::StringArray() : names;
    }
    int getDefaultDeviceIndex(bool /*forInput*/) const override { return 0; }
    int getIndexOfDevice(juce::AudioIODevice* device, bool asInput) const override
    {
        return (device == nullptr || asInput) ? -1 : names.indexOf(device->getName());
    }
    bool hasSeparateInputsAndOutputs() const override { return false; }

    juce::AudioIODevice* createDevice(const juce::String& outputName, const juce::String& inputName) override
    {
        const auto name = outputName.isNotEmpty() ? outputName : inputName;
        if (!names.contains(name))
            return nullptr;
        const auto r = rates.find(name);
        return new FakeAudioDevice(name, getTypeName(), numOutputs,
                                   r != rates.end() ? r->second : juce::Array<double>{44100.0, 48000.0}); // JUCE owns it
    }

    // P8-04: a device that only runs at these rates.
    void setRates(const juce::String& name, juce::Array<double> r) { rates[name] = std::move(r); }
    // P8-04: a device pulled out / plugged back in (the list changes and JUCE is told, as a driver would).
    void unplug(const juce::String& name)
    {
        names.removeString(name);
        callDeviceChangeListeners();
    }
    void plugIn(const juce::String& name)
    {
        names.addIfNotAlreadyThere(name);
        callDeviceChangeListeners();
    }

private:
    juce::StringArray names;
    int numOutputs;
    std::map<juce::String, juce::Array<double>> rates;
};

} // namespace devildj::test
