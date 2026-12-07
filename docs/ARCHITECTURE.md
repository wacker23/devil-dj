# Devil-DJ — Architecture

This document is the contract between modules. Changing a public interface or the threading model here requires the owner's approval (see `CLAUDE.md`).

## 1. Threads

| Thread | Owner | Does | Must never |
| --- | --- | --- | --- |
| Audio (device callback) | `engine::AudioEngine` | Decks, voices, mixer, FX, master clock, recording tap | Allocate, lock, block, do I/O, call QuickJS |
| Headphone device callback (P2-25, only with the separate-headphones layout) | `engine::CueDevice` | Read the cue from `AudioEngine::separateCueOutput()` (a `dsp::DriftBuffer`), resampled to its own clock | The same as the audio thread; touch anything but that buffer |
| UI (JUCE message thread) | `app`, `ui` | Components, input, painting at VBlank | Do analysis, DB writes, decoding |
| Track loader pool (2) | `engine::TrackLoader` | Decode files into `TrackBuffer` | Touch UI components |
| Analysis pool (cores − 1, low priority) | `analysis::AnalysisService` | Waveform, BPM/grid, key, loudness, phrase, stems | Run at normal priority while a deck plays |
| DB writer (1) | `library::Database` | All SQLite writes (serialized) | Block the UI waiting on a write |
| Code deck (1) | `codebeat::CodeDeck` | QuickJS eval + pattern queries every 25 ms | Run longer than its time budget |
| Matcher worker (1, below normal priority) | `matcher::MatcherService` | Candidate query, scoring, ranker training at exit, Smart Sort, kNN graph | Write to the DB except through the DB writer |
| Pattern scheduler (inside Code deck + Beat Maker timers) | `engine::Scheduler` producers | Push `ScheduledEvent`s ahead of time | Push events in the past |
| Recorder writer (1) | `engine::Recorder` | Drain record FIFO to disk | — |
| Housekeeping timer (UI thread, 10 Hz) | `engine::AudioEngine` | Free objects from the garbage queue, read xrun counters | — |

Communication:

```
UI / workers ──EngineCommand──▶ SpscQueue ──▶ Audio thread
Audio thread ──EngineState───▶ TripleBuffer ──▶ UI (read at VBlank)
Producers ──ScheduledEvent──▶ SpscQueue (one per producer) ──▶ Audio thread
Audio thread ──old pointers──▶ GarbageQueue ──▶ housekeeping frees them
Audio thread ──samples───────▶ Recorder FIFO ──▶ writer thread
```

Each producer thread gets its **own** SPSC queue into the engine (UI commands, loader, code deck, Beat Maker), so every queue stays single-producer/single-consumer.

## 2. Module dependency rules

```
app ──▶ ui ──▶ engine, library, analysis, beatmaker, codebeat, matcher
matcher ──▶ library (queries, choice log), util
codebeat ──▶ engine (Scheduler, Voices), util
beatmaker ──▶ engine (Scheduler, Voices), dsp, util
analysis ──▶ dsp, library (results), util
engine ──▶ dsp, util
library ──▶ util
dsp ──▶ util
```

`engine` and `dsp` never include JUCE GUI modules. `dsp` has no knowledge of decks or tracks — pure signal processing, unit-testable in isolation.

## 3. Engine

### 3.1 Callback flow (per block)

1. `ScopedRealtimeContext guard;` (debug allocation check)
2. Drain command queues (bounded: at most 256 commands per block).
3. Drain scheduled-event queues into the sorted `EventBuffer` (fixed capacity, insertion by timestamp).
4. `MasterClock::beginBlock(numSamples)` → block start/end beat positions.
5. Execute quantized actions whose target sample falls inside this block (split the block at those sample offsets).
6. Render each source into its channel buffer: decks (with stretcher), sampler slots, Beat Maker bus, code deck bus (voices triggered from `EventBuffer` at exact sample offsets).
7. Channel strips (trim, EQ/isolator, filter, color FX, fader) → FX units on their targets → crossfader → master + cue buses.
8. Limiter, meters, output routing (stereo / 4-channel / split mode), recorder tap.
9. Publish `EngineState` to the triple buffer, update CPU load and xrun counters.

All buffers are pre-allocated in `audioDeviceAboutToStart` for the maximum block size.

### 3.2 Commands

```cpp
namespace devildj::engine {

using DeckId = std::uint8_t;   // 0..3

struct LoadTrack    { DeckId deck; const TrackBuffer* buffer; TrackMeta meta; }; // ownership via registry, see 3.6
struct Play         { DeckId deck; bool quantized; };
struct Pause        { DeckId deck; };
struct CuePress     { DeckId deck; };
struct CueRelease   { DeckId deck; };
struct Seek         { DeckId deck; double samplePos; };
struct SetParam     { ParamId param; float value; };                  // every knob/fader: smoothed on the audio thread
struct HotCue       { DeckId deck; std::uint8_t slot; HotCueOp op; }; // trigger / release / set / delete
struct Loop         { DeckId deck; LoopOp op; Fraction beats; };
struct BeatJump     { DeckId deck; Fraction beats; };
struct SetSync      { DeckId deck; bool on; };
struct SetMaster    { std::optional<DeckId> deck; double internalBpm; };
struct FxCommand    { std::uint8_t unit; FxOp op; std::uint8_t slot, index; float value; }; // P3-08: per slot
struct FxSetEffect  { std::uint8_t unit, slot; dsp::fx::Effect* effect; };       // handed over by pointer
struct SamplerCmd   { std::uint8_t bank, slot; SamplerOp op; const SampleBuffer* buffer; };
struct Transition   { DeckId from, to; TransitionPlan plan; };
struct Record       { RecordOp op; };

using EngineCommand = std::variant<LoadTrack, Play, Pause, CuePress, CueRelease, Seek, SetParam,
                                   HotCue, Loop, BeatJump, SetSync, SetMaster, FxCommand,
                                   SamplerCmd, Transition, Record /* ... */>;

static_assert(std::is_trivially_copyable_v<EngineCommand>);
}
```

`ParamId` is a flat enum of every continuous parameter (`Deck0Tempo`, `Ch0EqLow`, `Crossfader`, `Fx1Slot0Wet`, …) so MIDI Learn and the keymap address parameters uniformly.

### 3.3 Engine state (published each block)

```cpp
struct DeckState {
    bool loaded, playing, keyLock, sync, isMaster, slip, looping, reverse;
    double positionSamples;        // what the listener hears (latency-compensated)
    double slipPositionSamples;
    double rate;                   // effective playback rate
    double bpm;                    // effective BPM after tempo
    float tempoPercent;
    std::int8_t transposeSemis;
    double loopIn, loopOut;
    float peakL, peakR, rms;
    std::uint64_t trackId;
};

struct EngineState {
    std::uint64_t blockCounter;
    double hostTimeSeconds;        // juce::Time::getMillisecondCounterHiRes()/1000 at publish
    double sampleRate;
    std::array<DeckState, 4> decks;
    double masterBpm, masterBeat;
    std::array<ChannelMeter, 8> channels;  // 4 decks, sampler, beatmaker, codedeck, mic
    float masterPeakL, masterPeakR, limiterGainReductionDb;
    float cpuLoad;                 // 0..1 of block budget, smoothed
    std::uint32_t xruns, lateEvents;
    bool recording; double recordSeconds;
};
```

The UI extrapolates playheads: `pos + rate * sampleRate * (now - hostTimeSeconds)`.

### 3.4 Deck

```
TrackBuffer ──▶ PlayHead (double pos, rate) ──▶ [key lock?] Stretcher : Resampler ──▶ deck out
                    ▲                                    │
            loops, cues, slip, jog                 latency compensation
```

