// P7-02: MIDI Learn - mapping round-trip, buttons, soft takeover, learning, LED feedback, presets.

#include "ui/MidiMap.h"
#include "ui/MixerView.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <set>

using namespace devildj;
using namespace devildj::ui;
using Catch::Approx;

namespace
{
const MidiParamTarget kXfader{MidiParamTarget::Kind::Param, static_cast<int>(engine::ParamId::Crossfader)};

struct Rig
{
    std::vector<std::pair<CommandId, ActionPhase>> performed;
    std::vector<std::pair<MidiParamTarget, double>> sets;
    std::vector<juce::MidiMessage> sent;
    double screen = 0.5; // where every knob is on screen
    double clock = 0.0;
    std::map<CommandId, bool> lit;
    MidiMap map{MidiMap::Hooks{
        [this](CommandId id, ActionPhase p)
        {
            performed.push_back({id, p});
            return true;
        },
        [this](const MidiParamTarget& t, double v)
        {
            sets.push_back({t, v});
            screen = v; // the engine follows (a block later in the app)
        },
        [this](const MidiParamTarget&) -> std::optional<double> { return screen; },
        [this](CommandId id) -> std::optional<bool>
        {
            const auto it = lit.find(id);
            return it == lit.end() ? std::nullopt : std::optional<bool>{it->second};
        },
        [this](const juce::MidiMessage& m) { sent.push_back(m); }, [this] { return clock; }}};

    void cc(int ch, int n, int v) { map.handle(juce::MidiMessage::controllerEvent(ch, n, v)); }
    void noteOn(int ch, int n, int v = 100) { map.handle(juce::MidiMessage::noteOn(ch, n, static_cast<juce::uint8>(v))); }
    void noteOff(int ch, int n) { map.handle(juce::MidiMessage::noteOff(ch, n)); }
};
} // namespace

TEST_CASE("MIDI map: every target has a stable key that reads back", "[ui][midi]")
{
    std::set<std::string> keys;
    for (const auto& t : allMidiParams())
    {
        const auto key = midiParamKey(t);
        INFO(key);
        CHECK_FALSE(key.empty());
        CHECK(keys.insert(key).second);
        REQUIRE(midiParamFromKey(key).has_value());
        CHECK(*midiParamFromKey(key) == t);
        CHECK_FALSE(midiParamName(t).empty());
    }
    CHECK(keys.count("param.A.Trim") == 1);
    CHECK(keys.count("param.D.Fader") == 1);
    CHECK(keys.count("tempo.B") == 1);
    CHECK(keys.count("param.Crossfader") == 1);
    const MidiTarget play{deckCommand(1, DeckAction::Play)};
    CHECK(midiTargetFromKey(midiTargetKey(play)) == std::optional<MidiTarget>{play});
    CHECK_FALSE(midiTargetFromKey("nothing.Here").has_value());
}

TEST_CASE("MIDI map: mapping file round-trip (and unknown entries skipped)", "[ui][midi]")
{
    Rig a;
    a.map.bind({MidiControl::Kind::Note, 1, 36}, deckCommand(0, DeckAction::Play));
    a.map.bind({MidiControl::Kind::Cc, 2, 7}, MidiParamTarget{MidiParamTarget::Kind::DeckTempo, 1});
    a.map.bind({MidiControl::Kind::Cc, 16, 127}, kXfader);
    a.map.setSoftTakeover(false);
    const auto json = a.map.toJson("My mapping");

    Rig b;
    std::string name;
    REQUIRE(b.map.fromJson(json, &name));
    CHECK(name == "My mapping");
    CHECK_FALSE(b.map.softTakeoverOn());
    REQUIRE(b.map.bindings().size() == 3);
    for (const auto& binding : a.map.bindings())
        CHECK(b.map.controlFor(binding.target) == std::optional<MidiControl>{binding.control});

    // A file from a newer version: an unknown target and a bad channel are skipped, the rest loads.
    Rig c;
    REQUIRE(c.map.fromJson(R"({"bindings":[{"control":"cc","channel":1,"number":1,"target":"deckA.FutureThing"},
        {"control":"cc","channel":17,"number":1,"target":"param.Crossfader"},
        {"control":"note","channel":3,"number":60,"target":"deckB.Cue"}]})"));
    REQUIRE(c.map.bindings().size() == 1);
    CHECK(c.map.bindings()[0].control == MidiControl{MidiControl::Kind::Note, 3, 60});
    CHECK_FALSE(c.map.fromJson("not json"));
}

