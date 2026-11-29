// P7-05: MIDI clock out (24 ticks per beat from the master clock, Start on a downbeat, the bar's phase kept through
// jumps) and in (the tempo of incoming clock).

#include "app/MidiClock.h"
#include "app/MidiClockPanel.h"

#include <juce_audio_devices/juce_audio_devices.h>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>
#include <cstdio>
#include <functional>
#include <mutex>
#include <random>

using namespace devildj::app;
using Catch::Matchers::WithinAbs;

namespace
{
struct Sent
{
    std::vector<double> clocks; // times of the ticks
    std::vector<double> starts, stops;
};

// The app's loop: every 10 ms a reading of the master clock (heard `jitter` ms off, at random) and the next 50 ms
// of messages. `beatAt(t)` is the master beat at time t (ms), `bpmAt(t)` its tempo.
void run(MidiClockOut& clock, Sent& sent, double from, double to, const std::function<double(double)>& beatAt,
         const std::function<double(double)>& bpmAt, double jitter = 2.0, unsigned seed = 1)
{
    std::mt19937 random(seed);
    std::uniform_real_distribution<double> noise(-jitter, jitter);
    for (double t = from; t < to; t += 10.0)
    {
        const double heard = t + noise(random);
        clock.observe(heard, beatAt(t), bpmAt(t));
        for (const auto& e : clock.schedule(t, 50.0))
        {
            if (e.message.isMidiClock())
                sent.clocks.push_back(e.timeMs);
            else if (e.message.isMidiStart())
                sent.starts.push_back(e.timeMs);
            else if (e.message.isMidiStop())
                sent.stops.push_back(e.timeMs);
        }
    }
}

double steady(double t)
{
    return 1.3 + t * 120.0 / 60000.0; // 120 BPM, beat 1.3 at t = 0
}
double bpm120(double)
{
    return 120.0;
}
} // namespace

TEST_CASE("MIDI clock out: 24 even ticks per beat, though the readings jitter", "[app][midiclock]")
{
    MidiClockOut clock;
    Sent sent;
    run(clock, sent, 0.0, 10000.0, steady, bpm120);
    // 10 s at 120 BPM = 20 beats = 480 ticks (and the 50 ms scheduled ahead).
    CHECK(std::abs(static_cast<int>(sent.clocks.size()) - 480) <= 3);
    double worst = 0.0;
    for (std::size_t i = 1 + 50; i < sent.clocks.size(); ++i) // after the first half second
    {
        const double interval = sent.clocks[i] - sent.clocks[i - 1];
        worst = std::max(worst, std::abs(interval - 500.0 / 24.0));
    }
    CHECK(worst < 0.5); // ±2 ms of reading jitter -> under 0.5 ms on the ticks
    // Each tick goes out when its beat is heard: tick k at beat k / 24.
    const double tickBeat = static_cast<double>(clock.ticksSent()) / 24.0;
    CHECK_THAT(sent.clocks.back(), WithinAbs((tickBeat - 1.3) * 500.0, 1.0));
    CHECK(sent.starts.empty());
}

TEST_CASE("MIDI clock out: Start goes out just before the next downbeat's tick, Stop at once", "[app][midiclock]")
{
    MidiClockOut clock;
    Sent sent;
    run(clock, sent, 0.0, 200.0, steady, bpm120);
    clock.requestStart(); // at beat ~1.7: the next downbeat is beat 4, at 1350 ms
    CHECK(clock.startPending());
    run(clock, sent, 200.0, 3000.0, steady, bpm120);
    REQUIRE(sent.starts.size() == 1);
    CHECK(clock.running());
    CHECK_THAT(sent.starts[0], WithinAbs(1350.0 - 1.0, 1.0));
    // The first tick after Start is the downbeat's.
    const auto first = std::find_if(sent.clocks.begin(), sent.clocks.end(), [&](double t) { return t >= sent.starts[0]; });
    REQUIRE(first != sent.clocks.end());
    CHECK_THAT(*first, WithinAbs(1350.0, 1.0));
    // From there, every 96th tick is a downbeat (beat 8 at 3350 ms is tick 96 after it).
    run(clock, sent, 3000.0, 3600.0, steady, bpm120);
    const auto index = static_cast<std::size_t>(first - sent.clocks.begin());
    REQUIRE(sent.clocks.size() > index + 96);
    CHECK_THAT(sent.clocks[index + 96], WithinAbs(3350.0, 1.0));

    clock.requestStop();
    run(clock, sent, 3600.0, 3700.0, steady, bpm120);
    REQUIRE(sent.stops.size() == 1);
    CHECK_THAT(sent.stops[0], WithinAbs(3600.0, 0.01));
    CHECK(!clock.running());
    clock.requestStop(); // not running: nothing
    run(clock, sent, 3700.0, 3800.0, steady, bpm120);
    CHECK(sent.stops.size() == 1);
}