- Position is a `double` in source samples. Rate = tempo × pitch bend × jog override × sync correction.
- Without key lock: `dsp::Resampler` (cubic Hermite default; 16-tap windowed sinc in "high quality" setting).
- With key lock: `dsp::Stretcher` (Signalsmith Stretch). The stretcher consumes `rate × blockSize` input samples per block; its input/output latency is subtracted from the reported position so waveform and sound match. Scratching and reverse bypass the stretcher.
- Every discontinuity (jump, loop wrap, hot cue) uses a 2 ms equal-power crossfade between old and new read positions (two read heads for the fade duration).
- Slip: a second "shadow" playhead always advances at the normal rate; when slip ends, the main playhead jumps (with fade) to the shadow.
  As built (P3-04): `Deck` keeps a set of slip reasons (loop, held hot cue, scratch, pause from playing). The first one to start (slip on, deck playing) puts the shadow at the playhead; while any is active the shadow advances by the normal rate (tempo x bend x sync correction) each sample, also while paused; when the last one ends the playhead jumps there through the 2 ms crossfade (paused: play starts there). A seek, back cue or slip off drops the shadow (you stay where you went). The engine marks a hot cue pressed while playing with slip on as held (`slipHoldPad`) and returns on its release, calling off its quantized jump if it hasn't happened yet. Reverse (P3-05) adds its own reason.
- Reverse and stops as built (P3-05): `Deck::setReverse` negates the rate (key lock bypassed, crossfaded in and out like a scratch); loops wrap from start back to end; the start of the track stops the deck. `brake(s)` / `spinBack(s)` are stop ramps (brake: rate x (1 - t/T); spin-back: to -3x in 60 ms, then x (1 - u)^2 to 0) that end paused; play cancels them; the ramp is a slip pause from its first sample. The engine's `Stop{kind}` and `SetStopStyle` (how TogglePlay stops, the times); quantized jumps run at once while reversed or stopping. A deck leads the master clock with its slip shadow while slipping, and not at all while reversed or braking without slip (the clock runs on at its tempo); sync's phase follow pauses for a deck that is reversed, stopping or slipping.
- Slicer as built (P3-07): the engine keeps each deck's slicer domain (8 / 16 / 32 grid beats from the bar at or before the track's timeline - the slip shadow while slipping) and shifts it on by its length as the timeline passes its end (placed anew after a jump). A held slicer pad is a slip hold that works with slip off (`Deck::beginSlicerHold`); its slice loops from the next slice boundary (a queued jump with the loop, so the roll is in phase with the timeline); the last pad up exits the loop and returns to the shadow.
- Quantized actions are stored as `PendingAction{targetSample, action}` (fixed array of 16 per deck) and executed when the block reaches the target.

- Stems as built (P6-04): a deck can have its track's `StemBuffer` (drums, bass, other, vocals; 16-bit stereo at the device rate, the track's length, from the stem cache by `engine::loadStems` on a loader thread). The deck mixes them where it reads: every read head (playhead, jump tails, the key-lock feed) reads the four stems through the resampler with a gain each, so they stay in sample-exact step through loops, scratch, slip, reverse and key lock. Each stem has a level, mute, solo (any solo: only soloed stems) and an FX send; gains ramp over 20 ms. While every stem is at its default the deck reads the track itself (bit-exact; the stems add back to it within 16-bit rounding, so switching is seamless). Stems with the FX send off go to a second (dry) output; with key lock a second stretcher, primed with the same history, stretches it. `SetStem{deck, stem, Level | Mute | Solo | Fx | Reset, value, seconds}`; a new track resets them. P8-12: Level with `seconds > 0` is a timed fade, `Deck::fadeStemLevel`. The level moves once per rendered block along a fader's square law, with the fader's position linear in time and the gain its square, and the 20 ms ramps glide between blocks. A hand-set level, a reset or a new track stops it, and `DeckState::stemFading` (bit = stem) shows it. `DeckState` gains stemsLoaded, stemsId, stemLevel[4], stemMute / stemSolo / stemFx (bit = stem), stemsActive (reading the stems), stemsDry.

- Drum Swap as built (P6-05): each deck has 8 loop slots (`SetSwapLoop{deck, slot, loop, id, beats}`, owned by the registry; they stay across tracks) that can play in place of its drums stem, mixed where the drums stem is read, so they get its level / mute / solo / FX send. A loop follows the deck's beatgrid from the bar it started on (`(position - anchor) / beat length` wrapped to its beats, Hermite with its ends joined), so it stays in step through tempo, loops, jumps, scratch and key lock. `DrumSwap{deck, slot, Single | Layer | Off}` queues a `Swap` action for the grid's next downbeat: it fires 4 ms (`kSwapFadeSeconds`) plus key lock's read-ahead before the bar, and the sample-by-sample crossfade of drums stem and loops ends on it. Paused (or reversed, braking, scratching) it applies at once, new loops counting from the bar at or before the playhead; without a grid at once at 120 BPM. Presses before the bar build one change. `DeckState` gains swapLoaded, swapActive (bit = slot) and swapQueued (the waiting mask, -1 = none). The app keeps the banks in `Documents\Devil-DJ\DrumSwap` (`app/DrumSwapBank`).

### 3.5 Master clock, sync and quantize

