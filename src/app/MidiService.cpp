#include "MidiService.h"

#include "util/Log.h"

namespace devildj::app
{

bool MidiService::isSoftwareSynth(const juce::String& name)
{
    const auto n = name.toLowerCase();
    return n.contains("wavetable") || n.contains("microsoft gs") || n.contains("synth");
}

MidiService::MidiService()
{
    rescan();
    startTimer(2000);
}

MidiService::~MidiService()
{
    stopTimer();
    for (auto& [id, in] : inputs)
        in->stop();
    inputs.clear();
    cancelPendingUpdate();
}

void MidiService::rescan()
{
    bool added = false, removed = false;

    const auto ins = juce::MidiInput::getAvailableDevices();
    for (auto it = inputs.begin(); it != inputs.end();)
    {
        const bool present = std::any_of(ins.begin(), ins.end(), [&](const auto& d) { return d.identifier == it->first; });
        if (present)
            ++it;
        else
        {
            util::logInfo("MIDI: input gone: {}", it->second->getName().toStdString());
            it->second->stop();
            it = inputs.erase(it);
            removed = true;
        }
    }
    for (const auto& d : ins)
        if (inputs.count(d.identifier) == 0)
            if (auto in = juce::MidiInput::openDevice(d.identifier, this))
            {
                in->start();
                util::logInfo("MIDI: input {}", d.name.toStdString());
                inputs[d.identifier] = std::move(in);
                added = true;
            }

    // Outputs are for LED feedback to a controller: none while no controller is plugged in, and never a software
    // synth (Windows' GS Wavetable would play the LED notes as piano through the speakers).
    const auto available = juce::MidiOutput::getAvailableDevices();
    std::vector<juce::MidiDeviceInfo> outs(available.begin(), available.end());
    std::erase_if(outs, [&](const juce::MidiDeviceInfo& d) { return inputs.empty() || isSoftwareSynth(d.name); });
    std::erase_if(outputs, [&](const auto& kv)
                  { return std::none_of(outs.begin(), outs.end(), [&](const auto& d) { return d.identifier == kv.first; }); });
    for (const auto& d : outs)
        if (outputs.count(d.identifier) == 0)
            if (auto out = juce::MidiOutput::openDevice(d.identifier))
            {
                util::logInfo("MIDI: output {}", d.name.toStdString());
                outputs[d.identifier] = std::move(out);
                added = true;
            }

    // The clock output (P7-05): a controller's output when it is one, else its own.
    const auto clockInfo = std::find_if(available.begin(), available.end(), [&](const auto& d) { return d.name == clockName; });
    const bool shared = clockInfo != available.end() && outputs.count(clockInfo->identifier) > 0;
    if (clockInfo == available.end() || shared)
    {
        if (ownClockOutput != nullptr && clockStarted == ownClockOutput.get())
            clockStarted = nullptr;
        ownClockOutput.reset();
    }
    else if (ownClockOutput == nullptr && clockName.isNotEmpty())
    {
        ownClockOutput = juce::MidiOutput::openDevice(clockInfo->identifier);
        util::logInfo("MIDI: clock output {}{}", clockName.toStdString(), ownClockOutput != nullptr ? "" : " didn't open");
    }

    if ((added || removed) && onDevicesChanged)
    {
        if (removed)
            onDevicesChanged(false);
        if (added)
            onDevicesChanged(true);
    }
}

void MidiService::handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& m)
{
    const bool clock = m.isMidiClock() || m.isMidiStart() || m.isMidiStop() || m.isMidiContinue();
    if (clock ? !clockIn.load() : !(m.isNoteOnOrOff() || m.isController()))
        return; // active sensing, sysex, pitch bend... (and clock unless it is followed)
    {
        const std::scoped_lock guard(lock);
        if (pending.size() < 4096) // a flooding device can't grow this without bound
        {
            pending.push_back(m);
            if (clock)
                pending.back().setTimeStamp(juce::Time::getMillisecondCounterHiRes() * 0.001);
        }
    }
    triggerAsyncUpdate();
}

void MidiService::handleAsyncUpdate()
{
    {
        const std::scoped_lock guard(lock);
        draining.swap(pending);
    }
    for (const auto& m : draining)
    {
        const bool clock = m.isMidiClock() || m.isMidiStart() || m.isMidiStop() || m.isMidiContinue();
        if (clock ? static_cast<bool>(onClock) : static_cast<bool>(onMessage))
            (clock ? onClock : onMessage)(m);
    }
    draining.clear();
}

void MidiService::send(const juce::MidiMessage& m)
{
    for (auto& [id, out] : outputs)
        out->sendMessageNow(m);
}

void MidiService::setClockOutput(const juce::String& deviceName)
{
    if (deviceName == clockName)
        return;
    clockName = deviceName;
    if (clockStarted != nullptr)
        clockStarted->clearAllPendingMessages();
    clockStarted = nullptr;
    ownClockOutput.reset();
    rescan();
}

juce::MidiOutput* MidiService::clockOutput() noexcept
{
    if (clockName.isEmpty())
        return nullptr;
    juce::MidiOutput* out = ownClockOutput.get();
    for (auto& [id, o] : outputs)
        if (o->getName() == clockName)
            out = o.get();
    if (out != nullptr && out != clockStarted)
    {
        out->startBackgroundThread(); // sends the time-stamped clock (sendBlockOfMessages)
        clockStarted = out;
    }
    return out;
}

juce::StringArray MidiService::clockOutputNames()
{
    juce::StringArray names;
    for (const auto& d : juce::MidiOutput::getAvailableDevices())
        if (!isSoftwareSynth(d.name))
            names.addIfNotAlreadyThere(d.name);
    return names;
}

juce::String MidiService::description() const
{
    juce::StringArray in, out;
    for (const auto& [id, d] : inputs)
        in.add(d->getName());
    for (const auto& [id, d] : outputs)
        out.add(d->getName());
    if (in.isEmpty() && out.isEmpty())
        return {};
    return "MIDI in: " + (in.isEmpty() ? juce::String("none") : in.joinIntoString(", ")) +
           "  -  out: " + (out.isEmpty() ? juce::String("none") : out.joinIntoString(", "));
}

} // namespace devildj::app