TEST_CASE("MIDI clock out: a jump keeps the ticks' place in the bar", "[app][midiclock]")
{
    // The master beat jumps at 2000 ms: `by` beats.
    const auto jumped = [](double by) { return [by](double t) { return steady(t) + (t >= 2000.0 ? by : 0.0); }; };
    const auto ticksAround = [](const Sent& s, double from, double to)
    {
        return static_cast<int>(std::count_if(s.clocks.begin(), s.clocks.end(), [&](double t) { return t >= from && t < to; }));
    };
    const auto phaseMatches = [](const MidiClockOut& c, double beatNow)
    {
        // The tick count (what a DAW counted) against the master beat, within a bar.
        const auto due = static_cast<long long>(std::floor(beatNow * 24.0));
        const long long off = ((c.ticksSent() - due) % 96 + 96) % 96;
        return off <= 3 || off >= 93;
    };

    SECTION("half a beat forward: the 12 ticks it skipped go out at once")
    {
        MidiClockOut clock;
        Sent sent;
        run(clock, sent, 0.0, 4000.0, jumped(0.5), bpm120, 0.0);
        CHECK(ticksAround(sent, 2000.0, 2001.0) >= 12 - 3); // less the ~2 already queued 50 ms ahead
        CHECK(phaseMatches(clock, steady(4000.0) + 0.5));
    }
    SECTION("two bars and a quarter beat forward: only the quarter beat's 6 ticks, not 198")
    {
        MidiClockOut clock;
        Sent sent;
        run(clock, sent, 0.0, 4000.0, jumped(8.25), bpm120, 0.0);
        const int burst = ticksAround(sent, 2000.0, 2001.0);
        CHECK(burst >= 6 - 3); // less the ~2 already queued 50 ms ahead
        CHECK(burst <= 9);
        CHECK(phaseMatches(clock, steady(4000.0) + 8.25));
    }
    SECTION("a quarter beat back: the ticks wait")
    {
        MidiClockOut clock;
        Sent sent;
        run(clock, sent, 0.0, 4000.0, jumped(-0.25), bpm120, 0.0);
        CHECK(ticksAround(sent, 2000.0, 2125.0) <= 2); // ~6 ticks (125 ms) held back
        CHECK(phaseMatches(clock, steady(4000.0) - 0.25));
    }
}

TEST_CASE("MIDI clock out: a tempo change bends the ticks, without a burst", "[app][midiclock]")
{
    MidiClockOut clock;
    Sent sent;
    // 120 BPM, then 130 from 2 s on.
    const auto beat = [](double t) { return t < 2000.0 ? steady(t) : steady(2000.0) + (t - 2000.0) * 130.0 / 60000.0; };
    const auto bpm = [](double t) { return t < 2000.0 ? 120.0 : 130.0; };
    run(clock, sent, 0.0, 6000.0, beat, bpm);
    double shortest = 1e9;
    for (std::size_t i = 1; i < sent.clocks.size(); ++i)
        shortest = std::min(shortest, sent.clocks[i] - sent.clocks[i - 1]);
    CHECK(shortest > 15.0); // 130 BPM: 19.2 ms (one gap shorter: the ticks queued 50 ms ahead at 120)
    const double last = sent.clocks.back() - sent.clocks[sent.clocks.size() - 2];
    CHECK_THAT(last, WithinAbs(60000.0 / 130.0 / 24.0, 0.3));
    CHECK_THAT(clock.bpm(), WithinAbs(130.0, 1e-9));
}

TEST_CASE("MIDI clock out: after a stall, whole bars are skipped", "[app][midiclock]")
{
    MidiClockOut clock;
    Sent sent;
    run(clock, sent, 0.0, 1000.0, steady, bpm120, 0.0);
    const auto before = sent.clocks.size();
    // Nothing for 3 s (6 beats = 144 ticks), then the loop again: a bar skipped, the rest (~48) at once.
    run(clock, sent, 4000.0, 4010.0, steady, bpm120, 0.0);
    const auto burst = sent.clocks.size() - before;
    CHECK(burst < 96);
    const auto due = static_cast<long long>(std::floor(steady(4000.0) * 24.0));
    CHECK(((clock.ticksSent() - due) % 96 + 96) % 96 <= 3);
}

TEST_CASE("MIDI clock in: the tempo of incoming ticks", "[app][midiclock]")
{
    MidiClockIn in;
    std::mt19937 random(3);
    std::uniform_real_distribution<double> noise(-0.001, 0.001); // ±1 ms per tick
    const double interval = 60.0 / 125.0 / 24.0;
    CHECK(!in.bpm(0.0).has_value());
    double t = 10.0;
    for (int i = 0; i < 100; ++i, t += interval)
        in.clock(t + noise(random));
    const auto bpm = in.bpm(t);
    REQUIRE(bpm.has_value());
    CHECK_THAT(*bpm, WithinAbs(125.0, 0.3));
    CHECK(!in.bpm(t + 1.0).has_value()); // gone quiet
    in.clock(t + 2.0); // after a gap it measures again
    CHECK(!in.bpm(t + 2.0).has_value());
    in.start();
    CHECK(in.running());
    in.stop();
    CHECK(!in.running());
}

