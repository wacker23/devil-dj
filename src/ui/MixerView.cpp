#include "MixerView.h"
#include "ui/Icons.h"
#include "ui/Theme.h"
#include "util/PaintProfiler.h"

#include "dsp/fx/ColorFx.h"

#include <algorithm>
#include <cmath>

namespace devildj::ui
{

namespace
{
const juce::Colour& kBackground = ::devildj::ui::theme::ground;
const juce::Colour& kPanel = ::devildj::ui::theme::panel;
const juce::Colour& kAccent = ::devildj::ui::theme::accent;
const juce::Colour& kCueColour = ::devildj::ui::theme::amber;
const juce::Colour& kText = ::devildj::ui::theme::soft;
constexpr double kKill = -1000.0;

juce::String dbText(double db)
{
    if (db <= -100.0)
        return db <= kKill ? "kill" : "-inf";
    return (db > 0.0 ? "+" : "") + juce::String(db, 1) + " dB";
}
} // namespace

// ---- mappings ----

double MixerView::trimDb(double knob) noexcept
{
    return -12.0 + 24.0 * std::clamp(knob, 0.0, 1.0);
}

double MixerView::trimKnob(double db) noexcept
{
    return std::clamp((db + 12.0) / 24.0, 0.0, 1.0);
}

double MixerView::eqDb(double knob, bool isolator) noexcept
{
    knob = std::clamp(knob, 0.0, 1.0);
    if (knob >= 0.5)
        return 6.0 * (2.0 * knob - 1.0);
    if (isolator) // left half: gain falls linearly to a full kill
        return knob <= 0.0 ? kKill : 20.0 * std::log10(2.0 * knob);
    return -26.0 * (1.0 - 2.0 * knob);
}

double MixerView::eqKnob(double db, bool isolator) noexcept
{
    if (db >= 0.0)
        return std::clamp(0.5 + db / 12.0, 0.5, 1.0);
    if (isolator)
        return std::isinf(db) || db <= -100.0 ? 0.0 : std::clamp(0.5 * std::pow(10.0, db / 20.0), 0.0, 0.5);
    return std::isinf(db) ? 0.0 : std::clamp(0.5 * (1.0 + db / 26.0), 0.0, 0.5);
}

double MixerView::levelDb(double knob) noexcept
{
    knob = std::clamp(knob, 0.0, 1.0);
    if (knob >= 0.5)
        return 6.0 * (2.0 * knob - 1.0);
    return knob <= 0.0 ? -100.0 : 20.0 * std::log10(2.0 * knob);
}

double MixerView::levelKnob(double db) noexcept
{
    if (db >= 0.0)
        return std::clamp(0.5 + db / 12.0, 0.5, 1.0);
    return db <= -100.0 ? 0.0 : std::clamp(0.5 * std::pow(10.0, db / 20.0), 0.0, 0.5);
}

// ---- view ----

MixerView::MixerView(engine::AudioEngine& audioEngine)
    : engine(audioEngine)
    , vblank(this, [this] { refresh(); })
{
    using S = ValueControl::Style;
    using P = engine::ChannelParam;
    for (int ch = 0; ch < kChannels; ++ch)
    {
        auto& c = channels[static_cast<std::size_t>(ch)];
        const auto param = [ch](P p) { return engine::channelParam(ch, p); };
        const auto isolator = [this, ch]
        { return engine.readState().channels[static_cast<std::size_t>(ch)].eqMode == 1; };

        c.trim = std::make_unique<ValueControl>("TRIM", S::Knob, 0.5);
        c.trim->onChange = [this, param](double v) { send(param(P::Trim), trimDb(v)); };
        c.trim->valueText = [](double v) { return dbText(trimDb(v)); };

        const std::pair<std::unique_ptr<ValueControl>*, P> bands[] = {
            {&c.hi, P::EqHigh}, {&c.mid, P::EqMid}, {&c.low, P::EqLow}};
        const char* const names[] = {"HI", "MID", "LOW"};
        for (int b = 0; b < 3; ++b)
        {
            auto& knob = *bands[b].first;
            const auto which = bands[b].second;
            knob = std::make_unique<ValueControl>(names[b], S::Knob, 0.5);
            knob->onChange = [this, param, which, isolator](double v) { send(param(which), eqDb(v, isolator())); };
            knob->valueText = [isolator](double v) { return dbText(eqDb(v, isolator())); };
        }

        c.filter = std::make_unique<ValueControl>("FILTER", S::Knob, 0.5);
        c.filter->setAccent(::devildj::ui::theme::deckB);
        c.filter->onChange = [this, param](double v) { send(param(P::Filter), v); };
        c.filter->valueText = [this](double v) { return colorKnobText(engine.readState().colorFx, v); };

        c.fader = std::make_unique<ValueControl>(juce::String::charToString(static_cast<juce::juce_wchar>(
                                                     engine::deckLetter(static_cast<engine::DeckId>(ch)))),
                                                 S::VerticalFader, 1.0);
        c.fader->onChange = [this, param](double v) { send(param(P::Fader), v); };
        c.fader->valueText = [](double v) { return juce::String(juce::roundToInt(100.0 * v)) + " %"; };

        c.cue = std::make_unique<juce::TextButton>("CUE");
        c.cue->setClickingTogglesState(false);
        icons::setIcon(*c.cue, icons::Icon::Phones); // P8-01
        c.cue->setColour(juce::TextButton::buttonColourId, kPanel);
        c.cue->setColour(juce::TextButton::buttonOnColourId, kCueColour);
        c.cue->setColour(juce::TextButton::textColourOnId, juce::Colours::black);
        c.cue->setWantsKeyboardFocus(false);
        c.cue->setTooltip("Headphone cue (Ctrl+E / Ctrl+O)");
        c.cue->onClick = [this, param, ch]
        {
            const bool on = engine.readState().channels[static_cast<std::size_t>(ch)].cue;
            send(param(P::Cue), on ? 0.0 : 1.0);
        };

        // Crossfader side (P7-01): A -> THRU -> B; the engine's value is shown every frame.
        c.assign = std::make_unique<juce::TextButton>("A");
        c.assign->setColour(juce::TextButton::buttonColourId, kPanel);
        c.assign->setWantsKeyboardFocus(false);
        c.assign->setTooltip("Crossfader side of this channel: A, THRU (not on the crossfader) or B - click to change");
        c.assign->onClick = [this, param, ch]
        {
            const int now = engine.readState().channels[static_cast<std::size_t>(ch)].crossfaderAssign;
            send(param(P::CrossfaderAssign), nextAssign(now));
        };

        c.meter = std::make_unique<LevelMeterView>(
            [this, ch]
            {
                const auto& s = engine.readState().channels[static_cast<std::size_t>(ch)];
                return std::pair<float, float>{s.peakL, s.peakR};
            });

        for (auto* comp :
             std::initializer_list<juce::Component*>{c.trim.get(), c.hi.get(), c.mid.get(), c.low.get(), c.filter.get(),
                                                     c.fader.get(), c.cue.get(), c.assign.get(), c.meter.get()})
            addChildComponent(comp);
    }

    xfader = std::make_unique<ValueControl>("", S::HorizontalFader, 0.5);
    xfader->onChange = [this](double v) { send(engine::ParamId::Crossfader, v); };
    // Color FX (P3-10): what the FILTER knobs do.
    colorButton.setColour(juce::TextButton::buttonColourId, kPanel);
    colorButton.setColour(juce::TextButton::textColourOffId, ::devildj::ui::theme::deckB);
    colorButton.setWantsKeyboardFocus(false);
    colorButton.setTooltip("Color FX: what the channels' FILTER knobs do - filter, space, dub echo, noise, crush, "
                           "pitch (centre = off, left / right two characters)");
    colorButton.onClick = [this]
    {
        juce::PopupMenu m;
        m.addSectionHeader("Color FX (the FILTER knobs)");
        const int now = engine.readState().colorFx;
        for (int t = 0; t < dsp::fx::ColorFx::kTypeCount; ++t)
            m.addItem(dsp::fx::ColorFx::typeName(static_cast<dsp::fx::ColorFx::Type>(t)), true, now == t,
                      [this, t]
                      {
                          engine.send(engine::SetColorFx{static_cast<std::uint8_t>(t)});
                          if (onColorFx)
                              onColorFx(t);
                      });
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&colorButton));
    };
    addAndMakeVisible(colorButton);
    // Microphone (P7-03).
    for (auto* b : {&micButton, &talkButton})
    {
        b->setColour(juce::TextButton::buttonColourId, kPanel);
        b->setColour(juce::TextButton::buttonOnColourId, ::devildj::ui::theme::accent);
        b->setColour(juce::TextButton::textColourOffId, kText);
        b->setWantsKeyboardFocus(false);
        b->addMouseListener(this, false);
        addAndMakeVisible(*b);
    }
    micButton.setTooltip("Microphone on / off (right-click: microphone settings)");
    talkButton.setTooltip("Talkover: the music goes down while you speak");
    micButton.onClick = [this] { toggleMic(); };
    talkButton.onClick = [this] { toggleTalkover(); };
    masterLevel = std::make_unique<ValueControl>("MASTER", S::Knob, 0.5);
    masterLevel->onChange = [this](double v) { send(engine::ParamId::MasterGain, levelDb(v)); };
    masterLevel->valueText = [](double v) { return dbText(levelDb(v)); };
    cueMix = std::make_unique<ValueControl>("CUE/MST", S::Knob, 0.5);
    cueMix->setAccent(kCueColour);
    cueMix->onChange = [this](double v) { send(engine::ParamId::CueMix, v); };
    cueMix->valueText = [](double v)
    {
        return v <= 0.0 ? juce::String("cue") : v >= 1.0 ? juce::String("master") : juce::String(v, 2);
    };
    phonesLevel = std::make_unique<ValueControl>("PHONES", S::Knob, 0.5);
    phonesLevel->setAccent(kCueColour);
    phonesLevel->onChange = [this](double v) { send(engine::ParamId::HeadphoneLevel, levelDb(v)); };
    phonesLevel->valueText = [](double v) { return dbText(levelDb(v)); };
    masterMeter = std::make_unique<LevelMeterView>(
        [this]
        {
            const auto& s = engine.readState();
            return std::pair<float, float>{s.masterPeakL, s.masterPeakR};
        });
    for (auto* comp : std::initializer_list<juce::Component*>{xfader.get(), masterLevel.get(), cueMix.get(),
                                                              phonesLevel.get(), masterMeter.get()})
        addAndMakeVisible(comp);
    setFourChannels(false); // shows A and B (needs every control made: it lays them out)
    refresh();
}

