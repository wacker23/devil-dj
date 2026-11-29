#include "MidiMap.h"

#include "MixerView.h"

#include <algorithm>
#include <cmath>

namespace devildj::ui
{
namespace
{
using engine::ChannelParam;
using engine::ParamId;

constexpr ChannelParam kDeckParams[] = {ChannelParam::Trim,   ChannelParam::EqHigh, ChannelParam::EqMid,
                                        ChannelParam::EqLow,  ChannelParam::Filter, ChannelParam::Fader};
constexpr ParamId kGlobalParams[] = {ParamId::Crossfader, ParamId::MasterGain, ParamId::CueMix,
                                     ParamId::HeadphoneLevel};

const char* channelParamKey(ChannelParam p)
{
    switch (p)
    {
        case ChannelParam::Trim: return "Trim";
        case ChannelParam::EqHigh: return "EqHigh";
        case ChannelParam::EqMid: return "EqMid";
        case ChannelParam::EqLow: return "EqLow";
        case ChannelParam::Filter: return "Filter";
        case ChannelParam::Fader: return "Fader";
        default: return nullptr;
    }
}

const char* channelParamText(ChannelParam p)
{
    switch (p)
    {
        case ChannelParam::Trim: return "Trim";
        case ChannelParam::EqHigh: return "EQ high";
        case ChannelParam::EqMid: return "EQ mid";
        case ChannelParam::EqLow: return "EQ low";
        case ChannelParam::Filter: return "Filter";
        case ChannelParam::Fader: return "Channel fader";
        default: return "?";
    }
}

const char* globalKey(ParamId p)
{
    switch (p)
    {
        case ParamId::Crossfader: return "Crossfader";
        case ParamId::MasterGain: return "Master";
        case ParamId::CueMix: return "HeadphoneMix";
        case ParamId::HeadphoneLevel: return "HeadphoneLevel";
        default: return nullptr;
    }
}

const char* globalText(ParamId p)
{
    switch (p)
    {
        case ParamId::Crossfader: return "Crossfader";
        case ParamId::MasterGain: return "Master level";
        case ParamId::CueMix: return "Headphone mix";
        case ParamId::HeadphoneLevel: return "Headphone level";
        default: return "?";
    }
}

// Channel names in keys and labels: decks A-D, then the other channels.
std::string channelKey(int ch)
{
    if (ch < engine::kMaxDecks)
        return std::string(1, static_cast<char>('A' + ch));
    return ch == engine::kSamplerChannel    ? "Sampler"
           : ch == engine::kBeatMakerChannel ? "Beats"
           : ch == engine::kCodeDeckChannel  ? "Code"
                                             : "Mic";
}

std::string channelText(int ch)
{
    if (ch < engine::kMaxDecks)
        return std::string("Deck ") + static_cast<char>('A' + ch);
    return ch == engine::kSamplerChannel    ? "Sampler"
           : ch == engine::kBeatMakerChannel ? "Beat Maker"
           : ch == engine::kCodeDeckChannel  ? "Code deck"
                                             : "Microphone";
}

double clamp01(double v)
{
    return std::clamp(std::isfinite(v) ? v : 0.5, 0.0, 1.0);
}
} // namespace

std::string midiControlText(const MidiControl& c)
{
    return std::string(c.kind == MidiControl::Kind::Note ? "Note " : "CC ") + std::to_string(c.number) + " ch " +
           std::to_string(c.channel);
}

std::vector<MidiParamTarget> allMidiParams()
{
    std::vector<MidiParamTarget> out;
    for (int d = 0; d < engine::kMaxDecks; ++d)
    {
        for (const auto p : kDeckParams)
            out.push_back({MidiParamTarget::Kind::Param, static_cast<int>(engine::channelParam(d, p))});
        out.push_back({MidiParamTarget::Kind::DeckTempo, d});
    }
    for (const int ch : {engine::kSamplerChannel, engine::kBeatMakerChannel, engine::kCodeDeckChannel,
                         engine::kMicChannel})
        out.push_back({MidiParamTarget::Kind::Param, static_cast<int>(engine::channelParam(ch, ChannelParam::Fader))});
    out.push_back({MidiParamTarget::Kind::Param, static_cast<int>(engine::channelParam(engine::kMicChannel,
                                                                                       ChannelParam::Trim))});
    for (const auto p : kGlobalParams)
        out.push_back({MidiParamTarget::Kind::Param, static_cast<int>(p)});
    return out;
}

std::string midiParamKey(const MidiParamTarget& t)
{
    if (t.kind == MidiParamTarget::Kind::DeckTempo)
        return "tempo." + channelKey(t.id);
    const auto id = static_cast<ParamId>(t.id);
    if (engine::isChannelParam(id))
    {
        const auto* name = channelParamKey(static_cast<ChannelParam>(t.id % engine::kChannelParamCount));
        return name != nullptr ? "param." + channelKey(t.id / engine::kChannelParamCount) + "." + name : "";
    }
    const auto* name = globalKey(id);
    return name != nullptr ? std::string("param.") + name : "";
}

std::string midiParamName(const MidiParamTarget& t)
{
    if (t.kind == MidiParamTarget::Kind::DeckTempo)
        return channelText(t.id) + ": Tempo";
    const auto id = static_cast<ParamId>(t.id);
    if (engine::isChannelParam(id))
        return channelText(t.id / engine::kChannelParamCount) + ": " +
               channelParamText(static_cast<ChannelParam>(t.id % engine::kChannelParamCount));
    return globalText(id);
}

std::optional<MidiParamTarget> midiParamFromKey(const std::string& key)
{
    for (const auto& t : allMidiParams())
        if (midiParamKey(t) == key)
            return t;
    return std::nullopt;
}

std::string midiTargetKey(const MidiTarget& t)
{
    if (const auto* c = std::get_if<CommandId>(&t))
        return commandKey(*c);
    return midiParamKey(std::get<MidiParamTarget>(t));
}

std::string midiTargetName(const MidiTarget& t)
{
    if (const auto* c = std::get_if<CommandId>(&t))
        return commandName(*c);
    return midiParamName(std::get<MidiParamTarget>(t));
}

std::optional<MidiTarget> midiTargetFromKey(const std::string& key)
{
    if (const auto p = midiParamFromKey(key))
        return MidiTarget{*p};
    if (const auto c = commandFromKey(key))
        return MidiTarget{*c};
    return std::nullopt;
}

double midiParamKnob(const MidiParamTarget& t, const engine::EngineState& s)
{
    if (t.kind == MidiParamTarget::Kind::DeckTempo)
    {
        const auto& d = s.decks[static_cast<std::size_t>(std::clamp(t.id, 0, engine::kMaxDecks - 1))];
        const double range = d.tempoRangePercent > 0.0 ? d.tempoRangePercent : 10.0;
        return clamp01(0.5 + 0.5 * d.tempoPercent / range);
    }
    const auto id = static_cast<ParamId>(t.id);
    if (engine::isChannelParam(id))
    {
        const auto& c = s.channels[static_cast<std::size_t>(t.id / engine::kChannelParamCount)];
        switch (static_cast<ChannelParam>(t.id % engine::kChannelParamCount))
        {
            case ChannelParam::Trim: return clamp01(MixerView::trimKnob(c.trimDb));
            case ChannelParam::EqLow: return clamp01(MixerView::eqKnob(c.eqDb[0], c.eqMode == 1));
            case ChannelParam::EqMid: return clamp01(MixerView::eqKnob(c.eqDb[1], c.eqMode == 1));
            case ChannelParam::EqHigh: return clamp01(MixerView::eqKnob(c.eqDb[2], c.eqMode == 1));
            case ChannelParam::Filter: return clamp01(c.filter);
            case ChannelParam::Fader: return clamp01(c.fader);
            default: return 0.5;
        }
    }
    switch (id)
    {
        case ParamId::Crossfader: return clamp01(s.crossfader);
        case ParamId::MasterGain: return clamp01(MixerView::levelKnob(s.masterGainDb));
        case ParamId::CueMix: return clamp01(s.cueMix);
        case ParamId::HeadphoneLevel: return clamp01(MixerView::levelKnob(s.headphoneLevelDb));
        default: return 0.5;
    }
}

engine::EngineCommand midiParamCommand(const MidiParamTarget& t, double knob, const engine::EngineState& s)
{
    knob = clamp01(knob);
    if (t.kind == MidiParamTarget::Kind::DeckTempo)
    {
        const auto deck = static_cast<engine::DeckId>(std::clamp(t.id, 0, engine::kMaxDecks - 1));
        const double range = s.decks[deck].tempoRangePercent > 0.0 ? s.decks[deck].tempoRangePercent : 10.0;
        return engine::SetTempo{deck, (2.0 * knob - 1.0) * range};
    }
    const auto id = static_cast<ParamId>(t.id);
    double value = knob;
    if (engine::isChannelParam(id))
    {
        const auto& c = s.channels[static_cast<std::size_t>(t.id / engine::kChannelParamCount)];
        switch (static_cast<ChannelParam>(t.id % engine::kChannelParamCount))
        {
            case ChannelParam::Trim: value = MixerView::trimDb(knob); break;
            case ChannelParam::EqLow:
            case ChannelParam::EqMid:
            case ChannelParam::EqHigh: value = MixerView::eqDb(knob, c.eqMode == 1); break;
            default: break;
        }
    }
    else if (id == ParamId::MasterGain || id == ParamId::HeadphoneLevel)
        value = MixerView::levelDb(knob);
    return engine::SetParam{id, static_cast<float>(value)};
}

MidiMap::MidiMap(Hooks h)
    : hooks(std::move(h))
{
    if (!hooks.now)
        hooks.now = [] { return juce::Time::getMillisecondCounterHiRes() / 1000.0; };
}

bool MidiMap::handle(const juce::MidiMessage& m)
{
    std::optional<MidiControl> control;
    int value = 0;
    if (m.isNoteOn() || m.isNoteOff(true))
    {
        control = MidiControl{MidiControl::Kind::Note, m.getChannel(), m.getNoteNumber()};
        value = m.isNoteOn() ? m.getVelocity() : 0;
    }
    else if (m.isController())
    {
        control = MidiControl{MidiControl::Kind::Cc, m.getChannel(), m.getControllerNumber()};
        value = m.getControllerValue();
    }
    if (!control)
        return false;

    if (learning)
    {
        if (control->kind == MidiControl::Kind::Note && value == 0)
            return true; // the release of the pad that taught the last one
        const auto target = *learning;
        learning.reset();
        bind(*control, target);
        if (onLearned)
            onLearned({*control, target});
        return true;
    }

    const auto it = std::find_if(list.begin(), list.end(), [&](const MidiBinding& b) { return b.control == *control; });
    if (it == list.end())
        return false;
    if (const auto* id = std::get_if<CommandId>(&it->target))
        handleButton(*control, *id, control->kind == MidiControl::Kind::Note ? value > 0 : value >= 64);
    else if (control->kind == MidiControl::Kind::Cc)
        handleKnob(*control, std::get<MidiParamTarget>(it->target), value / 127.0);
    return true;
}

void MidiMap::handleButton(const MidiControl& c, const CommandId& id, bool down)
{
    auto& isDown = held[c];
    if (down == isDown)
        return; // a CC button sending its value again
    isDown = down;
    if (hooks.perform)
        hooks.perform(id, down ? ActionPhase::Press : ActionPhase::Release);
}

void MidiMap::handleKnob(const MidiControl& c, const MidiParamTarget& t, double v)
{
    auto& k = knobs[c];
    const double now = hooks.now();
    const auto screen = softTakeover && hooks.knob ? hooks.knob(t) : std::nullopt;
    if (!screen)
        k.engaged = true;
    else
    {
        // Someone else moved it (mouse, keys, Automix) while this knob rested: it has to reach it again. The engine
        // state lags our own sets by a block or two, so only a knob left alone for a moment can be overtaken.
        if (k.engaged && k.lastSent && now - k.lastTime > kSettleSeconds && std::abs(*screen - *k.lastSent) > kPickup)
            k.engaged = false;
        if (!k.engaged)
        {
            const bool reached = std::abs(v - *screen) <= kPickup;
            const bool crossed = k.lastHardware && (*k.lastHardware - *screen) * (v - *screen) < 0.0;
            k.engaged = reached || crossed;
        }
    }
    k.lastHardware = v;
    k.lastTime = now;
    if (k.engaged)
    {
        k.lastSent = v;
        if (hooks.set)
            hooks.set(t, v);
    }
}

bool MidiMap::engaged(const MidiControl& c) const
{
    const auto it = knobs.find(c);
    return it != knobs.end() && it->second.engaged;
}

void MidiMap::learn(MidiTarget target)
{
    learning = std::move(target);
}

void MidiMap::setBindings(std::vector<MidiBinding> b)
{
    releaseAll();
    list = std::move(b);
    knobs.clear();
    ledsSent.clear();
    if (onChanged)
        onChanged();
}

void MidiMap::bind(const MidiControl& control, MidiTarget target)
{
    std::erase_if(list, [&](const MidiBinding& b) { return b.control == control || b.target == target; });
    list.push_back({control, std::move(target)});
    knobs.erase(control);
    ledsSent.erase(control);
    if (onChanged)
        onChanged();
}

void MidiMap::clear(const MidiTarget& target)
{
    const auto n = std::erase_if(list, [&](const MidiBinding& b) { return b.target == target; });
    if (n > 0 && onChanged)
        onChanged();
}

std::optional<MidiControl> MidiMap::controlFor(const MidiTarget& target) const
{
    for (const auto& b : list)
        if (b.target == target)
            return b.control;
    return std::nullopt;
}

juce::MidiMessage MidiMap::ledMessage(const MidiControl& c, bool lit)
{
    const auto v = static_cast<juce::uint8>(lit ? 127 : 0);
    return c.kind == MidiControl::Kind::Note ? juce::MidiMessage::noteOn(c.channel, c.number, v)
                                             : juce::MidiMessage::controllerEvent(c.channel, c.number, v);
}

void MidiMap::refreshLeds(bool force)
{
    if (!hooks.led || !hooks.send)
        return;
    if (force)
        ledsSent.clear();
    for (const auto& b : list)
    {
        const auto* id = std::get_if<CommandId>(&b.target);
        if (id == nullptr)
            continue;
        const auto lit = hooks.led(*id);
        if (!lit)
            continue;
        const auto it = ledsSent.find(b.control);
        if (it != ledsSent.end() && it->second == *lit)
            continue;
        ledsSent[b.control] = *lit;
        hooks.send(ledMessage(b.control, *lit));
    }
}

void MidiMap::releaseAll()
{
    for (auto& [control, down] : held)
        if (down)
        {
            down = false;
            const auto it =
                std::find_if(list.begin(), list.end(), [&](const MidiBinding& b) { return b.control == control; });
            if (it != list.end() && hooks.perform)
                if (const auto* id = std::get_if<CommandId>(&it->target))
                    hooks.perform(*id, ActionPhase::Release);
        }
    held.clear();
}

std::string MidiMap::toJson(const std::string& name) const
{
    auto root = std::make_unique<juce::DynamicObject>();
    root->setProperty("format", "devil-dj midi mapping");
    root->setProperty("version", 1);
    root->setProperty("name", juce::String(name));
    root->setProperty("softTakeover", softTakeover);
    juce::Array<juce::var> items;
    for (const auto& b : list)
    {
        auto o = std::make_unique<juce::DynamicObject>();
        o->setProperty("control", b.control.kind == MidiControl::Kind::Note ? "note" : "cc");
        o->setProperty("channel", b.control.channel);
        o->setProperty("number", b.control.number);
        o->setProperty("target", juce::String(midiTargetKey(b.target)));
        items.add(juce::var(o.release()));
    }
    root->setProperty("bindings", items);
    return juce::JSON::toString(juce::var(root.release())).toStdString();
}

bool MidiMap::fromJson(const std::string& json, std::string* nameOut)
{
    const auto root = juce::JSON::parse(juce::String(json));
    const auto* items = root["bindings"].getArray();
    if (!root.isObject() || items == nullptr)
        return false;
    std::vector<MidiBinding> out;
    for (const auto& item : *items)
    {
        const auto kind = item["control"].toString();
        if (kind != "note" && kind != "cc")
            continue;
        const int channel = static_cast<int>(item["channel"]);
        const int number = static_cast<int>(item["number"]);
        const auto target = midiTargetFromKey(item["target"].toString().toStdString());
        if (!target || channel < 1 || channel > 16 || number < 0 || number > 127)
            continue;
        const MidiControl c{kind == "note" ? MidiControl::Kind::Note : MidiControl::Kind::Cc, channel, number};
        std::erase_if(out, [&](const MidiBinding& b) { return b.control == c || b.target == *target; });
        out.push_back({c, *target});
    }
    if (root.hasProperty("softTakeover"))
        softTakeover = static_cast<bool>(root["softTakeover"]);
    if (nameOut != nullptr)
        *nameOut = root["name"].toString().toStdString();
    setBindings(std::move(out));
    return true;
}

// Two generic layouts (no brand: they match how many generic controllers are set up out of the box, and any can
// be sent to them from the device's own editor).
//   "2 decks on MIDI channels 1 / 2": per deck, notes 36 Play, 37 Cue, 38 Sync, 39 Headphone cue, 40-47 Pads 1-8,
//     48 / 49 Loop halve / double, 50 Auto loop, 51 Reloop; CC 16 Trim, 17-19 EQ high / mid / low, 20 Filter,
//     7 Channel fader, 13 Tempo. On channel 1 also CC 8 Crossfader, 9 Master, 10 / 11 Headphone mix / level.
//   "Pad controller: 8 pads + 8 knobs": notes 36-43 on channel 10 = deck A Pads 1-8; CC 70-77 on channel 1 =
//     A Trim, A EQ high / mid / low, A Filter, B Filter, Crossfader, Master.
std::vector<std::string> MidiMap::presetNames()
{
    return {"Generic: 2 decks on MIDI channels 1 / 2", "Generic: pad controller (8 pads + 8 knobs)"};
}

std::string MidiMap::presetJson(const std::string& name)
{
    MidiMap m({});
    const auto note = [](int ch, int n) { return MidiControl{MidiControl::Kind::Note, ch, n}; };
    const auto cc = [](int ch, int n) { return MidiControl{MidiControl::Kind::Cc, ch, n}; };
    const auto param = [](ParamId id) { return MidiTarget{MidiParamTarget{MidiParamTarget::Kind::Param, static_cast<int>(id)}}; };
    const auto chParam = [&](int d, ChannelParam p) { return param(engine::channelParam(d, p)); };
    using DA = DeckAction;
    const auto names = presetNames();
    if (name == names[0])
    {
        for (int d = 0; d < 2; ++d)
        {
            const int ch = d + 1;
            const auto cmd = [d](DA a) { return MidiTarget{deckCommand(d, a)}; };
            m.bind(note(ch, 36), cmd(DA::Play));
            m.bind(note(ch, 37), cmd(DA::Cue));
            m.bind(note(ch, 38), cmd(DA::Sync));
            m.bind(note(ch, 39), cmd(DA::HeadphoneCue));
            const DA pads[] = {DA::Pad1, DA::Pad2, DA::Pad3, DA::Pad4, DA::Pad5, DA::Pad6, DA::Pad7, DA::Pad8};
            for (int p = 0; p < 8; ++p)
                m.bind(note(ch, 40 + p), cmd(pads[p]));
            m.bind(note(ch, 48), cmd(DA::LoopHalve));
            m.bind(note(ch, 49), cmd(DA::LoopDouble));
            m.bind(note(ch, 50), cmd(DA::AutoLoop));
            m.bind(note(ch, 51), cmd(DA::Reloop));
            m.bind(cc(ch, 16), chParam(d, ChannelParam::Trim));
            m.bind(cc(ch, 17), chParam(d, ChannelParam::EqHigh));
            m.bind(cc(ch, 18), chParam(d, ChannelParam::EqMid));
            m.bind(cc(ch, 19), chParam(d, ChannelParam::EqLow));
            m.bind(cc(ch, 20), chParam(d, ChannelParam::Filter));
            m.bind(cc(ch, 7), chParam(d, ChannelParam::Fader));
            m.bind(cc(ch, 13), MidiTarget{MidiParamTarget{MidiParamTarget::Kind::DeckTempo, d}});
        }
        m.bind(cc(1, 8), param(ParamId::Crossfader));
        m.bind(cc(1, 9), param(ParamId::MasterGain));
        m.bind(cc(1, 10), param(ParamId::CueMix));
        m.bind(cc(1, 11), param(ParamId::HeadphoneLevel));
    }
    else if (name == names[1])
    {
        const DA pads[] = {DA::Pad1, DA::Pad2, DA::Pad3, DA::Pad4, DA::Pad5, DA::Pad6, DA::Pad7, DA::Pad8};
        for (int p = 0; p < 8; ++p)
            m.bind(note(10, 36 + p), MidiTarget{deckCommand(0, pads[p])});
        const MidiTarget knobs[] = {chParam(0, ChannelParam::Trim),   chParam(0, ChannelParam::EqHigh),
                                    chParam(0, ChannelParam::EqMid),  chParam(0, ChannelParam::EqLow),
                                    chParam(0, ChannelParam::Filter), chParam(1, ChannelParam::Filter),
                                    param(ParamId::Crossfader),       param(ParamId::MasterGain)};
        for (int k = 0; k < 8; ++k)
            m.bind(cc(1, 70 + k), knobs[k]);
    }
    else
        return {};
    return m.toJson(name);
}

} // namespace devildj::ui