TEST_CASE("MIDI map: notes and CC buttons press and release their command once", "[ui][midi]")
{
    Rig r;
    const auto play = deckCommand(0, DeckAction::Play);
    const auto cue = deckCommand(1, DeckAction::Cue);
    r.map.bind({MidiControl::Kind::Note, 1, 36}, play);
    r.map.bind({MidiControl::Kind::Cc, 1, 64}, cue);
    r.noteOn(1, 36);
    r.noteOff(1, 36);
    r.noteOn(1, 36, 0); // note on with velocity 0 = off: nothing more
    r.cc(1, 64, 127);
    r.cc(1, 64, 127); // sent again: still one press
    r.cc(1, 64, 0);
    r.noteOn(2, 36); // other channel: not bound
    REQUIRE(r.performed.size() == 4);
    CHECK(r.performed[0] == std::pair{play, ActionPhase::Press});
    CHECK(r.performed[1] == std::pair{play, ActionPhase::Release});
    CHECK(r.performed[2] == std::pair{cue, ActionPhase::Press});
    CHECK(r.performed[3] == std::pair{cue, ActionPhase::Release});

    r.noteOn(1, 36); // held when the device goes away: let go
    r.map.releaseAll();
    CHECK(r.performed.back() == std::pair{play, ActionPhase::Release});
}

TEST_CASE("MIDI map: soft takeover - a knob takes over only once it reaches the screen's value", "[ui][midi]")
{
    Rig r;
    const MidiControl knob{MidiControl::Kind::Cc, 1, 8};
    r.map.bind(knob, kXfader);
    r.screen = 0.8; // moved with the mouse; the hardware knob is at the left

    r.cc(1, 8, 0);
    r.cc(1, 8, 40);
    r.cc(1, 8, 70);
    CHECK(r.sets.empty()); // no jump
    CHECK_FALSE(r.map.engaged(knob));
    r.cc(1, 8, 110); // 0.866: passed 0.8 -> takes over
    REQUIRE(r.sets.size() == 1);
    CHECK(r.sets[0].second == Approx(110.0 / 127.0));
    CHECK(r.map.engaged(knob));
    r.clock += 0.01;
    r.cc(1, 8, 90); // keeps following, even with the engine a block behind
    CHECK(r.sets.size() == 2);

    // The mouse moves it away while the knob rests: it has to be reached again.
    r.clock += 1.0;
    r.screen = 0.2;
    r.cc(1, 8, 91);
    CHECK(r.sets.size() == 2);
    CHECK_FALSE(r.map.engaged(knob));
    r.cc(1, 8, 27); // 0.213: within the pickup window
    CHECK(r.sets.size() == 3);

    // Reached exactly (no crossing) also takes over.
    Rig e;
    e.map.bind(knob, kXfader);
    e.screen = 0.5;
    e.cc(1, 8, 64);
    CHECK(e.sets.size() == 1);

    // Soft takeover off: the knob jumps straight away.
    Rig f;
    f.map.bind(knob, kXfader);
    f.map.setSoftTakeover(false);
    f.screen = 0.9;
    f.cc(1, 8, 0);
    REQUIRE(f.sets.size() == 1);
    CHECK(f.sets[0].second == 0.0);
}

TEST_CASE("MIDI map: learn binds the next control, replacing old bindings of both", "[ui][midi]")
{
    Rig r;
    const auto play = deckCommand(0, DeckAction::Play);
    const auto sync = deckCommand(0, DeckAction::Sync);
    r.map.bind({MidiControl::Kind::Note, 1, 40}, sync);
    r.map.bind({MidiControl::Kind::Note, 1, 36}, play);
    std::optional<MidiBinding> learnt;
    r.map.onLearned = [&](const MidiBinding& b) { learnt = b; };

    r.map.learn(play);
    r.noteOn(1, 40); // the pad that had Sync
    r.noteOff(1, 40);
    REQUIRE(learnt.has_value());
    CHECK(learnt->control == MidiControl{MidiControl::Kind::Note, 1, 40});
    CHECK(r.performed.empty()); // learning doesn't also play
    CHECK(r.map.controlFor(play) == std::optional<MidiControl>{MidiControl{MidiControl::Kind::Note, 1, 40}});
    CHECK_FALSE(r.map.controlFor(sync).has_value()); // that pad is Play's now
    CHECK(r.map.bindings().size() == 1);             // and note 36 lost Play

    r.map.learn(MidiTarget{kXfader});
    r.cc(3, 21, 99);
    CHECK(r.map.controlFor(MidiTarget{kXfader}) == std::optional<MidiControl>{MidiControl{MidiControl::Kind::Cc, 3, 21}});
    r.map.clear(MidiTarget{kXfader});
    CHECK_FALSE(r.map.controlFor(MidiTarget{kXfader}).has_value());
}

TEST_CASE("MIDI map: LED feedback sends only changes (everything again after a reconnect)", "[ui][midi]")
{
    Rig r;
    const auto play = deckCommand(0, DeckAction::Play);
    const auto loadA = deckCommand(0, DeckAction::Load);
    r.map.bind({MidiControl::Kind::Note, 1, 36}, play);
    r.map.bind({MidiControl::Kind::Cc, 1, 50}, deckCommand(0, DeckAction::Sync));
    r.map.bind({MidiControl::Kind::Note, 1, 37}, loadA); // no state: no LED
    r.lit[play] = false;
    r.lit[deckCommand(0, DeckAction::Sync)] = true;
    r.map.refreshLeds();
    REQUIRE(r.sent.size() == 2);
    r.map.refreshLeds();
    CHECK(r.sent.size() == 2); // nothing changed
    r.lit[play] = true;
    r.map.refreshLeds();
    REQUIRE(r.sent.size() == 3);
    CHECK(r.sent[2].isNoteOn());
    CHECK(r.sent[2].getNoteNumber() == 36);
    CHECK(r.sent[2].getVelocity() == 127);
    r.map.refreshLeds(true);
    CHECK(r.sent.size() == 5);
}