MixerView::~MixerView() = default;

void MixerView::toggleMic()
{
    const auto& s = engine.readState();
    if (s.micInputs == 0 && !s.micOn)
    {
        if (onMicSettings) // no mic chosen yet: say where
            onMicSettings();
        return;
    }
    send(engine::ParamId::MicOn, s.micOn ? 0.0 : 1.0);
}

void MixerView::toggleTalkover()
{
    send(engine::ParamId::Talkover, engine.readState().talkover ? 0.0 : 1.0);
}

void MixerView::mouseDown(const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() && (e.eventComponent == &micButton || e.eventComponent == &talkButton) && onMicSettings)
        onMicSettings();
}

void MixerView::setFourChannels(bool on)
{
    fourChannels = on;
    for (int ch = 0; ch < kChannels; ++ch)
    {
        auto& c = channels[static_cast<std::size_t>(ch)];
        const bool visible = ch < 2 || on;
        for (auto* comp : std::initializer_list<juce::Component*>{c.trim.get(), c.hi.get(), c.mid.get(), c.low.get(),
                                                                  c.filter.get(), c.fader.get(), c.cue.get(),
                                                                  c.assign.get(), c.meter.get()})
            comp->setVisible(visible);
    }
    resized();
    repaint();
}

std::vector<int> MixerView::columnOrder() const
{
    return fourChannels ? std::vector<int>{2, 0, 1, 3} : std::vector<int>{0, 1};
}

