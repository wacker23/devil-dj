#include "MicSettingsPanel.h"
#include "ui/Theme.h"

#include "ui/MixerView.h"
#include "util/Log.h"

namespace devildj::app
{

namespace
{
const juce::Colour& kBackground = ::devildj::ui::theme::ground;
const juce::Colour& kText = ::devildj::ui::theme::text;
const juce::Colour& kDim = ::devildj::ui::theme::dim;

using engine::ChannelParam;
using engine::ParamId;
using ui::MixerView;
using S = ui::ValueControl::Style;

ParamId micParam(ChannelParam p)
{
    return engine::channelParam(engine::kMicChannel, p);
}

double depthDb(double knob) noexcept
{
    return -40.0 * (1.0 - std::clamp(knob, 0.0, 1.0)); // left -40 dB .. right 0 (no ducking)
}

double depthKnob(double db) noexcept
{
    return std::clamp(1.0 + db / 40.0, 0.0, 1.0);
}
} // namespace

void MicSettingsPanel::apply(const MicSettings& s, engine::AudioEngine& engine, engine::AudioDeviceService& audio)
{
    engine.send(engine::SetParam{ParamId::TalkoverDepth, s.talkoverDepthDb});
    engine.send(engine::SetParam{ParamId::FeedbackReducer, s.feedbackReducer ? 1.0f : 0.0f});
    if (const auto error = audio.setMicInput(s.enabled ? s.device : juce::String(), s.channel); error.isNotEmpty())
        util::logWarning("Microphone: {}", error.toStdString());
    if (!s.enabled)
        engine.send(engine::SetParam{ParamId::MicOn, 0.0f});
}

MicSettingsPanel::MicSettingsPanel(engine::AudioEngine& e, engine::AudioDeviceService& a, MicSettings s)
    : engine(e)
    , audio(a)
    , settings(std::move(s))
{
    for (auto* b : {&useMic, &micOn, &cue, &talkover, &reducer})
    {
        b->setColour(juce::ToggleButton::textColourId, kText);
        addAndMakeVisible(*b);
    }
    useMic.setToggleState(settings.enabled, juce::dontSendNotification);
    useMic.setTooltip("Opens the input (the audio restarts for a moment - do it before the set)");
    useMic.onClick = [this]
    {
        settings.enabled = useMic.getToggleState();
        if (settings.enabled && settings.device.isEmpty() && device.getNumItems() > 0)
            settings.device = device.getItemText(0);
        changed(true);
    };
    fillDevices();
    device.onChange = [this]
    {
        settings.device = device.getText();
        settings.channel = 0;
        changed(true);
    };
    channel.onChange = [this]
    {
        settings.channel = std::max(0, channel.getSelectedId() - 1);
        changed(true);
    };
    addAndMakeVisible(device);
    addAndMakeVisible(channel);

    micOn.onClick = [this] { send(ParamId::MicOn, micOn.getToggleState() ? 1.0 : 0.0); };
    cue.onClick = [this] { send(micParam(ChannelParam::Cue), cue.getToggleState() ? 1.0 : 0.0); };
    talkover.setTooltip("While you speak, the music goes down by DEPTH");
    talkover.onClick = [this] { send(ParamId::Talkover, talkover.getToggleState() ? 1.0 : 0.0); };
    reducer.setToggleState(settings.feedbackReducer, juce::dontSendNotification);
    reducer.setTooltip("A howl (one frequency ringing) gets a narrow notch");
    reducer.onClick = [this]
    {
        settings.feedbackReducer = reducer.getToggleState();
        send(ParamId::FeedbackReducer, settings.feedbackReducer ? 1.0 : 0.0);
        changed(false);
    };
    reset.setTooltip("Forget the notches (a new room, or the mic moved)");
    reset.onClick = [this] { engine.send(engine::ResetFeedbackReducer{}); };
    addAndMakeVisible(reset);

    level = std::make_unique<ui::ValueControl>("LEVEL", S::Knob, 1.0);
    level->onChange = [this](double v) { send(micParam(ChannelParam::Fader), v); };
    trim = std::make_unique<ui::ValueControl>("TRIM", S::Knob, 0.5);
    trim->onChange = [this](double v) { send(micParam(ChannelParam::Trim), MixerView::trimDb(v)); };
    trim->valueText = [](double v) { return juce::String(MixerView::trimDb(v), 1) + " dB"; };
    hi = std::make_unique<ui::ValueControl>("HI", S::Knob, 0.5);
    mid = std::make_unique<ui::ValueControl>("MID", S::Knob, 0.5);
    low = std::make_unique<ui::ValueControl>("LOW", S::Knob, 0.5);
    for (auto [knob, band] : {std::pair{hi.get(), ChannelParam::EqHigh}, std::pair{mid.get(), ChannelParam::EqMid},
                              std::pair{low.get(), ChannelParam::EqLow}})
    {
        knob->onChange = [this, band = band](double v) { send(micParam(band), MixerView::eqDb(v, false)); };
        knob->valueText = [](double v) { return juce::String(MixerView::eqDb(v, false), 1) + " dB"; };
    }
    depth = std::make_unique<ui::ValueControl>("DEPTH", S::Knob, depthKnob(-12.0));
    depth->setValue(depthKnob(settings.talkoverDepthDb), false);
    depth->valueText = [](double v) { return juce::String(depthDb(v), 0) + " dB"; };
    depth->onChange = [this](double v)
    {
        settings.talkoverDepthDb = static_cast<float>(depthDb(v));
        send(ParamId::TalkoverDepth, settings.talkoverDepthDb);
        changed(false);
    };
    for (auto* k : {level.get(), trim.get(), hi.get(), mid.get(), low.get(), depth.get()})
        addAndMakeVisible(*k);
    meter = std::make_unique<ui::LevelMeterView>(
        [this]
        {
            const auto& c = engine.readState().channels[engine::kMicChannel];
            return std::pair<float, float>{c.peakL, c.peakR};
        });
    addAndMakeVisible(*meter);
    startTimerHz(15);
    timerCallback();
    setSize(560, 380);
}

MicSettingsPanel::~MicSettingsPanel() = default;

void MicSettingsPanel::fillDevices()
{
    device.clear(juce::dontSendNotification);
    const auto names = audio.getInputDeviceNames();
    for (int i = 0; i < names.size(); ++i)
        device.addItem(names[i], i + 1);
    if (const int i = names.indexOf(settings.device); i >= 0)
        device.setSelectedId(i + 1, juce::dontSendNotification);
    else if (names.size() > 0)
        device.setText(settings.device.isNotEmpty() ? settings.device : names[0], juce::dontSendNotification);
    device.setTextWhenNoChoicesAvailable("No microphone found");
    fillChannels();
}

void MicSettingsPanel::fillChannels()
{
    channel.clear(juce::dontSendNotification);
    auto names = audio.getMicInputChannelNames();
    if (names.isEmpty())
        names = {"Input 1", "Input 2"};
    for (int i = 0; i < names.size(); ++i)
        channel.addItem(names[i], i + 1);
    channel.setSelectedId(std::clamp(settings.channel, 0, names.size() - 1) + 1, juce::dontSendNotification);
}

void MicSettingsPanel::changed(bool reopen)
{
    if (reopen)
    {
        apply(settings, engine, audio);
        fillChannels();
    }
    if (onChanged)
        onChanged(settings);
}

void MicSettingsPanel::send(ParamId id, double value)
{
    engine.send(engine::SetParam{id, static_cast<float>(value)});
}

void MicSettingsPanel::timerCallback()
{
    const auto& s = engine.readState();
    const auto& c = s.channels[engine::kMicChannel];
    micOn.setToggleState(s.micOn, juce::dontSendNotification);
    micOn.setEnabled(s.micInputs > 0 || s.micOn);
    talkover.setToggleState(s.talkover, juce::dontSendNotification);
    cue.setToggleState(c.cue, juce::dontSendNotification);
    const auto show = [](ui::ValueControl& k, double v)
    {
        if (!k.isMouseButtonDown())
            k.setValue(v, false);
    };
    show(*level, c.fader);
    show(*trim, MixerView::trimKnob(c.trimDb));
    show(*low, MixerView::eqKnob(c.eqDb[0], false));
    show(*mid, MixerView::eqKnob(c.eqDb[1], false));
    show(*hi, MixerView::eqKnob(c.eqDb[2], false));
    meter->repaint();

    juce::String notches;
    if (!s.feedbackReducer)
        notches = "Feedback reducer off";
    else if (s.feedbackNotches == 0)
        notches = "No howl found";
    else
    {
        notches = juce::String(s.feedbackNotches) + (s.feedbackNotches == 1 ? " notch: " : " notches: ");
        for (int n = 0; n < s.feedbackNotches; ++n)
            notches << (n > 0 ? ", " : "") << juce::String(juce::roundToInt(s.feedbackNotchHz[static_cast<std::size_t>(n)]))
                    << " Hz";
    }
    juce::String input = s.micInputs > 0          ? "Input open: " + audio.getMicInputDevice()
                         : settings.enabled       ? juce::String("The input didn't open - check the device (and Windows' "
                                                                 "microphone privacy setting)")
                                                  : juce::String("Tick \"Use a microphone\" to open the input");
    if (s.duckGainDb < -0.5f)
        input << "   (talkover: music " << juce::String(juce::roundToInt(s.duckGainDb)) << " dB)";
    if (notches != notchText || input != inputText)
    {
        notchText = notches;
        inputText = input;
        repaint();
    }
}

void MicSettingsPanel::resized()
{
    auto area = getLocalBounds().reduced(12);
    auto top = area.removeFromTop(26);
    useMic.setBounds(top.removeFromLeft(160));
    channel.setBounds(top.removeFromRight(130));
    top.removeFromRight(6);
    device.setBounds(top);
    area.removeFromTop(26); // the input line
    auto toggles = area.removeFromTop(26);
    micOn.setBounds(toggles.removeFromLeft(100));
    cue.setBounds(toggles.removeFromLeft(240));
    area.removeFromTop(6);
    meter->setBounds(area.removeFromRight(18).withTrimmedBottom(90));
    auto knobs = area.removeFromTop(90);
    const int w = knobs.getWidth() / 5;
    for (auto* k : {level.get(), trim.get(), hi.get(), mid.get(), low.get()})
        k->setBounds(knobs.removeFromLeft(w).reduced(6, 0));
    area.removeFromTop(10);
    auto talk = area.removeFromTop(70);
    talkover.setBounds(talk.removeFromLeft(120).withSizeKeepingCentre(120, 26));
    depth->setBounds(talk.removeFromLeft(w).reduced(6, 0));
    area.removeFromTop(8);
    auto fb = area.removeFromTop(26);
    reducer.setBounds(fb.removeFromLeft(170));
    reset.setBounds(fb.removeFromLeft(70).reduced(0, 1));
}

void MicSettingsPanel::paint(juce::Graphics& g)
{
    g.fillAll(kBackground);
    g.setFont(juce::FontOptions(13.0f));
    auto area = getLocalBounds().reduced(12);
    area.removeFromTop(26);
    g.setColour(kDim);
    g.drawText(inputText, area.removeFromTop(26), juce::Justification::centredLeft, true);
    auto fb = getLocalBounds().reduced(12);
    fb = fb.withTop(reducer.getBottom() + 4).withHeight(22);
    g.drawText(notchText, fb, juce::Justification::centredLeft, true);
}

} // namespace devildj::app