- `MasterClock` holds `bpm` and `beat` (double). Source: the master deck (`beat` = that deck's grid beat at its playhead) or internal tempo when nothing is master.
- As built (P2-18, `engine/MasterClock`): `beginBlock(numSamples, decks)` runs at the start of each render chunk, before the decks render, with each deck's playing / grid / synced flags, grid beat at its playhead and BPM as heard (grid BPM x rate). Modes: Auto (the leading deck while it plays, else the first playing synced deck with a grid), Deck n, Internal (commands `SetClockSource`, `SetInternalTempo`). A deck that takes over keeps the clock's bar count: its beat plus the whole bars (multiple of 4) nearest to where the clock was. With no deck leading the clock runs on from its last beat at the internal tempo, which takes over the last leading deck's tempo, so the beat never jumps. The engine counts an absolute sample clock (`blockStart()` / `blockEnd()`, `EngineState::sampleClock`); `beatAt(sample)` / `sampleAt(beat)` are linear in the current block. `EngineState` carries masterBpm, masterBeat (end of the last block), masterSource (-1 = internal), clockMode, internalBpm. Until P2-19 every deck counts as synced.
- `sampleAt(beat)` / `beatAt(sample)` convert within the current block using the current BPM; producers schedule at most 150 ms ahead, so tempo changes cause negligible error.
- **Sync**: follower rate = `masterBpm / trackBpm` (×2 or ÷2 if closer to 1). Phase error `e = wrap(masterBeatFrac − deckBeatFrac)` in [−0.5, 0.5). Correction: `rate *= 1 + clamp(k·e, ±0.005)` with k ≈ 0.02 per block; on sync-press while playing, phase is snapped in one jump (with fade) if |e| > 0.1 beat.
- As built (P2-19): `AudioEngine::followMaster` runs right after the clock advances, before the decks render. Each synced deck that doesn't lead: tempo = master BPM x q / grid BPM with q in {1/2, 1, 2} (the one nearest rate 1), set through `Deck::setSyncTempo` (the fader range widens if needed); phase error e = wrap(masterBeat x q - deckBeat); when sync starts (SYNC pressed, play on a synced deck) and |e| is over 2 ms the deck jumps into phase once (`seek`, with its fade); otherwise `Deck::setRateCorrection(1 + clamp(e seconds / 0.05 s, +-0.5 %))`. Sync lock: SetTempo / NudgeTempo / ResetTempo on a synced follower set the leader's tempo (or the internal tempo) so the follower gets the tempo asked for, and every synced deck moves with it. Auto prefers a playing synced deck as the leader, else any playing deck with a grid. `DeckState` gains synced, master, phaseErrorMs.
- **Quantize**: target = next grid point at the chosen resolution after "now + 1 block".
- As built (P2-20): `SetQuantize{on, beats}` (1/8, 1/4, 1/2, 1) is engine-wide; `Play` and `Seek` also take `quantized` for one command. Each deck has up to 16 queued actions, run in order: Play (at a master-clock beat: the clock's next grid point when the command arrives, if another deck leads; else immediately) and Jump (when the playhead crosses its own next grid point, to a grid point plus the overshoot, so the phase is kept to the sub-sample). `renderDeckWithActions` renders the deck up to the sample an action falls due, runs it, renders the rest. A cue set while paused, and a quantized seek while paused, snap to the nearest grid point at once. Pause calls a waiting play off; a new track clears the queue. Hot cues, loop in and beat jump (P2-21, P3) queue the same Jump.

- Hot cues as built (P3-01): the engine holds each deck's 16 slots (`SetHotCues`, buffer samples; length > 0 = a hot loop) and acts on `HotCue{deck, slot, Press | Release | Delete}`: an empty slot is set at the playhead (quantize: the nearest grid point); a set one, playing, jumps there (quantize: the P2-20 queue, at the next grid point, phase kept); paused, it plays from it while held (release: back and paused; Play takes over). `DeckState::hotCueStart / hotCueLength / hotCuePreview` report them; the app (`app/HotCueStore`) loads a track's cues from `cues` at the deck's rate after the track, and once the engine shows them writes every change it sees (a new cue gets its pad's colour) through the library's writer thread. Colours and labels live in the app and the library only. A queued jump whose grid point an earlier jump already passed runs at once, without overshoot.

- Loops as built (P3-03): `Deck` holds one loop (`setLoop` / `exitLoop`); while active, playing forward and not scratching, `render` splits the block at the sample the playhead reaches the end and wraps to start + the overshoot (modulo the length) through the deck's 2 ms jump crossfade - also with key lock, where the split re-primes the stretcher. A seek outside the loop ends it. The engine's `Loop{op}`: auto (toggle, the size in grid beats 1/64-512, from the grid point at or before the playhead with quantize on), in / out (in on the grid point before, out on the nearest), halve / double (no loop: the auto-loop size), reloop (the last loop from its start), exit, set (a stored loop, and a jump to its start). Beat jump while looping moves the loop and the playhead. A hot loop pressed loops (quantized: the queued jump carries the loop and starts it there); an empty pad (or the memory key) while looping stores the loop.

### 3.5b Separate headphone device (P2-25)

Output layout `SeparateCueDevice`: the main device gets the master on 1/2; after each render chunk the engine writes the cue bus into `dsp::DriftBuffer` (lock-free, one writer / one reader, 32 k frames, nothing allocated after construction). `engine::CueDevice` opens a second device of the same driver and its callback reads the buffer: 4-point cubic interpolation at the ratio writer rate / reader rate x (1 + c), where c = 0.01 x the relative fill error (smoothed over ~2 s), clamped to +-0.5 %, keeps the fill near its target (1.5 x both block sizes + 128 frames, ~20 ms at 48 kHz / 256): the two clocks may drift a few hundred ppm. The reader starts silent, plays once the target of fresh audio is there, and goes silent and primes again if it runs dry; the writer drops a block that doesn't fit. So the cue lags the master by the target plus the second device's own latency.

### 3.6 Ownership of big buffers

- `TrackBuffer` and `SampleBuffer` are created by loader threads and registered in `BufferRegistry` (UI-thread object holding `std::shared_ptr`s).
- The engine receives raw `const T*` plus a registry id. When the engine stops using a buffer it pushes the id to `GarbageQueue`; the housekeeping timer drops the registry's `shared_ptr`. The audio thread never decrements a reference count.
- `StemBuffer` (P6-04) is owned the same way (`BufferRegistry::addStems`, same ids, same release path): `LoadStems{deck, track, stems, id}` is taken only while `track` is on the deck (else the id comes straight back); the deck's stems go back with its track when a new one replaces it.

### 3.7 Scheduler and voices

```cpp
struct ScheduledEvent {
    std::int64_t sampleTime;       // absolute engine sample clock
    SourceId source;               // BeatMaker, CodeDeck, Sampler sequencer
    VoiceKind kind;                // Sample, DrumSynth, Synth
    std::uint16_t soundIndex;      // index into SoundBank (resolved off the audio thread)
    float note, velocity, gain, pan, speed, cutoffHz, hpfHz, resonance;
    float attack, decay, sustain, release, durationSeconds;
    float roomSend, delaySend, crush;
    std::uint8_t chokeGroup;
    std::uint32_t highlightToken;  // for Code Beat active highlighting
};
```

- `engine::Voices` has fixed pools (64 sample voices, 32 synth voices, 16 drum-synth voices per source). Allocation is by free list; stealing = oldest released, then oldest playing.
- Events start at their exact sample offset within the block. Events with `sampleTime` earlier than the block start are dropped and counted as `lateEvents`.

### 3.8 Mixer graph

```
Deck A ─▶ Strip ─┐
Deck B ─▶ Strip ─┤                 ┌─▶ Master bus ─▶ Limiter ─▶ meters ─▶ out 1/2 (or split L)
Deck C ─▶ Strip ─┼─▶ Crossfader ───┤
Deck D ─▶ Strip ─┤   (A/THRU/B)    └─▶ Record tap
Sampler ▶ Strip ─┤
BeatMkr ▶ Strip ─┤
CodeDk ─▶ Strip ─┤
Mic ───▶ Strip ─┘ (thru)
Cue bus = Σ (pre-fader channels with CUE on) mixed with master (after master gain) by cue/master knob ─▶ headphone level ─▶ Limiter ─▶ out 3/4 (or split R)
```

Strip = trim → EQ/Isolator → Color FX (filter etc.) → [FX unit insert if targeted] → fader. FX units targeting "master" process the master bus before the limiter.

As built (P7-01): the engine always had four deck slots and strips; 4-deck mode is the UI's. `MainLayout` stacks A over C and B over D (`DeckView::setCompact`, ~224 px each) with four waveform lanes across (upright waveforms stay 2-deck); `MixerView` shows C A | master | B D with each channel's crossfader side (A / THRU / B) on a button under its CUE (C on A and D on B by default, saved). The keyboard's deck layers are `KeyboardController::setDeckLayer` / `route`: a key bound to deck A or B plays deck C or D while its hand's layer is on, decided at the press (kept in `held`, so the release goes to the same deck). Turning 4-deck mode off pauses C and D and puts both hands on A / B. Automix, the Track Matcher's idle deck, the choice log and the two FX units stay A / B.

Stems past the effects (P6-04): a deck's dry stems (FX send off) get their own `ChannelStrip` with the channel's trim / EQ / filter settings (copied each block while it runs, reset when it starts) and join the channel after its FX units (color FX, pad FX, release FX, the units on the deck), before the meter, cue send and fader.

Color FX as built (P3-10): `dsp::fx::ColorFx` per channel, right after the strip's filter (before the FX units); the engine routes each channel's FILTER parameter to the strip's filter (character Filter) or to its color FX (the strip's filter then goes to its centre over 20 ms); `SetColorFx{type}` chooses for all channels; the state's channel `filter` is the knob either way.

Release FX as built (P3-11): `dsp::fx::ReleaseFx` per channel after the color FX: held = its character on the music, let go = the dry cut and the effect ending it over the beat length; once it has ended the engine pauses the deck and resets it when the deck is silent (or when play starts). It keeps the last 16 s of the channel (also while idle) for brake / spin-back to play from; idle = untouched.