juce::String MixerView::assignText(int assign)
{
    return assign == 0 ? "A" : assign == 2 ? "B" : "THRU";
}

void MixerView::send(engine::ParamId id, double value)
{
    engine.send(engine::SetParam{id, static_cast<float>(value)});
}

void MixerView::show(ValueControl& c, double v)
{
    if (!c.isBeingChanged())
        c.setValue(v, false);
}

juce::String MixerView::colorKnobText(int type, double knob)
{
    using T = dsp::fx::ColorFx::Type;
    const double s = dsp::fx::ColorFx::signedAmount(knob);
    if (static_cast<T>(type) == T::Filter)
    {
        const auto t = engine::ChannelStrip::filterTarget(knob);
        if (t.dry >= 1.0)
            return "off";
        return t.lowPass > 0.0 ? "LP " + juce::String(juce::roundToInt(t.lowPassHz)) + " Hz"
                               : "HP " + juce::String(juce::roundToInt(t.highPassHz)) + " Hz";
    }
    if (s == 0.0)
        return "off";
    const auto percent = juce::String(juce::roundToInt(std::abs(s) * 100.0)) + " %";
    switch (static_cast<T>(type))
    {
        case T::Space:
            return (s < 0.0 ? "dark " : "airy ") + percent;
        case T::DubEcho:
            return (s < 0.0 ? "dark " : "bright ") + percent;
        case T::Noise:
            return (s < 0.0 ? "low-pass " : "high-pass ") + percent;
        case T::Crush:
            return (s < 0.0 ? "bits " : "rate ") + percent;
        case T::Pitch:
            return (s > 0.0 ? "+" : "") + juce::String(12.0 * s, 1) + " st";
        default:
            return percent;
    }
}

