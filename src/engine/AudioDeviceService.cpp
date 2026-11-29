#include "engine/AudioDeviceService.h"

#include "util/Log.h"

namespace devildj::engine
{

// Built with String concatenation, not String::formatted: on Windows formatted() uses wide printf, where
// %s doesn't take UTF-8 and device names come out garbled.
juce::String describeStatus(const AudioDeviceStatus& s)
{
    if (!s.isOpen)
        return "no audio device open" + (s.lastError.isEmpty() ? juce::String() : " (" + s.lastError + ")");

    return s.typeName + " / " + s.deviceName + ", " + juce::String(juce::roundToInt(s.sampleRate)) + " Hz, " +
           juce::String(s.bufferSize) + " samples (" + juce::String(s.bufferMs, 1) + " ms), output latency " +
           juce::String(s.totalOutputLatencyMs, 1) + " ms";
}

AudioDeviceService::AudioDeviceService()
{
    deviceManager.addChangeListener(this);
}

AudioDeviceService::~AudioDeviceService()
{
    deviceManager.removeChangeListener(this);
    setAudioCallback(nullptr);
    deviceManager.closeAudioDevice();
}

void AudioDeviceService::addDeviceType(std::unique_ptr<juce::AudioIODeviceType> type)
{
    customTypesAdded = true;
    deviceManager.addAudioDeviceType(std::move(type));
}

juce::String AudioDeviceService::initialise(const juce::String& savedStateXml)
{
    std::unique_ptr<juce::XmlElement> state;
    if (savedStateXml.isNotEmpty())
    {
        state = juce::parseXML(savedStateXml);
        if (state == nullptr)
            util::logWarning("Audio: ignoring unreadable saved device settings");
    }

    // No inputs yet (the mic channel comes in P7-03). Falls back to the default device if the saved one
    // is missing (e.g. a USB interface that isn't plugged in).
    auto error = deviceManager.initialise(0, kNumOutputChannels, state.get(), true);
    if (error.isNotEmpty())
        util::logError("Audio: {}", error.toStdString());

    lastLoggedDescription = describeStatus(getStatus());
    util::logInfo("Audio: {}", lastLoggedDescription.toStdString());

    // P8-04: the owner's choice is the saved device, even when JUCE had to open another one (not plugged in yet).
    rememberChoice();
    if (state != nullptr)
    {
        const auto savedDevice = state->getStringAttribute("audioOutputDeviceName");
        const auto savedType = state->getStringAttribute("deviceType");
        auto* device = deviceManager.getCurrentAudioDevice();
        if (savedDevice.isNotEmpty() && (device == nullptr || device->getName() != savedDevice))
        {
            chosen.outputDeviceName = savedDevice;
            if (savedType.isNotEmpty())
                chosenType = savedType;
            chosen.sampleRate = state->getDoubleAttribute("audioDeviceRate", chosen.sampleRate);
            chosen.bufferSize = state->getIntAttribute("audioDeviceBufferSize", chosen.bufferSize);
            fallback = true;
            notice(savedDevice + " isn't connected - playing on " +
                   (device != nullptr ? device->getName() : juce::String("no device")) + "; Devil-DJ switches to it when it is.");
        }
    }
    return error;
}

void AudioDeviceService::rememberChoice()
{
    chosen = deviceManager.getAudioDeviceSetup();
    chosenType = deviceManager.getCurrentAudioDeviceType();
    fallback = false;
}

bool AudioDeviceService::chosenAvailable()
{
    for (auto* type : deviceManager.getAvailableDeviceTypes())
        if (type->getTypeName() == chosenType)
            return type->getDeviceNames(false).contains(chosen.outputDeviceName);
    return false;
}

void AudioDeviceService::notice(const juce::String& message)
{
    util::logInfo("Audio: {}", message.toStdString());
    if (onNotice)
        onNotice(message);
}

void AudioDeviceService::followChoice()
{
    if (switching || chosen.outputDeviceName.isEmpty())
        return;
    auto* device = deviceManager.getCurrentAudioDevice();
    const auto onChosen = [&]
    {
        device = deviceManager.getCurrentAudioDevice();
        return device != nullptr && device->getName() == chosen.outputDeviceName &&
               deviceManager.getCurrentAudioDeviceType() == chosenType;
    };
    if (onChosen())
    {
        if (std::exchange(fallback, false))
            notice("Back on " + chosen.outputDeviceName);
        return;
    }
    // Not on it: back to it if it's there (it was plugged in again).
    if (chosenAvailable())
    {
        const juce::ScopedValueSetter<bool> busy(switching, true);
        if (deviceManager.getCurrentAudioDeviceType() != chosenType)
            deviceManager.setCurrentAudioDeviceType(chosenType, true);
        const auto error = deviceManager.setAudioDeviceSetup(chosen, true);
        if (error.isEmpty() && onChosen())
        {
            if (std::exchange(fallback, false))
                notice("Back on " + chosen.outputDeviceName);
            return;
        }
        util::logWarning("Audio: {} is back but didn't open: {}", chosen.outputDeviceName.toStdString(), error.toStdString());
    }
    if (fallback)
        return; // said already
    fallback = true;
    juce::String message = chosen.outputDeviceName + " is gone";
    if (device != nullptr)
    {
        // The tracks on the decks were resampled to the chosen device's rate: keep it if this device can.
        if (chosen.sampleRate > 0.0 && device->getCurrentSampleRate() != chosen.sampleRate &&
            device->getAvailableSampleRates().contains(chosen.sampleRate))
        {
            const juce::ScopedValueSetter<bool> busy(switching, true);
            auto setup = deviceManager.getAudioDeviceSetup();
            setup.sampleRate = chosen.sampleRate;
            deviceManager.setAudioDeviceSetup(setup, true);
            device = deviceManager.getCurrentAudioDevice();
        }
        message << " - playing on " << (device != nullptr ? device->getName() : juce::String("?"));
        if (device != nullptr && chosen.sampleRate > 0.0 && device->getCurrentSampleRate() != chosen.sampleRate)
            message << " at " << juce::String(device->getCurrentSampleRate(), 0)
                    << " Hz (the tracks on the decks now play off-speed: load them again)";
        message << "; back to it as soon as it returns.";
    }
    else
        message << " and no other output is there: plug in a device.";
    notice(message);
}

juce::String AudioDeviceService::getStateXml() const
{
    if (auto xml = deviceManager.createStateXml())
        return xml->toString(juce::XmlElement::TextFormat().singleLine().withoutHeader());
    return {};
}

juce::StringArray AudioDeviceService::getDeviceTypeNames()
{
    juce::StringArray names;
    for (auto* type : deviceManager.getAvailableDeviceTypes())
        names.add(type->getTypeName());
    return names;
}

juce::String AudioDeviceService::getCurrentDeviceType() const
{
    return deviceManager.getCurrentAudioDeviceType();
}

juce::StringArray AudioDeviceService::getOutputDeviceNames(const juce::String& typeName)
{
    for (auto* type : deviceManager.getAvailableDeviceTypes())
        if (type->getTypeName() == typeName)
        {
            type->scanForDevices();
            return type->getDeviceNames(false);
        }
    return {};
}

juce::String AudioDeviceService::setDeviceType(const juce::String& typeName)
{
    if (!getDeviceTypeNames().contains(typeName))
        return "Unknown audio device type: " + typeName;

    deviceManager.setCurrentAudioDeviceType(typeName, true);
    if (deviceManager.getCurrentAudioDevice() == nullptr)
        return "Couldn't open a device of type " + typeName;
    rememberChoice(); // P8-04: the owner picked it
    return {};
}

juce::String AudioDeviceService::setOutputDevice(const juce::String& deviceName)
{
    auto setup = deviceManager.getAudioDeviceSetup();
    setup.outputDeviceName = deviceName;
    setup.inputDeviceName = {};
    setup.useDefaultOutputChannels = true;
    const auto error = applySetup(setup);
    if (error.isEmpty())
        rememberChoice();
    return error;
}

juce::String AudioDeviceService::setSampleRate(double sampleRate)
{
    if (!getAvailableSampleRates().contains(sampleRate))
        return juce::String::formatted("Sample rate %.0f Hz isn't supported by this device", sampleRate);

    auto setup = deviceManager.getAudioDeviceSetup();
    setup.sampleRate = sampleRate;
    const auto error = applySetup(setup);
    if (error.isEmpty())
        rememberChoice();
    return error;
}

juce::String AudioDeviceService::setBufferSize(int samples)
{
    if (!getAvailableBufferSizes().contains(samples))
        return juce::String::formatted("Buffer size %d isn't supported by this device", samples);

    auto setup = deviceManager.getAudioDeviceSetup();
    setup.bufferSize = samples;
    const auto error = applySetup(setup);
    if (error.isEmpty())
        rememberChoice();
    return error;
}

juce::String AudioDeviceService::setOutputChannelCount(int count)
{
    auto setup = deviceManager.getAudioDeviceSetup();
    setup.useDefaultOutputChannels = false;
    setup.outputChannels.clear();
    setup.outputChannels.setRange(0, juce::jlimit(1, juce::jmax(1, getMaxOutputChannelCount()), count), true);
    if (setup.outputChannels == deviceManager.getAudioDeviceSetup().outputChannels)
        return {};
    const auto error = applySetup(setup);
    chosen.outputChannels = setup.outputChannels; // P8-04: the layout goes with the chosen device too
    chosen.useDefaultOutputChannels = false;
    return error;
}

juce::String AudioDeviceService::setMicInput(const juce::String& deviceName, int channel)
{
    auto setup = deviceManager.getAudioDeviceSetup();
    setup.inputDeviceName = deviceName;
    setup.useDefaultInputChannels = false;
    setup.inputChannels.clear();
    if (deviceName.isNotEmpty())
        setup.inputChannels.setBit(std::max(0, channel));
    const auto now = deviceManager.getAudioDeviceSetup();
    if (setup.inputDeviceName == now.inputDeviceName && setup.inputChannels == now.inputChannels)
        return {};
    const auto error = applySetup(setup);
    chosen.inputDeviceName = setup.inputDeviceName; // P8-04
    chosen.useDefaultInputChannels = false;
    chosen.inputChannels = setup.inputChannels;
    return error;
}

juce::StringArray AudioDeviceService::getInputDeviceNames()
{
    if (auto* type = deviceManager.getCurrentDeviceTypeObject())
        return type->getDeviceNames(true);
    return {};
}

juce::String AudioDeviceService::getMicInputDevice() const
{
    const auto setup = deviceManager.getAudioDeviceSetup();
    return setup.inputChannels.isZero() ? juce::String() : setup.inputDeviceName;
}

int AudioDeviceService::getMicChannel() const
{
    const auto setup = deviceManager.getAudioDeviceSetup();
    return setup.inputDeviceName.isEmpty() ? -1 : setup.inputChannels.findNextSetBit(0);
}

juce::StringArray AudioDeviceService::getMicInputChannelNames() const
{
    if (auto* device = deviceManager.getCurrentAudioDevice())
        return device->getInputChannelNames();
    return {};
}

int AudioDeviceService::getActiveOutputChannelCount() const
{
    if (auto* device = deviceManager.getCurrentAudioDevice())
        return device->getActiveOutputChannels().countNumberOfSetBits();
    return 0;
}

int AudioDeviceService::getMaxOutputChannelCount() const
{
    if (auto* device = deviceManager.getCurrentAudioDevice())
        return device->getOutputChannelNames().size();
    return 0;
}

juce::String AudioDeviceService::applySetup(const juce::AudioDeviceManager::AudioDeviceSetup& setup)
{
    auto error = deviceManager.setAudioDeviceSetup(setup, true);
    if (error.isNotEmpty())
        util::logWarning("Audio: {}", error.toStdString());
    return error;
}

juce::Array<double> AudioDeviceService::getAvailableSampleRates() const
{
    if (auto* device = deviceManager.getCurrentAudioDevice())
        return device->getAvailableSampleRates();
    return {};
}

juce::Array<int> AudioDeviceService::getAvailableBufferSizes() const
{
    if (auto* device = deviceManager.getCurrentAudioDevice())
        return device->getAvailableBufferSizes();
    return {};
}

AudioDeviceStatus AudioDeviceService::getStatus() const
{
    AudioDeviceStatus s;
    s.typeName = deviceManager.getCurrentAudioDeviceType();

    auto* device = deviceManager.getCurrentAudioDevice();
    if (device == nullptr || !device->isOpen())
    {
        s.lastError = device != nullptr ? device->getLastError() : juce::String();
        return s;
    }

    s.isOpen = true;
    s.deviceName = device->getName();
    s.sampleRate = device->getCurrentSampleRate();
    s.bufferSize = device->getCurrentBufferSizeSamples();
    s.outputLatencySamples = device->getOutputLatencyInSamples();
    if (s.sampleRate > 0.0)
    {
        s.bufferMs = 1000.0 * s.bufferSize / s.sampleRate;
        s.outputLatencyMs = 1000.0 * s.outputLatencySamples / s.sampleRate;
        s.totalOutputLatencyMs = s.bufferMs + s.outputLatencyMs;
    }
    s.xruns = deviceManager.getXRunCount();
    s.cpuLoad = deviceManager.getCpuUsage();
    s.lastError = device->getLastError();
    return s;
}

void AudioDeviceService::setAudioCallback(juce::AudioIODeviceCallback* callback)
{
    if (callback == currentCallback)
        return;
    if (currentCallback != nullptr)
        deviceManager.removeAudioCallback(currentCallback);
    currentCallback = callback;
    if (currentCallback != nullptr)
        deviceManager.addAudioCallback(currentCallback);
}

void AudioDeviceService::changeListenerCallback(juce::ChangeBroadcaster*)
{
    followChoice(); // P8-04
    const auto description = describeStatus(getStatus());
    if (description != lastLoggedDescription)
    {
        lastLoggedDescription = description;
        util::logInfo("Audio: {}", description.toStdString());
    }

    if (onDeviceChanged)
        onDeviceChanged();
}

} // namespace devildj::engine