TEST_CASE("MIDI map: the generic presets load and every binding is valid", "[ui][midi]")
{
    for (const auto& name : MidiMap::presetNames())
    {
        Rig r;
        const auto json = MidiMap::presetJson(name);
        INFO(name);
        REQUIRE_FALSE(json.empty());
        std::string read;
        REQUIRE(r.map.fromJson(json, &read));
        CHECK(read == name);
        CHECK(r.map.bindings().size() >= 16);
        std::set<MidiControl> controls;
        for (const auto& b : r.map.bindings())
            CHECK(controls.insert(b.control).second); // no control used twice
    }
    Rig r;
    REQUIRE(r.map.fromJson(MidiMap::presetJson(MidiMap::presetNames()[0])));
    CHECK(r.map.controlFor(deckCommand(1, DeckAction::Play)) ==
          std::optional<MidiControl>{MidiControl{MidiControl::Kind::Note, 2, 36}});
    CHECK(MidiMap::presetJson("No such preset").empty());
}

TEST_CASE("MIDI map: parameters move the way their knobs on screen do", "[ui][midi]")
{
    engine::EngineState s;
    const auto trimA = MidiParamTarget{MidiParamTarget::Kind::Param,
                                       static_cast<int>(engine::channelParam(0, engine::ChannelParam::Trim))};
    const auto eqLowB = MidiParamTarget{MidiParamTarget::Kind::Param,
                                        static_cast<int>(engine::channelParam(1, engine::ChannelParam::EqLow))};
    const auto master = MidiParamTarget{MidiParamTarget::Kind::Param, static_cast<int>(engine::ParamId::MasterGain)};
    const auto tempoC = MidiParamTarget{MidiParamTarget::Kind::DeckTempo, 2};

    const auto value = [&](const MidiParamTarget& t, double knob)
    {
        const auto c = midiParamCommand(t, knob, s);
        if (const auto* p = std::get_if<engine::SetParam>(&c))
            return static_cast<double>(p->value);
        return std::get<engine::SetTempo>(c).percent;
    };
    CHECK(value(trimA, 0.0) == Approx(-12.0));
    CHECK(value(trimA, 1.0) == Approx(12.0));
    CHECK(value(eqLowB, 0.75) == Approx(MixerView::eqDb(0.75, false)));
    CHECK(value(master, 0.5) == Approx(0.0).margin(1e-6));
    s.decks[2].tempoRangePercent = 16.0;
    CHECK(value(tempoC, 1.0) == Approx(16.0));
    CHECK(value(tempoC, 0.25) == Approx(-8.0));
    CHECK(std::isfinite(value(trimA, std::nan(""))));

    // And back: the position of the screen's knob.
    s.channels[0].trimDb = 6.0f;
    CHECK(midiParamKnob(trimA, s) == Approx(0.75));
    s.decks[2].tempoPercent = -8.0;
    CHECK(midiParamKnob(tempoC, s) == Approx(0.25));
    s.masterGainDb = 0.0f;
    CHECK(midiParamKnob(master, s) == Approx(0.5));
}

#include "ui/MidiLearnEditor.h"

TEST_CASE("MIDI Learn window: pick a row, LEARN, move a control - bound", "[ui][midi]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    Rig r;
    MidiLearnEditor editor(r.map);
    editor.setFilter("deck b: play");
    REQUIRE(editor.visibleRows() >= 1);
    editor.selectTarget(deckCommand(1, DeckAction::Play));
    REQUIRE(editor.selected() == std::optional<MidiTarget>{deckCommand(1, DeckAction::Play)});
    editor.beginLearn(); // what LEARN does
    CHECK(r.map.learningTarget().has_value());
    r.noteOn(2, 36);
    CHECK(r.map.controlFor(deckCommand(1, DeckAction::Play)) ==
          std::optional<MidiControl>{MidiControl{MidiControl::Kind::Note, 2, 36}});
    editor.setFilter("crossfader");
    CHECK(editor.visibleRows() >= 1);
    editor.selectTarget(MidiTarget{kXfader});
    editor.beginLearn();
    r.cc(1, 8, 10);
    CHECK(r.map.controlFor(MidiTarget{kXfader}).has_value());
    editor.softTakeoverButton().setToggleState(false, juce::sendNotificationSync);
    CHECK_FALSE(r.map.softTakeoverOn());
}

#include "MidiService.h"

TEST_CASE("MIDI service: LED feedback never goes to a software synth", "[app][midi]")
{
    CHECK(app::MidiService::isSoftwareSynth("Microsoft GS Wavetable Synth"));
    CHECK(app::MidiService::isSoftwareSynth("VirtualMIDISynth #1"));
    CHECK_FALSE(app::MidiService::isSoftwareSynth("DJ Controller MIDI 1"));
    CHECK_FALSE(app::MidiService::isSoftwareSynth("Pad Controller"));
}