void MixerView::refresh()
{
    const auto& s = engine.readState();
    for (int ch = 0; ch < kChannels; ++ch)
    {
        auto& c = channels[static_cast<std::size_t>(ch)];
        const auto& st = s.channels[static_cast<std::size_t>(ch)];
        const bool iso = st.eqMode == 1;
        show(*c.trim, trimKnob(st.trimDb));
        show(*c.hi, eqKnob(st.eqDb[2], iso));
        show(*c.mid, eqKnob(st.eqDb[1], iso));
        show(*c.low, eqKnob(st.eqDb[0], iso));
        show(*c.filter, st.filter);
        show(*c.fader, st.fader);
        c.cue->setToggleState(st.cue, juce::dontSendNotification);
        if (const auto text = assignText(st.crossfaderAssign); c.assign->getButtonText() != text)
            c.assign->setButtonText(text);
        c.meter->repaint();
    }
    if (s.colorFx != shownColor) // the FILTER knobs' label follows the color FX
    {
        shownColor = s.colorFx;
        const auto name = juce::String(dsp::fx::ColorFx::typeName(static_cast<dsp::fx::ColorFx::Type>(s.colorFx)));
        colorButton.setButtonText(name.toUpperCase());
        for (auto& c : channels)
            c.filter->setLabel(name.toUpperCase());
    }
    show(*xfader, s.crossfader);
    show(*masterLevel, levelKnob(s.masterGainDb));
    show(*cueMix, s.cueMix);
    show(*phonesLevel, levelKnob(s.headphoneLevelDb));
    masterMeter->repaint();
    micButton.setToggleState(s.micOn, juce::dontSendNotification); // P7-03
    talkButton.setToggleState(s.talkover, juce::dontSendNotification);
    micButton.setAlpha(s.micInputs > 0 || s.micOn ? 1.0f : 0.55f);
    for (const auto& h : headers)
        repaint(h);
}