TEST_CASE("MIDI clock window: the mode and the output", "[app][midiclock]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    MidiClockPanel panel({});
    std::optional<MidiClockSettings> saved;
    panel.onChanged = [&](const MidiClockSettings& s) { saved = s; };
    panel.outputNames = [] { return juce::StringArray{"Loop port", "Controller"}; };
    panel.refreshOutputs();
    CHECK(!panel.outputBox().isEnabled());
    panel.modeBox().setSelectedId(2, juce::sendNotificationSync);
    REQUIRE(saved.has_value());
    CHECK(saved->mode == MidiClockSettings::Mode::Send);
    CHECK(panel.outputBox().isEnabled());
    panel.outputBox().setSelectedId(1, juce::sendNotificationSync);
    CHECK(saved->output == "Loop port");
    panel.offsetSlider().setValue(-20.0, juce::sendNotificationSync);
    CHECK(saved->offsetMs == -20.0);
}

// Hidden (run by name): through a real MIDI loopback port (DEVILDJ_MIDI_LOOP_OUT / _IN: device names, e.g. Windows
// MIDI Services' loopback A and B, or loopMIDI's port): 4 s of 126 BPM clock from MidiClockOut through JUCE's
// sender thread, measured by MidiClockIn on the other side. Lists the devices when the names aren't set.
TEST_CASE("MIDI clock: through a loopback port", "[.][midiloop]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto outName = juce::SystemStats::getEnvironmentVariable("DEVILDJ_MIDI_LOOP_OUT", "");
    const auto inName = juce::SystemStats::getEnvironmentVariable("DEVILDJ_MIDI_LOOP_IN", "");
    if (outName.isEmpty() || inName.isEmpty())
    {
        for (const auto& d : juce::MidiOutput::getAvailableDevices())
            std::printf("out: %s\n", d.name.toRawUTF8());
        for (const auto& d : juce::MidiInput::getAvailableDevices())
            std::printf("in: %s\n", d.name.toRawUTF8());
        return;
    }
    const auto find = [](const juce::Array<juce::MidiDeviceInfo>& list, const juce::String& name)
    {
        for (const auto& d : list)
            if (d.name == name)
                return d.identifier;
        return juce::String();
    };
    struct Receiver final : juce::MidiInputCallback
    {
        std::mutex lock;
        MidiClockIn in;
        int starts = 0;
        void handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& m) override
        {
            const std::scoped_lock guard(lock);
            if (m.isMidiClock())
                in.clock(juce::Time::getMillisecondCounterHiRes() * 0.001);
            else if (m.isMidiStart())
                ++starts;
        }
    } receiver;
    auto out = juce::MidiOutput::openDevice(find(juce::MidiOutput::getAvailableDevices(), outName));
    auto input = juce::MidiInput::openDevice(find(juce::MidiInput::getAvailableDevices(), inName), &receiver);
    REQUIRE(out != nullptr);
    REQUIRE(input != nullptr);
    input->start();
    out->startBackgroundThread();
    MidiClockOut clock;
    clock.requestStart();
    const double t0 = juce::Time::getMillisecondCounterHiRes();
    std::vector<double> intervalsMs;
    for (double now = t0; now < t0 + 4000.0; now = juce::Time::getMillisecondCounterHiRes())
    {
        clock.observe(now, (now - t0) * 126.0 / 60000.0, 126.0);
        const auto events = clock.schedule(now, 50.0);
        const double offset = static_cast<double>(juce::Time::getMillisecondCounter()) - juce::Time::getMillisecondCounterHiRes();
        juce::MidiBuffer buffer;
        for (const auto& e : events)
            buffer.addEvent(e.message, static_cast<int>(std::lround((e.timeMs - now) * 10.0)));
        if (!events.empty())
            out->sendBlockOfMessages(buffer, now + offset, 10000.0);
        juce::Thread::sleep(10);
    }
    juce::Thread::sleep(100);
    const std::scoped_lock guard(receiver.lock);
    const auto bpm = receiver.in.bpm(juce::Time::getMillisecondCounterHiRes() * 0.001);
    std::printf("received: %s BPM, %d Start\n", bpm ? juce::String(*bpm, 3).toRawUTF8() : "no", receiver.starts);
    REQUIRE(bpm.has_value());
    CHECK_THAT(*bpm, WithinAbs(126.0, 0.5));
    CHECK(receiver.starts == 1);
    input->stop();
}
