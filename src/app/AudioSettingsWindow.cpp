#include "AudioSettingsWindow.h"
#include "ui/Theme.h"

#include <algorithm>
#include <cmath>

namespace devildj::app
{

namespace
{
constexpr float kToneGainDb = -18.0f;
constexpr int kWidth = 860;
constexpr int kHeight = 610;
const juce::Colour& kBackground = ::devildj::ui::theme::ground;
const juce::Colour& kPanel = ::devildj::ui::theme::panel;
const juce::Colour& kText = ::devildj::ui::theme::text;
const juce::Colour& kDim = ::devildj::ui::theme::dim;
const juce::Colour& kAccent = ::devildj::ui::theme::accent;
const juce::Colour& kCue = ::devildj::ui::theme::amber;
const juce::Colour& kGood = ::devildj::ui::theme::green;

struct LayoutInfo
{
    const char* title;
    const char* line;
};
const LayoutInfo kLayouts[engine::kNumOutputLayouts] = {
    {NEEDS_TRANS("Speakers only"), NEEDS_TRANS("Master on outputs 1/2. No headphone cue.")},
    {NEEDS_TRANS("4-channel interface"), NEEDS_TRANS("Master on outputs 1/2 (speakers), cue on outputs 3/4 (headphones).")},
    {NEEDS_TRANS("Split cable"), NEEDS_TRANS("One stereo output (laptop jack): left ear = master, right ear = cue.")},
    {NEEDS_TRANS("Separate headphones"), NEEDS_TRANS("Speakers = the output device above; headphones = this device:")},
};

void styleBox(juce::ComboBox& b)
{
    b.setColour(juce::ComboBox::backgroundColourId, kPanel);
    b.setColour(juce::ComboBox::textColourId, kText);
    b.setColour(juce::ComboBox::outlineColourId, ::devildj::ui::theme::ink.withAlpha(0.15f));
    b.setColour(juce::ComboBox::arrowColourId, kDim);
}
} // namespace

juce::String AudioSettingsComponent::bufferText(int samples, double sampleRate)
{
    const double ms = sampleRate > 0.0 ? 1000.0 * samples / sampleRate : 0.0;
    return juce::String(samples) + " samples  (" + juce::String(ms, 1) + " ms)";
}

AudioSettingsComponent::LatencyRating AudioSettingsComponent::rateLatency(double totalMs) noexcept
{
    return totalMs <= 12.0 ? LatencyRating::Great : totalMs <= 25.0 ? LatencyRating::Good : LatencyRating::High;
}

juce::String AudioSettingsComponent::layoutTooltip()
{
    return TRANS("How the master mix and your headphone cue reach the sound card:\n\n"
           "Speakers only: master on outputs 1/2. No headphone cue.\n\n"
           "4-channel interface: master on outputs 1/2 (speakers), cue on outputs 3/4 (headphones). Needs an "
           "audio interface with at least 4 outputs.\n\n"
           "Split cable: for a single stereo output such as a laptop headphone jack, with a splitter cable or "
           "headphones only. Left ear = the master (in mono), right ear = the cue (in mono).\n\n"
           "Separate headphones: the master on the output device chosen above (e.g. the laptop speakers), the cue in "
           "stereo on a second device (e.g. the headphone jack when Windows lists it as its own device, or a USB "
           "headset).");
}

AudioSettingsComponent::AudioSettingsComponent(engine::AudioDeviceService& audioService,
                                               engine::AudioEngine& audioEngine, Callbacks cb)
    : audio(audioService)
    , engine(audioEngine)
    , callbacks(std::move(cb))
{
    for (auto* b : {&driver, &device, &rate, &buffer})
    {
        styleBox(*b);
        addAndMakeVisible(b);
    }
    driver.setTooltip(TRANS("Windows Audio is the safe choice. 'Exclusive Mode' and 'Low Latency Mode' give a shorter delay "
                      "but take the sound card for Devil-DJ alone. ASIO drivers appear here if installed."));
    device.setTooltip(TRANS("The sound card or audio interface to play through."));
    rate.setTooltip(TRANS("48000 Hz is a good default. Higher rates use more CPU."));
    buffer.setTooltip(TRANS("Smaller buffer = shorter delay between your hands and the sound, but more CPU. If you hear "
                      "crackles or the glitch counter goes up, choose a bigger one."));

    driver.onChange = [this]
    {
        if (driver.getText().isNotEmpty() && driver.getText() != audio.getCurrentDeviceType())
            showError(audio.setDeviceType(driver.getText()));
        refreshFromDevice();
    };
    device.onChange = [this]
    {
        if (device.getText().isNotEmpty() && device.getText() != audio.getStatus().deviceName)
            showError(audio.setOutputDevice(device.getText()));
        refreshFromDevice();
    };
    rate.onChange = [this]
    {
        if (const int id = rate.getSelectedId(); id > 0 && id != juce::roundToInt(audio.getStatus().sampleRate))
            showError(audio.setSampleRate(id));
        refreshFromDevice();
    };
    buffer.onChange = [this]
    {
        if (const int id = buffer.getSelectedId(); id > 0 && id != audio.getStatus().bufferSize)
            showError(audio.setBufferSize(id));
        refreshFromDevice();
    };

    styleBox(cueDeviceList);
    cueDeviceList.setTooltip(TRANS("The device your headphones are on (not the one the speakers play through)"));
    cueDeviceList.onChange = [this]
    {
        if (callbacks.setCueDevice && cueDeviceList.getText().isNotEmpty() && callbacks.cueDevice != nullptr &&
            cueDeviceList.getText() != callbacks.cueDevice->status().deviceName)
            showError(callbacks.setCueDevice(cueDeviceList.getText()));
        refreshFromDevice();
    };
    addChildComponent(cueDeviceList);

    bufferHint.setText(TRANS("Start with 256. Crackles? Pick a bigger buffer."), juce::dontSendNotification);
    bufferHint.setColour(juce::Label::textColourId, kDim);
    bufferHint.setFont(juce::FontOptions(13.0f));
    addAndMakeVisible(bufferHint);
    errorLabel.setColour(juce::Label::textColourId, kAccent);
    errorLabel.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    addAndMakeVisible(errorLabel);

    for (int i = 0; i < engine::kNumOutputLayouts; ++i)
    {
        auto& b = layoutButtons[static_cast<std::size_t>(i)];
        b.setButtonText(juce::translate(kLayouts[i].title));
        b.setClickingTogglesState(false);
        b.setColour(juce::TextButton::buttonColourId, kPanel);
        b.setColour(juce::TextButton::buttonOnColourId, kAccent.withAlpha(0.85f));
        b.setColour(juce::TextButton::textColourOffId, kText);
        b.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        b.setTooltip(layoutTooltip());
        b.onClick = [this, i] { selectLayout(static_cast<engine::OutputLayout>(i)); };
        addAndMakeVisible(b);
    }

    for (auto* b : {&toneSpeakers, &toneHeadphones, &toneStop, &resetGlitches})
    {
        b->setColour(juce::TextButton::buttonColourId, kPanel);
        b->setColour(juce::TextButton::textColourOffId, kText);
        addAndMakeVisible(b);
    }
    toneSpeakers.setTooltip(TRANS("A quiet 440 Hz beep on the master (speakers; left ear with a split cable)"));
    toneHeadphones.setTooltip(TRANS("A quiet 440 Hz beep on the cue (headphones; right ear with a split cable)"));
    toneSpeakers.onClick = [this] { playTone(engine::Bus::Master); };
    toneHeadphones.onClick = [this] { playTone(engine::Bus::Cue); };
    toneStop.onClick = [this] { stopTone(); };
    resetGlitches.setTooltip(TRANS("Start counting glitches (dropouts) from zero"));
    resetGlitches.onClick = [this]
    {
        glitchBaseline = status.xruns;
        repaint();
    };

    status = audio.getStatus();
    glitchBaseline = status.xruns;
    refreshFromDevice();
    setSize(kWidth, kHeight);
    startTimerHz(4);
}

AudioSettingsComponent::~AudioSettingsComponent()
{
    stopTone(); // don't leave a tone running after the window closes
}

int AudioSettingsComponent::glitchesSinceReset() const noexcept
{
    return std::max(0, status.xruns - glitchBaseline);
}

void AudioSettingsComponent::refreshFromDevice()
{
    status = audio.getStatus();
    const auto typeName = audio.getCurrentDeviceType();

    driver.clear(juce::dontSendNotification);
    const auto types = audio.getDeviceTypeNames();
    for (int i = 0; i < types.size(); ++i)
        driver.addItem(types[i], i + 1);
    driver.setText(typeName, juce::dontSendNotification);

    device.clear(juce::dontSendNotification);
    const auto devices = audio.getOutputDeviceNames(typeName);
    for (int i = 0; i < devices.size(); ++i)
        device.addItem(devices[i], i + 1);
    device.setText(status.deviceName, juce::dontSendNotification);

    rate.clear(juce::dontSendNotification);
    for (double r : audio.getAvailableSampleRates())
        rate.addItem(juce::String(juce::roundToInt(r)) + " Hz", juce::roundToInt(r));
    rate.setSelectedId(juce::roundToInt(status.sampleRate), juce::dontSendNotification);

    buffer.clear(juce::dontSendNotification);
    for (int size : audio.getAvailableBufferSizes())
        buffer.addItem(bufferText(size, status.sampleRate), size);
    buffer.setSelectedId(status.bufferSize, juce::dontSendNotification);

    const auto layout = callbacks.getLayout ? callbacks.getLayout() : engine::OutputLayout::StereoMaster;
    for (int i = 0; i < engine::kNumOutputLayouts; ++i)
        layoutButtons[static_cast<std::size_t>(i)].setToggleState(static_cast<int>(layout) == i,
                                                                  juce::dontSendNotification);
    // The headphone device list (P2-25): the main driver's other outputs.
    cueDeviceList.clear(juce::dontSendNotification);
    if (callbacks.cueDevice != nullptr)
    {
        const auto names = callbacks.cueDevice->availableDevices();
        for (int i = 0; i < names.size(); ++i)
            cueDeviceList.addItem(names[i], i + 1);
        cueDeviceList.setText(callbacks.cueDevice->status().deviceName, juce::dontSendNotification);
    }
    cueDeviceList.setVisible(callbacks.cueDevice != nullptr);
    cueDeviceList.setEnabled(layout == engine::OutputLayout::SeparateCueDevice);
    shownSetup = typeName + "|" + status.deviceName + "|" + juce::String(status.sampleRate) + "|" +
                 juce::String(status.bufferSize);
    repaint();
}

void AudioSettingsComponent::selectLayout(engine::OutputLayout layout)
{
    if (callbacks.setLayout)
        callbacks.setLayout(layout);
    refreshFromDevice();
}

void AudioSettingsComponent::showError(const juce::String& error)
{
    errorLabel.setText(error.isEmpty() ? juce::String() : TRANS("Couldn't change that:") + " " + error, juce::dontSendNotification);
}

void AudioSettingsComponent::playTone(engine::Bus bus)
{
    toneOn = true;
    engine.send(engine::SetTestTone{true, 440.0f, kToneGainDb, bus, 0.0f});
}

void AudioSettingsComponent::stopTone()
{
    if (!toneOn)
        return;
    toneOn = false;
    engine.send(engine::SetTestTone{false, 440.0f, kToneGainDb, engine::Bus::Master, 0.0f});
}

void AudioSettingsComponent::timerCallback()
{
    status = audio.getStatus();
    const auto setup = audio.getCurrentDeviceType() + "|" + status.deviceName + "|" + juce::String(status.sampleRate) +
                       "|" + juce::String(status.bufferSize);
    if (setup != shownSetup) // changed elsewhere (device unplugged, another window): show what's real
        refreshFromDevice();
    repaint(readouts);
    repaint(section2);
}

void AudioSettingsComponent::resized()
{
    auto area = getLocalBounds().reduced(16);
    constexpr int labelWidth = 130, row = 30;

    section1 = area.removeFromTop(28 + 4 * (row + 6) + 24);
    {
        auto s = section1.withTrimmedTop(28);
        juce::ComboBox* boxes[] = {&driver, &device, &rate, &buffer};
        for (int i = 0; i < 4; ++i)
        {
            auto r = s.removeFromTop(row);
            rowLabels[static_cast<std::size_t>(i)] = r.removeFromLeft(labelWidth);
            boxes[i]->setBounds(r.withWidth(std::min(r.getWidth(), 420)));
            s.removeFromTop(6);
        }
        auto hintRow = s.removeFromTop(22).withTrimmedLeft(labelWidth);
        bufferHint.setBounds(hintRow);
    }
    area.removeFromTop(10);

    section2 = area.removeFromTop(28 + 118);
    {
        auto s = section2.withTrimmedTop(28);
        const int w = (s.getWidth() - (engine::kNumOutputLayouts - 1) * 8) / engine::kNumOutputLayouts;
        for (int i = 0; i < engine::kNumOutputLayouts; ++i)
        {
            auto card = s.removeFromLeft(w);
            s.removeFromLeft(8);
            layoutButtons[static_cast<std::size_t>(i)].setBounds(card.removeFromTop(30));
            if (i == static_cast<int>(engine::OutputLayout::SeparateCueDevice))
                cueDeviceList.setBounds(card.withTrimmedTop(4 + 34).removeFromTop(24).reduced(8, 0));
        }
    }
    area.removeFromTop(10);

    section3 = area;
    {
        auto s = section3.withTrimmedTop(28);
        auto tones = s.removeFromTop(32);
        toneSpeakers.setBounds(tones.removeFromLeft(180));
        tones.removeFromLeft(8);
        toneHeadphones.setBounds(tones.removeFromLeft(180));
        tones.removeFromLeft(8);
        toneStop.setBounds(tones.removeFromLeft(110));
        s.removeFromTop(10);
        readouts = s.removeFromTop(110);
        resetGlitches.setBounds(readouts.getX() + 220 + 110, readouts.getY() + 28, 70, 26); // beside the count
        errorLabel.setBounds(s.removeFromTop(24));
    }
}

void AudioSettingsComponent::paint(juce::Graphics& g)
{
    g.fillAll(kBackground);
    const auto heading = [&g](juce::Rectangle<int> r, const juce::String& number, const juce::String& text)
    {
        auto line = r.removeFromTop(24);
        g.setColour(kAccent);
        g.fillEllipse(line.removeFromLeft(24).toFloat().reduced(1.0f));
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
        g.drawText(number, line.withX(r.getX()).withWidth(24), juce::Justification::centred);
        g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
        g.drawText(text, line.withTrimmedLeft(8), juce::Justification::centredLeft);
    };
    heading(section1, "1", TRANS("Sound card"));
    heading(section2, "2", TRANS("Headphones"));
    heading(section3, "3", TRANS("Check"));

    g.setColour(kDim);
    g.setFont(juce::FontOptions(14.0f));
    const juce::String labels[] = {TRANS("Driver"), TRANS("Output device"), TRANS("Sample rate"), TRANS("Buffer size")};
    for (int i = 0; i < 4; ++i)
        g.drawText(labels[i], rowLabels[static_cast<std::size_t>(i)], juce::Justification::centredLeft);

    // Layout cards: one line of explanation and where each sound goes.
    const auto& e = engine.readState();
    for (int i = 0; i < engine::kNumOutputLayouts; ++i)
    {
        const auto button = layoutButtons[static_cast<std::size_t>(i)].getBounds();
        auto card = juce::Rectangle<int>(button.getX(), button.getBottom() + 4, button.getWidth(),
                                         section2.getBottom() - button.getBottom() - 4);
        g.setColour(kPanel);
        g.fillRoundedRectangle(card.toFloat(), 6.0f);
        auto inner = card.reduced(8, 4);
        g.setColour(kDim);
        g.setFont(juce::FontOptions(12.0f));
        g.drawFittedText(juce::translate(kLayouts[i].line), inner.removeFromTop(30), juce::Justification::topLeft, 2);
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        const auto chip = [&g, &inner](const juce::String& text, juce::Colour c)
        {
            auto r = inner.removeFromLeft(std::min(inner.getWidth(), 18 + static_cast<int>(text.length()) * 7));
            g.setColour(c.withAlpha(0.25f));
            g.fillRoundedRectangle(r.toFloat().reduced(0.0f, 2.0f), 4.0f);
            g.setColour(c);
            g.drawText(text, r, juce::Justification::centred);
            inner.removeFromLeft(6);
        };
        if (i == static_cast<int>(engine::OutputLayout::SeparateCueDevice))
        {
            // The headphone device's state under its list.
            inner.removeFromTop(30); // the list
            const auto st = callbacks.cueDevice != nullptr ? callbacks.cueDevice->status() : engine::CueDevice::Status{};
            if (e.outputLayout != engine::OutputLayout::SeparateCueDevice)
                chip(TRANS("speakers + headphones"), kDim);
            else if (!st.open)
                chip(TRANS("no headphone device"), kAccent);
            else
                chip(st.playing ? TRANS("cue") + " +" + juce::String(juce::roundToInt(st.delayMs)) + " ms" : TRANS("starting"),
                     st.dropouts == 0 ? kCue : kAccent);
            continue;
        }
        if (i == static_cast<int>(engine::OutputLayout::StereoMaster))
            chip(TRANS("1/2: master"), kGood);
        else if (i == static_cast<int>(engine::OutputLayout::FourChannel))
        {
            chip(TRANS("1/2: master"), kGood);
            chip(TRANS("3/4: cue"), kCue);
        }
        else
        {
            chip(TRANS("L: master"), kGood);
            chip(TRANS("R: cue"), kCue);
        }
    }
    // Warn when the chosen layout can't reach the headphones on this device.
    if (e.outputLayout == engine::OutputLayout::FourChannel && !e.cueRouted)
    {
        g.setColour(kCue);
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.drawText(TRANS("This device has only") + " " + juce::String(audio.getMaxOutputChannelCount()) + " " +
                       TRANS("outputs: the headphones won't hear the cue. Try Split cable."),
                   section2.withTrimmedLeft(140).removeFromTop(24), juce::Justification::centredRight);
    }

    // Readouts.
    auto r = readouts;
    auto left = r.removeFromLeft(200);
    g.setColour(kDim);
    g.setFont(juce::FontOptions(13.0f));
    g.drawText(TRANS("Delay (hands to ears)"), left.removeFromTop(18), juce::Justification::centredLeft);
    const auto rating = rateLatency(status.totalOutputLatencyMs);
    const auto colour = rating == LatencyRating::Great ? kGood : rating == LatencyRating::Good ? kCue : kAccent;
    g.setColour(status.isOpen ? colour : kDim);
    g.setFont(juce::FontOptions(34.0f, juce::Font::bold));
    g.drawText(status.isOpen ? juce::String(status.totalOutputLatencyMs, 1) + " ms" : juce::String("--"),
               left.removeFromTop(42), juce::Justification::centredLeft);
    g.setFont(juce::FontOptions(13.0f));
    g.drawText(!status.isOpen                   ? TRANS("No sound card open")
               : rating == LatencyRating::Great ? TRANS("Great: fine for scratching")
               : rating == LatencyRating::Good  ? TRANS("Good: fine for mixing")
                                                : TRANS("High: try a smaller buffer"),
               left.removeFromTop(18), juce::Justification::centredLeft);
    g.setColour(kDim);
    g.drawText(TRANS("buffer") + " " + juce::String(status.bufferMs, 1) + " ms + " + TRANS("driver") + " " +
                   juce::String(status.outputLatencyMs, 1) + " ms",
               left.removeFromTop(18), juce::Justification::centredLeft);

    auto right = r.withTrimmedLeft(20);
    g.setColour(kDim);
    g.drawText(TRANS("Glitches (dropouts)"), right.removeFromTop(18).withWidth(200), juce::Justification::centredLeft);
    const int glitches = glitchesSinceReset();
    g.setColour(glitches == 0 ? kGood : kAccent);
    g.setFont(juce::FontOptions(34.0f, juce::Font::bold));
    g.drawText(juce::String(glitches), right.removeFromTop(42).withWidth(100), juce::Justification::centredLeft);
    g.setColour(kDim);
    g.setFont(juce::FontOptions(13.0f));
    g.drawText(glitches == 0 ? TRANS("None. Play a track for a while to be sure.") : TRANS("Crackles? Pick a bigger buffer."),
               right.removeFromTop(18), juce::Justification::centredLeft);
    g.drawText(TRANS("Audio CPU") + " " + juce::String(juce::roundToInt(100.0 * status.cpuLoad)) + " %    " +
                   juce::String(juce::roundToInt(status.sampleRate)) + " Hz, " + juce::String(status.bufferSize) + " " +
                   TRANS("samples") + ", " + juce::String(e.outputChannels) + " " + TRANS("outputs"),
               right.removeFromTop(18), juce::Justification::centredLeft);
}

void showAudioSettingsWindow(engine::AudioDeviceService& audio, engine::AudioEngine& engine,
                             AudioSettingsComponent::Callbacks callbacks, juce::Component* parent)
{
    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned(new AudioSettingsComponent(audio, engine, std::move(callbacks))); // JUCE takes ownership
    options.dialogTitle = TRANS("Audio settings");
    options.componentToCentreAround = parent;
    options.dialogBackgroundColour = kBackground;
    options.escapeKeyTriggersCloseButton = true;
    options.useNativeTitleBar = true;
    options.resizable = false;
    options.launchAsync();
}

} // namespace devildj::app