void MixerView::resized()
{
    auto area = getLocalBounds().reduced(8);
    auto bottom = area.removeFromBottom(34);
    xfader->setBounds(bottom.withSizeKeepingCentre(std::min(240, bottom.getWidth()), 30));
    area.removeFromBottom(6);

    // Columns: A | centre | B, or C A | centre | B D (P7-01) - the centre as wide as a channel.
    const auto order = columnOrder();
    const int perSide = static_cast<int>(order.size()) / 2;
    const int column = area.getWidth() / (static_cast<int>(order.size()) + 1);
    for (int i = 0; i < static_cast<int>(order.size()); ++i)
    {
        const int ch = order[static_cast<std::size_t>(i)];
        const bool leftSide = i < perSide;
        const int x = leftSide ? area.getX() + i * column : area.getRight() - (static_cast<int>(order.size()) - i) * column;
        auto col = area.withX(x).withWidth(column);
        auto& c = channels[static_cast<std::size_t>(ch)];
        headers[static_cast<std::size_t>(ch)] = col.removeFromTop(14);
        // Knob rows shrink on short windows (42 px down to 30) so the fader keeps at least ~70 px.
        const int knobRow = std::clamp((col.getHeight() - 32 - 22 - 70) / 5, 30, 42);
        for (auto* knob : {c.trim.get(), c.hi.get(), c.mid.get(), c.low.get(), c.filter.get()})
            knob->setBounds(
                col.removeFromTop(knobRow).withSizeKeepingCentre(std::min(100, col.getWidth()), knobRow - 2));
        col.removeFromTop(4);
        c.cue->setBounds(col.removeFromTop(24).reduced(std::min(10, column / 8), 0));
        col.removeFromTop(2);
        c.assign->setBounds(col.removeFromTop(18).reduced(std::min(14, column / 6), 0)); // crossfader side (P7-01)
        col.removeFromTop(4);
        // Fader with the channel meter on the side facing the middle.
        auto faderArea = col;
        auto meterArea = leftSide ? faderArea.removeFromRight(12) : faderArea.removeFromLeft(12);
        c.meter->setBounds(meterArea.withTrimmedBottom(13).reduced(1, 10));
        c.fader->setBounds(faderArea.withSizeKeepingCentre(std::min(48, faderArea.getWidth()), faderArea.getHeight()));
    }

    auto centre = area.withTrimmedLeft(perSide * column).withWidth(area.getWidth() - 2 * perSide * column);
    centre.removeFromTop(14);
    const int centreKnob = std::clamp((centre.getHeight() - 80) / 3, 36, 48);
    masterLevel->setBounds(centre.removeFromTop(centreKnob).withSizeKeepingCentre(56, centreKnob));
    centre.removeFromTop(2);
    colorButton.setBounds(centre.removeFromTop(20).reduced(2, 0)); // Color FX (P3-10)
    centre.removeFromTop(2);
    auto micRow = centre.removeFromTop(20).reduced(2, 0); // MIC | TALK (P7-03)
    micButton.setBounds(micRow.removeFromLeft(micRow.getWidth() / 2).reduced(1, 0));
    talkButton.setBounds(micRow.reduced(1, 0));
    auto knobsBottom = centre.removeFromBottom(2 * centreKnob + 4);
    phonesLevel->setBounds(knobsBottom.removeFromBottom(centreKnob).withSizeKeepingCentre(56, centreKnob));
    cueMix->setBounds(knobsBottom.removeFromBottom(centreKnob).withSizeKeepingCentre(56, centreKnob));
    centre.removeFromBottom(16); // room for the "phones not routed" note
    masterMeter->setBounds(centre.reduced(0, 6).withSizeKeepingCentre(18, centre.getHeight() - 12));
}

void MixerView::paint(juce::Graphics& g)
{
    DEVILDJ_PAINT_TIMER("MixerView"); // P8-03
    g.setColour(kBackground);
    g.fillRoundedRectangle(getLocalBounds().toFloat(), 8.0f);
    const auto& s = engine.readState();
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    for (const int ch : columnOrder())
    {
        const bool iso = s.channels[static_cast<std::size_t>(ch)].eqMode == 1;
        g.setColour(kText);
        g.drawText(juce::String("CH ") + engine::deckLetter(static_cast<engine::DeckId>(ch)) + (iso ? "  ISO" : "  EQ"),
                   headers[static_cast<std::size_t>(ch)], juce::Justification::centred);
    }
    g.setColour(kText.withAlpha(0.6f));
    g.setFont(juce::FontOptions(10.0f));
    const auto xf = xfader->getBounds();
    g.drawText("A", xf.withWidth(14).translated(-16, 0), juce::Justification::centred);
    g.drawText("B", xf.withX(xf.getRight() + 2).withWidth(14), juce::Justification::centred);
    if (!s.cueRouted)
    {
        g.setColour(kCueColour.withAlpha(0.7f));
        g.drawText("phones not routed", cueMix->getBounds().translated(0, -15).withHeight(12).expanded(40, 0),
                   juce::Justification::centred);
    }
}

} // namespace devildj::ui