Sampler as built (P3-13): `engine::Sampler` - 32 slots (4 banks x 8), 8 voices each with its own stretcher; one-shot / loop / gate; sync stretches a sample to the master tempo from its BPM (the library's, or a power-of-two number of beats over its length), primed so what is heard starts on its first frame; a quantized press waits for the master clock's next grid point (the engine turns the beat into a sample offset after the clock has advanced). The sampler is mixer channel `kSamplerChannel` (= 4, after the decks): the same `mixChannel` path as a deck (strip, color FX, pad FX, release FX, the FX units targeting Sampler, meter, cue, fader, crossfader). Sample buffers come from the `BufferRegistry` and are handed back through the release queue when replaced.

Sequencer as built (P3-15): `engine::Sequencer` holds one sequence (1 / 2 / 4 bars, up to 128 events of beat / slot / press-or-release, fixed storage) pinned to the master clock's bars: an event at beat b fires wherever the clock is at b mod the length, at its exact sample in the block (`process` before the sampler renders). While recording, the engine's sampler-pad commands are recorded at the beat they sound (the quantized one when quantize is on), on the 1/16 grid; one recorded in the current pass isn't fired again in it. The app (`app/SequenceStore`) keeps 8 per sampler bank as JSON in the settings, loads one with `SequencerCommand Clear` + `SequencerEvents` chunks and takes back what was recorded from the engine state.

Auto-transition as built (P3-17): `StartTransition` plans it on the audio thread: the incoming deck gets sync on, its low EQ killed and a quantized play queued for the start beat (the next 16-beat boundary of the master clock unless given); once a block, after the clock advances, `runTransition` sets the lanes from the progress p = (beat - start) / length: the crossfader from where it was to the incoming deck's side (or, without opposite A / B sides, the outgoing fader down), the low EQ swap at p = 0.5, the style's high-pass sweep on the outgoing deck or its release-FX echo out from p = 0.75; at p = 1 the outgoing deck stops (the echo out stops it itself) and its EQ / filter / fader come back. `CancelTransition` stops it where it is.

Pad FX as built (P3-12): each channel has 8 more `FxSlot`s (one per pad of the current bank) after the color FX, before the release FX; the app (`app/PadFxPresets`) installs the bank's effects behind both decks' pads (`installPadEffect` / `PadFxSetEffect`, owned and handed back like the units' effects) and a press is `PadFxCommand` On / Off - or `ReleaseFxCommand` for a release preset. The presets are JSON in the settings.

FX as built (P3-08): `dsp::fx::Effect` (prepare / reset / process the wet signal in place with a `BeatContext` from the master clock / `hasTail` / beats / normalised parameters); `dsp::fx::FxSlot` wraps one: out = (1 - wet x m) in + wet x g x fx(m x in), the send m ramped over 20 ms, g = 1 with a tail (it rings out after the send closes, until 50 ms below -100 dBFS or 30 s) and g = m without; an Off slot doesn't touch the signal (bit-exact). `dsp::fx::FxUnit`: 3 slots in series (multi) or slot 0 alone (single). The engine has 2 units with a target each (deck 1-4 after the strip's filter and before the fader - the meter and the headphone cue hear it - the sampler and code deck once they exist, the master before master gain); changing the target resets the unit. Effects are created and prepared on the message thread (`AudioEngine::installEffect`, which owns them), handed over by pointer, and the replaced one comes back through `releasedEffects` for `collectEffects()` to delete; `prepare` prepares them again for a new device.

### 3.9 Recorder

Record tap copies the master (post-limiter) into a lock-free FIFO sized for 2 s; a writer thread writes WAV 24-bit or FLAC with `juce::AudioFormatWriter::ThreadedWriter`. Overflow is counted and reported (never blocks the audio thread).

As built (P3-16): `engine::RecordTap` (a lock-free SPSC ring of stereo frames, 2 s at 192 kHz, allocated once; dropped frames counted) is filled after the limiters with the master or the headphones; `engine::Recorder` is its own writer thread (not ThreadedWriter: it reads the tap directly) writing 24-bit WAV or FLAC, with auto start at the first sample above -60 dBFS and auto split after 20 s below it (at the exact sample). The app writes a `.txt` tracklist and a `.cue` sheet next to each finished file from the session's history (`app/RecordingSheets`).

## 4. DSP design notes

| Block | Design |
| --- | --- |
| Parameter smoothing | One-pole or linear ramps over 20 ms; all user-facing gains in dB internally |
| EQ mode | RBJ biquads: low shelf 70 Hz (Q 0.7), peak 1 kHz (Q 0.7), high shelf 13 kHz (Q 0.7); range −26…+6 dB |
| Isolator mode | Linkwitz-Riley 8th order (Butterworth 4th order squared, 48 dB/oct) at 250 Hz and 2.5 kHz with the matching 4th-order all-pass on the low band, so bands sum flat; per-band gain −∞…+6 dB. (Was LR4; LR4 only takes ~40 dB off a killed band at its centre, P1-10 requires > 60 dB.) |
| Channel filter | TPT (topology-preserving) state-variable filter; knob < 0.5 → LP 20 kHz→60 Hz (exponential), > 0.5 → HP 20 Hz→10 kHz; resonance setting; dead zone ±2 % around centre |
| Crossfader curves | Smooth: `gA = cos(x·π/2)`, `gB = sin(x·π/2)`; Linear; Cut: full level until 5 % from the far end |
| Limiter | 1.5 ms look-ahead, peak detector with 5 ms release, ceiling −0.3 dBFS, true-peak 4× oversampled detector in "high quality". Gain = per-sample requirement (ceiling / peak), min-held over look-ahead + 1 samples, released, then averaged over the look-ahead, so the output provably stays under the ceiling; latency = look-ahead (72 samples at 48 kHz), published as `masterLatencySamples` |
| Resampler | Cubic Hermite (default), 16-tap Kaiser-windowed sinc (high quality) |
| Stretcher | `dsp::Stretcher` interface; `SignalsmithStretcher` with `presetDefault(channels, sampleRate)`; transposition in semitones; latency exposed via `getLatencySamples()` |
| Reverb | 8-line feedback delay network, Householder matrix, damping LP per line, pre-delay; tempo-free |
| Delays | Fractional delay lines (Hermite interpolation), tempo-synced times from MasterClock, LP/HP in feedback, ping-pong option |
| Roll / Freeze | Capture N beats into a ring, loop it quantized while held, fade 3 ms at boundaries |
| Loudness | ITU-R BS.1770-4 K-weighting + gating (offline, analysis only) |

## 5. Analysis pipeline

```
AnalysisJob(trackId) ──▶ decode (mono 22.05 kHz + full-rate stereo for waveform)
   ├─▶ WaveformBuilder (150 pts/s, 3 bands, peaks+RMS) ──▶ cache file
   ├─▶ BeatTracker v2 (onset flux → tempogram → DP beats → constant fit, steady / live → downbeat) ──▶ beatgrid
   ├─▶ KeyDetector (chroma → 24 profiles) ──▶ key, confidence
   ├─▶ Loudness (BS.1770) ──▶ LUFS, auto-gain dB
   ├─▶ [Phase 6] Phrase, vocal presence, stems (ONNX)
   └─▶ results ──▶ DB writer (transaction) ──▶ change notification ──▶ UI
```

Each analyzer is a pure function `Result analyze(const AnalysisInput&, const Params&)` with no global state, so it is unit-testable with generated signals. Results carry `analysisVersion`; bump it when an algorithm changes.

`analysis::AnalysisService` (P2-12): a queue of track ids and cores - 1 workers (at most 4) at the lowest thread priority. The app hands it a decoder function (engine::decodeTrack) so the analysis module doesn't depend on the engine. Per track: decode at the file's rate, the mono 22.05 kHz signal (sinc resampler), the analyzers (`void(const AnalysisInput&, AnalysisResult&)`), then results are written in batches (up to 25 tracks or ~1 s per transaction) with `analysis_version = kAnalysisVersion`; a failed track gets `-kAnalysisVersion` and isn't retried until the version changes. BPM and beatgrid are not overwritten when the user locked them. Imports enqueue new tracks; at start every present track with an older version is queued; the browser refreshes at most ~2.5 times a second while results stream in.

Phrases (P6-06, analysis version 7): `analysis::detectPhrases` on the mono signal and the grid the beat analyzer found. Per bar: chroma (80 Hz - 5 kHz), three band levels and the onset density; a bar-by-bar self-similarity matrix (chroma distance plus band levels z-scored over the track) and Foote novelty with an 8-bar Gaussian checkerboard; a DP picks the boundaries - phrases of 8 / 16 / 24 / 32 bars (4 at a cost), each boundary worth its novelty less 0.22, a small bonus on the 8-bar grid, the last phrase what remains. Energy per phrase: 0.7 x loudness against the loudest phrase (18 dB range) + 0.3 x onset density against the busiest. The app shows them on the zoomed waveform; right-click edits (`app/PhraseEdit`). Evaluation: generated tracks with known sections (tests/analysis/PhraseEval.h) and, hidden, the owner's edited tracks.

Beat tracker v2 (after the owner's eval set, analysis version 4): the tempogram peak is chosen with half the beat lag counted too (against 2/3-tempo errors on eighth-note hi-hats), the octave rules unchanged. The constant grid's outlier gate tightens pass by pass (15 % of a period down to 20 ms). The beats are split into straight pieces (15 ms): when at least 40 % sit in pieces at one exact tempo the track is steady and the constant grid is refitted on the beats in phase with them (the other pieces are slips of the beat chain). Otherwise, when the constant grid keeps under half the beats within 25 ms, the chain is followed again with a looser DP (tightness 100 instead of 400) and a tempo-following grid (up to 16 anchors, as few as keep the beats within ~15 ms) is used if it keeps at least 12 % more of them on the grid; its BPM is the average (beats over time). `beatgridJson` writes one anchor per tempo change.

`analysis::detectKey` (P2-15, `analysis/KeyDetector`): 8192-point FFT every 2048 samples on the mono 22.05 kHz signal (Hann), spectral peaks between C2 and C7 with parabolic frequency refinement; the tuning is the magnitude-weighted circular mean of the peaks' deviation from A = 440 and is taken out before the peaks go into 36 bins per octave and fold to 12 pitch classes (centre third of a semitone 1, outer thirds 0.5). Each frame's chroma is normalized and weighted by the frame's RMS (frames under -60 dBFS skipped), the sum is correlated (Pearson) with the Krumhansl-Kessler major / minor profiles at all 12 roots. Output: key 0..23, confidence (correlation x lead over the runner-up / 0.15, both clamped to 0..1), tuning in cents. `keyAnalyzer` writes musical_key / key_confidence (analysis version 3); nothing is written when no key is found, so a tag's key stays. Display: `util/MusicalKey.h` (musical or Camelot, setting `keyNotation`).

`analysis::integratedLoudness` (P2-16, `analysis/Loudness`): BS.1770-4 on the full-rate stereo (a mono file is measured as it plays, duplicated on both channels). K-weighting = high shelf + high pass, derived for any rate by the bilinear transform from the analog design (equal to the standard's 48 kHz coefficients); mean squares per 100 ms step, 400 ms blocks every 100 ms, absolute gate -70 LUFS, relative gate -10 LU. `loudnessAnalyzer` writes tracks.loudness_lufs (analysis version 5); auto_gain_db stays empty: the app turns the loudness into a trim for the user's target when a deck loads (Auto Gain: trim = target - LUFS within the trim's +-12 dB; settings `autoGain`, `autoGainTarget`). A track loaded before its analysis gets the trim when the result arrives, if the deck is stopped and the trim wasn't touched.

Track Matcher features v1 (P2-24, `analysis/TrackFeatures`, `analysis/FeatureNormalizer`): one pass over the mono 22.05 kHz signal (1024-point FFT every 256 samples) gives the energy inputs per 16-bar window of the grid (30 s without one) - loudness dB, onset rate, low ratio < 150 Hz, centroid -, the 32-d sound vector (MFCC 1-13 mean / sd, centroid, roll-off, flatness, onset rate, low / high ratios) and the 48-d groove (accents on the 16 sixteenths of a bar in 3 bands, from the grid the beat analyzer just found). `featureAnalyzer` stores them raw in `track_features` (schema v2; analysis version 6). When the analysis queue empties after writing features, `normalizeLibraryFeatures` recomputes every track's 0..1 energy (window percentiles of the weighted z-score over all of the library's windows; whole = mean, intro = first, outro = last, curve as float16) and the library statistics in `feature_stats`.

## 6. Library

- SQLite in WAL mode at `%APPDATA%\Devil-DJ\library.db`. One writer thread; UI reads through a read-only connection.
- Repositories return plain structs; UI models (`TrackTableModel`) cache pages of 200 rows.
- Repositories (`TrackRepository`, `PlaylistRepository`, `CueRepository`, `TagRepository`) work on the connection they are given: a reader connection for reads, the writer connection inside a `Database::write` job for writes. Writes note what they changed (`Change{table, id, removed}`); after each job the writer thread hands the list to `Database` change listeners (rolled-back work is dropped). Listeners run on the writer thread and must post to their own thread (the UI posts to the message thread). Connections refuse to run on the audio thread (Debug, via RealtimeGuard).
- FTS5 virtual table `tracks_fts(title, artist, album, comment)` kept in sync by triggers.

## 7. Database schema (v1)

```sql
CREATE TABLE tracks (
  id INTEGER PRIMARY KEY,
  path TEXT NOT NULL UNIQUE,
  content_hash TEXT NOT NULL,
  title TEXT, artist TEXT, album TEXT, genre TEXT, year INTEGER, comment TEXT,
  duration_ms INTEGER, sample_rate INTEGER, bitrate INTEGER, file_size INTEGER,
  bpm REAL, bpm_locked INTEGER DEFAULT 0,
  musical_key INTEGER,            -- 0..23 (0 = C major ... 23 = B minor), NULL = unknown
  key_confidence REAL,
  loudness_lufs REAL, auto_gain_db REAL,
  rating INTEGER DEFAULT 0, color INTEGER,
  play_count INTEGER DEFAULT 0, last_played INTEGER,
  date_added INTEGER NOT NULL,
  analysis_version INTEGER DEFAULT 0,
  missing INTEGER DEFAULT 0
);
CREATE INDEX idx_tracks_bpm ON tracks(bpm);
CREATE INDEX idx_tracks_key ON tracks(musical_key);

CREATE TABLE beatgrids (
  track_id INTEGER PRIMARY KEY REFERENCES tracks(id) ON DELETE CASCADE,
  anchors_json TEXT NOT NULL,     -- [{"beat":0,"sample":12345,"bpm":128.0,"bar_beat":1}, ...]
  locked INTEGER DEFAULT 0
);

CREATE TABLE cues (
  id INTEGER PRIMARY KEY,
  track_id INTEGER NOT NULL REFERENCES tracks(id) ON DELETE CASCADE,
  kind INTEGER NOT NULL,          -- 0 hot cue, 1 memory cue, 2 memory loop, 3 hot loop, 4 mix in, 5 mix out
  slot INTEGER,                   -- 0..15 for hot cues
  start_sample INTEGER NOT NULL, length_samples INTEGER DEFAULT 0,
  label TEXT, color INTEGER
);
CREATE INDEX idx_cues_track ON cues(track_id);

CREATE TABLE playlists (
  id INTEGER PRIMARY KEY,
  parent_id INTEGER REFERENCES playlists(id) ON DELETE CASCADE,
  name TEXT NOT NULL,
  kind INTEGER NOT NULL,          -- 0 folder, 1 playlist, 2 smart, 3 history
  rule_json TEXT,                 -- smart playlists
  sort_order INTEGER DEFAULT 0,
  created_at INTEGER NOT NULL
);

CREATE TABLE playlist_tracks (
  playlist_id INTEGER NOT NULL REFERENCES playlists(id) ON DELETE CASCADE,
  track_id INTEGER NOT NULL REFERENCES tracks(id) ON DELETE CASCADE,
  position INTEGER NOT NULL,
  PRIMARY KEY (playlist_id, position)
);

CREATE TABLE tag_categories (id INTEGER PRIMARY KEY, name TEXT NOT NULL, sort_order INTEGER);
CREATE TABLE tags (id INTEGER PRIMARY KEY, category_id INTEGER REFERENCES tag_categories(id), name TEXT NOT NULL);
CREATE TABLE track_tags (track_id INTEGER REFERENCES tracks(id) ON DELETE CASCADE,
                         tag_id INTEGER REFERENCES tags(id) ON DELETE CASCADE,
                         PRIMARY KEY (track_id, tag_id));

CREATE TABLE history (id INTEGER PRIMARY KEY, session_id INTEGER NOT NULL,
                      track_id INTEGER REFERENCES tracks(id), played_at INTEGER NOT NULL, deck INTEGER,
                      previous_track_id INTEGER REFERENCES tracks(id));   -- transition source for the Track Matcher

CREATE TABLE analysis_artifacts (
  track_id INTEGER REFERENCES tracks(id) ON DELETE CASCADE,
  kind TEXT NOT NULL,             -- 'waveform', 'stems', 'phrases', 'vocal'
  path TEXT NOT NULL, version INTEGER NOT NULL,
  PRIMARY KEY (track_id, kind)
);

CREATE VIRTUAL TABLE tracks_fts USING fts5(title, artist, album, comment, content='tracks', content_rowid='id');
```

History (P2-23, `library::HistoryRepository`): one session per app run, created with its first play: a History playlist named "YYYY-MM-DD HH:MM" (its `id` is `history.session_id`), its tracks in play order. Each play adds the track to the playlist and a `history` row whose `previous_track_id` is the session's last track (the transition). Queries: entries(session), sessions(), transitions(), transitionCount(A, B), playedAfter(A); tracklist / exportTracklist (UTF-8 text with a BOM). The app's `PlayTracker` counts a library track as played after 60 s of playing since its load (once per load), checked 4 times a second.

Migrations live in `library/Migrations.cpp` as an ordered list of SQL strings; `PRAGMA user_version` stores the applied version.

Schema v4 (P6-06): `phrases(track_id, idx, start_seconds, bars, energy, edited)` - a track's phrases in order, the start in seconds from the start of the audio (so editing the grid doesn't move them), the length in bars, energy 0..1; `edited = 1` when the owner changed them (`library::PhraseRepository`): the analysis writer then leaves the track's phrases alone.

Schema v5 (P6-07): `cue_feedback(id, track_id, start_seconds, reason, accepted, at)` - the owner's answers to smart cue suggestions (`library::CueFeedbackRepository`): the habit model's labels and the acceptance rate.

Mix points (P6-08): a track's MIX IN / MIX OUT are `cues` rows of kind MixIn / MixOut (one each, file samples), set at the bar nearest the playhead (Alt + X / C, or right-click the waveform at a bar) and drawn on the waveform. The Auto plan takes them (`AutoInput::mixOutBeat` / `mixInBeat`): the transition starts at the MIX OUT, as long as fits before the end (4 bars at least), and the incoming track comes in from its MIX IN. Automix: a pair's saved transition still wins; else the Auto plan (with the points); else its own style from the MIX OUT; the first track starts from its MIX IN, and the next one is cued there when there's no plan. Automix decides the mix-out once per transition, when it asks for the plan.

Matcher v2 (P6-10): `util::mixRegions` (header-only, shared by analysis, matcher and app) defines a track's mix-in region (32 beats from its MIX IN / first phrase / 0) and mix-out region (32 beats before its MIX OUT / outro phrase / end). The phrase analyzer stores the regions' sound vectors (`track_embeddings` 'sound_v1' 'intro' / 'outro'; analysis version 8). The candidate query adds per track: the regions' energy (curve by window overlap), the intro / outro sound, vocal_intro / outro and the first / last phrase's bars. The app tells the matcher whether A's playhead is in its mix-out region (`MatchRequest::aInOutro`; a change is a trigger).

Vocal presence (P6-09, `app/VocalPresence`): from a separated track's vocal stem - its level per 0.1 s window (`vocal.json` beside the stems, made by the stem service after each separation, or from `vocals.flac` when missing). A window is vocal above both -40 dBFS and 18 dB under the track's loud vocals (95th percentile), so separation bleed and instrumentals read as none. Per phrase the share of vocal windows (drawn as a strip along the top of the waveform, "VOX" from half up); `track_features.vocal_intro` / `vocal_outro` = the first / last phrase's, written after a separation, when a separated track is loaded, after phrase edits, and at start for separated tracks that have none.

Smart cues (P6-07, `app/SmartCues`): every phrase start is a candidate with a reason (START the first, DROP the biggest energy rise, RISE / BREAK a change of 0.15 or more, OUTRO the last fall in the last third, else PHRASE), a rule score and 9 features (position, energy after / before / change, first, nearness to the end, main drop, length, energy against the loudest). A logistic regression (class-balanced, L2) on the candidates of every track the owner cued or answered - a candidate within 1 s of a hot cue or an accepted suggestion is cued, a rejected one isn't - is trained on a background thread at start and after every 5 answers; once it has 12 cued and 12 not, the score is half rule, half model. Suggestions: score 0.35 or more, not within 1 s of a set cue or a rejected one, the best that fit the empty pads A-H, in time order. Pressing such a pad sets the hot cue there (named by its reason); Shift + pad rejects it; both are written to `cue_feedback` and logged with the acceptance rate.

Schema v2 (P2-24, in `library/Migrations.cpp`; also `feature_stats` and an index on history transitions) adds `track_features`, `track_embeddings`, `choice_log`, `matcher_models` and `track_neighbors` — defined in `docs/MATCHER_SPEC.md` §11. History rows also record the previous track so transitions can be counted.

## 8. Files and folders

| What | Where |
| --- | --- |
| Settings | `%APPDATA%\Devil-DJ\settings.xml` |
| Library DB + backups | `%APPDATA%\Devil-DJ\library.db`, `...\backups\` |
| Analysis cache (waveforms, stems) | `%LOCALAPPDATA%\Devil-DJ\cache\<content_hash>.*` |
| Logs + crash dumps | `%LOCALAPPDATA%\Devil-DJ\logs\` |
| User content | `Documents\Devil-DJ\{Samples,Beats,Code,Recordings,Keymaps}` |

Waveform cache format `.wfm` (P2-17, `analysis/WaveformCache`): header (magic `DDJW`, version u16, sample rate u32, points/s u16, count u32, samples per point u32, overview points u16) + 6 × u8 arrays (low/mid/high × peak/RMS) + overview block (8 × u8: low/mid/high × peak/RMS, full-band peak/RMS). Levels are stored as sqrt(level) × 255. Written through a temporary file and a rename. The analysis service writes one per analyzed track at the file's rate; the track loader reads it as a load starts (`onWaveformPreview`: the decks draw it until the new buffer is on the deck), re-labels it for the deck's rate (same 150 points/s) and uses it for the loaded track; with no cache (or one that doesn't fit the decoded length) it builds the waveform and writes the cache.

## 9. UI architecture

- `MainComponent` hosts layout areas: top (deck A, mixer, deck B), centre (waveforms), bottom (browser / Beat Maker / Code Beat tabs), side panels (sampler, FX, next-track).
- Library browser (`ui::LibraryBrowser`): tree (Collection, Playlists, Smart playlists, History, Folders) + a `juce::TableListBox` fed by `ui::TrackTableModel`, which reads only the ordered id list on a sort / source change and the rows a page of 200 at a time when first painted (32 pages kept). It owns the UI's read-only connection and refreshes from the database change notifications (posted to the message thread). Imports run on a worker thread (`MainComponent::importToLibrary`). Search / filters (`ui::TrackFilter`) become one query: a join on `tracks_fts MATCH` (quoted prefix words) plus BPM / key / rating / colour / genre / tag conditions. Reader connections use memory-mapped reads, a 32 MB page cache and in-memory sorting. Smart playlists keep their rules as JSON in `playlists.rule_json` (`library::SmartRules`: field / operator / value, all or any); `library::toSql` turns them into a condition on `tracks t` each time the playlist is shown, so it is always current (track, tag and rule changes refresh it).
- All user actions go through `ui::ActionDispatcher::perform(CommandId, ActionPhase)`; components, `KeyboardController`, MIDI Learn and the phone remote all call it.
- As built (P8-05), UI size and accessibility (English only, the owner's choice on 2026-11-30):
  - Owner-facing strings in the menus, the setup guide, the audio settings page, the library browser and the keyboard map are wrapped in `TRANS()` / `NEEDS_TRANS()`. With no translation installed these return the English text. A Korean table was built and then removed at the owner's request; the menu bar still finds its menus by index.
  - UI size: `uiScale` (1-2) x touch mode's 1.25, as `Desktop::setGlobalScaleFactor`, applied at once.
  - Accessibility: `ValueControl` (every knob and fader) reports itself as a slider named by its label, with a 0..1 value a screen reader can read and set. Dialogs keep JUCE's focus order (reading order) for Tab / Shift+Tab.
- As built (P8-01), the look (Graphite, the owner's choice):
  - `ui/Theme.h` holds the colours as mutable inline roles. `theme::apply(Dark|Light)` sets them once in `Main::initialise`, after the settings are read and before any component exists. The UI's files hold `const juce::Colour&` references to the roles, never copies.
  - `ui/GraphiteLookAndFeel` (the app's default look-and-feel) gives JUCE's widgets the theme colours and Segoe UI, and draws an icon beside a button's label when the button carries one (`icons::setIcon`).
  - `ui/Icons.h`: the icon set as SVG path data on a 24-unit grid, parsed once.
  - Options > Theme saves `theme` (0 dark, 1 light). It applies at the next start, because the colours are read while components are built.
- As built (P8-08), updates:
  - `app/UpdateCheck` asks `api.github.com/repos/wacker23/devil-dj/releases/latest` (GitHub's releases API; drafts and pre-releases are never offered). `updates::evaluate` turns the reply into up to date / available / no releases / failed; only links under `https://github.com/wacker23/devil-dj/` are opened, and the installer is the asset named `*-setup.exe`.
  - `updates::Checker` runs one check on its own `std::thread` (8 s connection timeout) and posts the answer to the message thread; destroying it waits for the check and drops the answer. Nothing touches the audio thread.
  - Settings: `checkForUpdates` (on), `lastUpdateCheck` (Unix seconds; the automatic check runs 5 s after a start, once a day, not in unattended runs), `skippedUpdate`. `DEVILDJ_UPDATE_URL` overrides the address (a `file://` JSON for smoke tests).
  - The automatic check only leaves a status notice and Options > Download; Check for updates now answers in a dialog. Nothing is downloaded or installed by the app. The repository must stay public for the check to see releases.
- As built (P8-11), releases:
  - The version is `project(DevilDJ VERSION x.y.z)` + `DEVILDJ_PRERELEASE` (CMakeLists.txt), so the app reads `JUCE_APPLICATION_VERSION_STRING` = `x.y.z[-label]`. `tools/version.ps1` reads the same for the installer and the tag; see `docs/RELEASE.md`.
  - Release builds write `Devil-DJ.pdb` (kept per release in the symbols zip, not shipped).
  - The update check reads `/releases/latest` for a final build and `/releases?per_page=20` for a pre-release build (pre-releases included).
- As built (P8-10), crash reports:
  - `util/CrashHandler` (P0-10) still writes `devil-dj-crash-*.dmp` and a FATAL log line into the log folder. `app/CrashReport` finds the dumps written after `crashHandledUpTo` (a setting) at start, keeps the newest 5, and asks once per crash (`askCrashReports` turns the question off).
  - Send makes `Documents\Devil-DJ\Crash reports\devil-dj-crash-<time>.zip`: the dump, the log that names it (the crashed session's, with the user's folder and name scrubbed) and `report.txt`. It reveals the zip and opens `github.com/wacker23/devil-dj/issues/new` with a title and body (version, Windows edition, the zip's name only). Nothing is uploaded by the app; there are no secrets in it.
- As built (P8-03), performance:
  - Measuring:
    - `DEVILDJ_PROFILE_DIR` points the library, settings and backups at a test profile (`app/DataDir.h`).
    - The hidden `[makelibrary]` test writes a 20,000-track library into one.
    - `app/StartupTimer` logs each start-up stage from process creation to the first frame.
    - The soak test takes `--soak-tracks` with 4 files to play all four decks. It reports UI frame timing (`app/FrameMeter`, the VBlank intervals) and the paint time per component (`util/PaintProfiler`, `DEVILDJ_PAINT_TIMER` in each `paint()`).
    - `build/perf_run.ps1` runs it all on my instance (not committed: it names local folders).
  - WaveformView:
    - The bars are rendered into a strip three views wide at physical pixels, on a fixed column grid; each frame copies the visible window (pixel-snapped, so a plain blit) and veils the played half.
    - It re-renders when the view leaves the strip or the zoom, size, scale or waveform changes. The stems view still draws per column.
    - A stopped deck's view repaints at a sixth of the display rate.
- As built (P8-09), the user guide:
  - `docs/user-guide/*.md` is the source. `tools/make_user_guide.py` (no dependencies) writes the HTML pages into `build/installer/user-guide`, and the installer puts them in `{app}\user-guide` with a Start menu entry.
  - Options > User guide opens the installed `index.html`, or in a build from source the generated pages, else the Markdown.
  - `js/codebeat/tests/guide.test.js` runs every code block of the Code Beat tutorial on the real pattern engine.
- As built (P8-04), reliability:
  - Decoding (`engine/TrackDecoder`):
    - `decodeTrack` never throws (an allocation failure or a length error becomes an error result; it runs on the loader and analysis threads).
    - A declared length is held to what the file can hold: an uncompressed file's bytes, 50 frames per byte for compressed, 4 hours at most. The MP3 / AAC reserve is capped the same way.
    - A sample rate outside 1 kHz - 768 kHz, or more than 64 channels, is refused.
    - Decoded samples that aren't finite become silence, and values beyond ±16 are clamped, before resampling.
  - The library at start (`backup::recoverDamaged`):
    - SQLite's `quick_check` runs on the live file. A damaged one moves aside with its -wal / -shm, and the newest backup that passes the full integrity check takes its place. With none, the library starts empty.
    - A newer schema isn't damage. The owner gets a message box saying what happened.
    - Corruption found while running is not handled yet (SQLite returns errors; the next start checks).
  - The audio device (`AudioDeviceService`):
    - The owner's choice (device, type, rate, buffer, channels) is remembered from the setters and the saved state. JUCE's own fallback to the default device on removal is followed: the chosen rate is kept if the fallback can run it, and it says so through `onNotice` (the status line).
    - When the chosen device is listed again, the service switches back. Main doesn't save the device state while on a fallback.
    - Started without the chosen device, the same applies.
- As built (P8-02), the setup guide:
  - `app/OnboardingWizard` has five steps: Welcome, Sound, Music, Keys, Done.
    - Sound embeds the real `AudioSettingsComponent` (the same hooks as Options > Audio settings).
    - Music imports `userMusicDirectory`, or a chosen folder, through `MainComponent::importToLibrary`, and shows `librarySummary()`.
    - Keys shows a `KeymapOverlay` of the bindings in use and `starterKeys()`, the chords of the first keys from the live keymap, so a user keymap is described as it is.
  - Main shows it 0.6 s after start when `onboardingDone` isn't set and the library is empty; it sets the key either way, so it shows once. On a first run, the touchpad tip waits until it closes.
- As built (P8-06), the installer:
  - `installer/DevilDJ.iss` (Inno Setup 6) installs per user to `%LOCALAPPDATA%\Programs\Devil-DJ`. It ships the exe (static C++ runtime), the ONNX Runtime and DirectML DLLs, and `THIRD_PARTY_NOTICES.txt`; no models (the HTDemucs weights aren't cleared).
  - `.ddjbeat` is registered under HKCU\Software\Classes as `DevilDJ.BeatProject` ("exe" "%1"), and every key is removed on uninstall.
  - The app opens `.ddjbeat` files given on its command line, at start or handed to the running instance (`anotherInstanceStarted`), with `MainComponent::openBeatProject`. The replaced project is kept as Beats\Previous.ddjbeat.
  - The uninstaller asks (default No) whether to delete `%APPDATA%\Devil-DJ` (library, settings) and `%LOCALAPPDATA%\Devil-DJ` (logs, caches); a silent uninstall keeps them.
- As built (P7-09), Bridge:
  - `matcher/Bridge` is pure: `buildNeighbors` (top 50 by S per track, on up to 8 short-lived threads in the calling worker), `NeighborGraph` (in and out lists, best first), `storeNeighbors` / `loadNeighbors` (`track_neighbors`), and `findPaths` (the best 1-3 hop paths, MATCHER_SPEC §9.3).
  - MainComponent loads the graph on a worker after start and rebuilds it after analysis, building again if asked mid-build. It holds the graph as `shared_ptr<const NeighborGraph>`, swapped on the message thread, so a query never waits.
  - `app/BridgePanel` is the window: up to 3 paths with each hop's score, LOAD NEXT and SAVE AS PLAYLIST.
- As built (P7-08), Smart Sort:
  - `matcher/SmartSort` is pure: energy arcs, `buildProblem` (the n x n transition scores, on up to 8 short-lived threads in the calling worker), and `smartSort` (beam search, local search and iterated kicks within a time budget; MATCHER_SPEC §9.2).
  - `app/runSmartSort` loads a playlist on a worker with its own reader connection.
  - `app/SmartSortPanel` is the window: arc, keep first, SORT, the `FlowView` (energy vs arc, keys, transition bars, the weakest in red, drawing a custom arc), the weakest transitions, SAVE AS NEW PLAYLIST. Saving goes through the writer as a new playlist "<name> (Smart Sort)" next to the original.
- As built (P7-05), tempo sync is MIDI clock. Ableton Link is GPL or commercial, so it waits for D1.
  - `EngineState::blockEndMs` is when the last block ends, on the hi-res ms counter, stamped by the audio thread at the callback.
  - A 100 Hz message-thread timer feeds `app::MidiClockOut` each new state. The beat is heard at `blockEndMs` + the device's output latency + the owner's offset.
  - `MidiClockOut` keeps a smoothed beat-vs-time line, so callback jitter doesn't reach the ticks, and hands back the next 50 ms of messages with their times.
  - They go through `juce::MidiOutput::sendBlockOfMessages`, whose own sender thread times them to about 1 ms. No new thread of ours, nothing on the audio thread.
  - The tick count stays in phase with the master beat within a bar. After a jump, missing ticks go out at once or the next ones wait. Start goes out just before a downbeat's tick.
  - "Start / stop with the decks": Start when a playing deck leads the clock, Stop when it stops.
  - Follow mode:
    - `MidiService` passes clock / Start / Stop on (stamped as they arrive, only while following).
    - `MidiClockIn` averages two beats of ticks, smoothed over ~0.5 s, and sets the internal tempo with the clock source on Internal. The old source comes back 1 s after the clock stops.
    - Tempo only, no phase.
  - The clock output is a named device. It opens even without a controller (a virtual port), and is shared when it is also a controller's LED output.
- As built (P7-04), Edit mode:
  - `app/TrackEdit`: an edit is a list of pieces, each a range `[start, end)` of the source's samples, played one after another. Cut / copy / paste / delete / INTRO + / OUTRO + are pure functions on output positions. The UI snaps every position to the output's bar lines (source downbeats inside a piece, rounded with `llround(grid.sampleAt(beat))`, plus the piece starts), so cuts are on downbeats.
  - `renderEdit` copies the pieces bit for bit. A join that isn't contiguous in the source gets a 64-sample linear crossfade *after* the cut: the new piece starts exactly at the cut, and the old piece's continuation fades out under it. A cut end gets a 64-sample fade-out. So cut points never move and no click is left.
  - The palette is the track's phrases (P6-06) snapped to bars, or every 8 bars without phrases.
  - `app/EditModePanel` is the window, opened from the waveform's right-click menu or the deck action `EditMode`. It works on the deck's decoded buffer (shared, read-only), so the source file is never touched. RENDER writes a 24-bit WAV at the buffer's rate to Documents/Devil-DJ/Edits on a worker thread, then `importToLibrary` adds it and the analysis gives it its own grid.
- As built (P7-03), the microphone:
  - It is mixer channel `kMicChannel`, after the code deck, so `kMaxChannels` is now 8 and the global `ParamId`s moved up (they are never stored by number). It has the normal strip (trim, EQ, fader, CUE), is THRU on the crossfader and has no FX unit target.
  - `AudioEngine::process(inputs, numInputs, outputs, ...)` gets the device's inputs; the mic hears `inputs[0]`. `AudioDeviceService::setMicInput(device, channel)` opens exactly that input channel, so the device's first active input is the mic.
  - The input stays open while "Use a microphone" is on, because opening it restarts the device. The MIC button only flips `ParamId::MicOn`, with no glitch.
  - `renderMic` runs after every other channel. Talkover: a peak follower over -40 dBFS ducks everything on the master so far by `TalkoverDepth` (10 ms down, 400 ms up). Then the mic goes through `dsp::FeedbackReducer` and `mixChannel` onto the master, so the mix recording has it.
  - `dsp::FeedbackReducer` takes a 2048-point FFT every 1024 samples. A peak 30 dB over the spectrum's mean and 12 dB over the next peak, held within a bin for 12 spectra (~256 ms), gets a -12 dB notch at Q 24; found again, the notch deepens to -30 dB. It keeps up to 6 notches, listens to its own output, and doesn't allocate after `prepare`.
- As built (P7-02), MIDI Learn has three parts:
  - `app::MidiService` opens every MIDI input, and LED outputs only while a controller is connected (never a software synth). It looks again every 2 s, and hands notes and CCs to the message thread through a mutex-guarded queue and an `AsyncUpdater`; the audio thread is never involved.
  - `ui::MidiMap` holds the bindings: note / CC to a `CommandId`, or to a `MidiParamTarget`. A target is a `ParamId`, or a deck's tempo, which isn't a `ParamId`; it goes out as `SetTempo`. Knob values use the same 0..1 mappings as `MixerView`'s knobs. It also does learn mode, soft takeover (pickup within 3 steps or by crossing; a knob left alone for 0.3 s is overtaken by changes on screen), LED feedback (diffs at 15 Hz) and the JSON mapping files and presets.
  - `ui::MidiLearnEditor` is the window. The mapping is saved in the settings (`midiMapping`).
- Keys: `ui::PhysicalKeyHook` (a `WH_KEYBOARD` hook on the UI thread only) reads the hardware scan code of each key message before the IME or JUCE see it, and `ui::KeyboardController` maps scan code + modifiers to a `CommandId` per focus context (Main, Beat Maker, Code Beat; a focused text field takes all keys). JUCE also detaches the IME from windows whose focused component isn't a text input.
- Views never hold engine pointers; they read `EngineState` (latest) and send `EngineCommand`s.
- `juce::VBlankAttachment` drives waveform and meter repaints; other components repaint on change.
- Look and feel: `ui::DevilLookAndFeel` with design tokens (colours, radii, type scale) in one header so themes can switch.

## 10. Code Beat runtime

See `docs/CODEBEAT_SPEC.md`. Summary: the pattern library is JS (`js/codebeat/`) embedded as binary data, evaluated in quickjs-ng on the Code deck thread; C++ queries `pattern.queryArc(t0, t1)` and converts events to `ScheduledEvent`s.

## 11. Performance budgets (target laptop, 48 kHz, 256-sample buffer = 5.33 ms)

| Item | Budget |
| --- | --- |
| Audio callback, 2 decks key lock + 2 FX + sampler | ≤ 35 % of buffer time (p99) |
| Audio callback, 4 decks + stems on 2 | ≤ 60 % (p99) |
| UI frame (2 waveforms + meters) | ≤ 8 ms (p95) |
| Track load → playable (analyzed track, 6 min MP3) | ≤ 1.5 s |
| Analysis v1 per 5-min track (one worker) | ≤ 10 s |
| App start with 20k tracks | ≤ 3 s to usable UI |
| Track Matcher: score 5,000 candidates | ≤ 30 ms |
| Smart Sort: 300-track playlist | ≤ 2 s |
| RAM: 2 decks loaded (6-min tracks, float stereo) | ≈ 260 MB + UI |

## 12. Errors and diagnostics

- No exceptions cross thread boundaries; workers return `Result<T, Error>` (`util/Result.h`).
- User-facing errors (file can't decode, device lost) show as non-blocking toasts; details go to the log.
- Device loss: engine keeps state, UI shows "audio device lost", auto-reconnects when the device returns.
