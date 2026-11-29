#pragma once

#include "engine/EngineCommand.h"
#include "engine/EngineState.h"
#include "ui/Actions.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace devildj::ui
{

// MIDI Learn (P7-02): any CommandId or continuous parameter mapped to a MIDI note or CC; soft takeover for knobs and
// faders; LED feedback for buttons that have a state; mapping files (JSON) and a couple of generic presets. Pure
// logic, message thread only (MidiService hands it the messages); nothing here touches the audio thread.

// A control on a MIDI device: a note (pads, buttons) or a CC (knobs, faders, some buttons) on channel 1-16.
struct MidiControl
{
    enum class Kind : std::uint8_t
    {
        Note,
        Cc,
    };
    Kind kind = Kind::Cc;
    int channel = 1; // 1..16
    int number = 0;  // 0..127
    auto operator<=>(const MidiControl&) const = default;
};
std::string midiControlText(const MidiControl& c); // "CC 7 ch 1", "Note 36 ch 10"

// A continuous target: a mixer parameter (ParamId) or a deck's tempo fader.
struct MidiParamTarget
{
    enum class Kind : std::uint8_t
    {
        Param,
        DeckTempo,
    };
    Kind kind = Kind::Param;
    int id = 0; // the ParamId value, or the deck
    auto operator<=>(const MidiParamTarget&) const = default;
};
using MidiTarget = std::variant<CommandId, MidiParamTarget>;

// Every parameter MIDI Learn offers (the knobs and faders on screen): per deck channel trim, EQ x3, filter, fader,
// tempo; the sampler / Beat Maker / code deck channel faders; crossfader, master, headphone mix and level.
std::vector<MidiParamTarget> allMidiParams();
std::string midiParamKey(const MidiParamTarget& t);  // stable id for files: "param.A.Trim", "param.Crossfader", "tempo.B"
std::string midiParamName(const MidiParamTarget& t); // "Deck A: Trim", "Crossfader", "Deck B: Tempo"
std::optional<MidiParamTarget> midiParamFromKey(const std::string& key);
std::string midiTargetKey(const MidiTarget& t);
std::string midiTargetName(const MidiTarget& t);
std::optional<MidiTarget> midiTargetFromKey(const std::string& key);

// A parameter as a 0..1 position (the way its knob or fader on screen shows it), and the command that sets it.
double midiParamKnob(const MidiParamTarget& t, const engine::EngineState& s);
engine::EngineCommand midiParamCommand(const MidiParamTarget& t, double knob, const engine::EngineState& s);

struct MidiBinding
{
    MidiControl control;
    MidiTarget target;
};

class MidiMap
{
public:
    struct Hooks
    {
        std::function<bool(CommandId, ActionPhase)> perform;          // a button / pad
        std::function<void(const MidiParamTarget&, double knob)> set; // a knob / fader, 0..1
        std::function<std::optional<double>(const MidiParamTarget&)> knob; // where it is now (soft takeover)
        std::function<std::optional<bool>(CommandId)> led;                 // a lit state, or none
        std::function<void(const juce::MidiMessage&)> send;                // LED feedback out
        std::function<double()> now; // seconds; default the system clock (tests drive their own)
    };

    explicit MidiMap(Hooks hooks);

    // One incoming message. Returns true if it was used (bound, or learnt).
    bool handle(const juce::MidiMessage& m);

    // Learn: the next note or CC (a CC also on a button) is bound to `target`, replacing any binding of that control
    // and any other control on that target. Then onLearned.
    void learn(MidiTarget target);
    void cancelLearn() noexcept { learning.reset(); }
    std::optional<MidiTarget> learningTarget() const { return learning; }
    std::function<void(const MidiBinding&)> onLearned;
    std::function<void()> onChanged; // the bindings changed (learnt, cleared, loaded)

    const std::vector<MidiBinding>& bindings() const noexcept { return list; }
    void setBindings(std::vector<MidiBinding> b);
    void bind(const MidiControl& control, MidiTarget target);
    void clear(const MidiTarget& target);
    std::optional<MidiControl> controlFor(const MidiTarget& target) const;

    // Soft takeover (on by default): a knob only takes over when it reaches (or passes) the value on screen, so
    // moving it after a change from the keyboard or mouse doesn't make the sound jump.
    void setSoftTakeover(bool on) noexcept { softTakeover = on; }
    bool softTakeoverOn() const noexcept { return softTakeover; }
    bool engaged(const MidiControl& c) const;
    static constexpr double kPickup = 3.0 / 127.0; // within 3 steps counts as reached
    static constexpr double kSettleSeconds = 0.3;   // a knob left alone this long can be overtaken by the screen

    // LED feedback: sends a note / CC (127 lit, 0 dark) for every bound button whose state changed since the last
    // call (all of them after `force` - a device was just connected). Call at ~15 Hz.
    void refreshLeds(bool force = false);

    void releaseAll(); // a device went away: let go of every held button

    // Mapping files: {"name": ..., "softTakeover": ..., "bindings": [{"control": "cc"/"note", "channel", "number",
    // "target": "deckA.Play" / "param.A.Trim"}]}. fromJson skips bindings it doesn't know (an older or newer file).
    std::string toJson(const std::string& name) const;
    bool fromJson(const std::string& json, std::string* nameOut = nullptr);

    // Generic presets (no device brand): see MidiMap.cpp.
    static std::vector<std::string> presetNames();
    static std::string presetJson(const std::string& name);

private:
    struct KnobState
    {
        bool engaged = false;
        std::optional<double> lastHardware; // the device's last value (to see it pass the screen's)
        std::optional<double> lastSent;     // what we set (to see the screen move it away)
        double lastTime = -1.0e9;           // when the device last moved it
    };
    void handleButton(const MidiControl& c, const CommandId& id, bool down);
    void handleKnob(const MidiControl& c, const MidiParamTarget& t, double value);
    static juce::MidiMessage ledMessage(const MidiControl& c, bool lit);

    Hooks hooks;
    std::vector<MidiBinding> list;
    std::optional<MidiTarget> learning;
    bool softTakeover = true;
    std::map<MidiControl, KnobState> knobs;
    std::map<MidiControl, bool> held;     // buttons down (CC buttons: above 63)
    std::map<MidiControl, bool> ledsSent; // the last LED state sent per control
};

} // namespace devildj::ui
