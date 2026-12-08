# Devil-DJ — Default Keymap

Left hand plays Deck A, right hand plays Deck B. In 4-deck mode (Options > 4 decks, P7-01) each hand has a layer key - Shift+Tab flips the left hand between A and C, Shift+Enter the right hand between B and D, so A and D (or C and B) can be played at once; every deck key below then plays that hand's deck. A key held while its layer flips still lets go of the deck it pressed. Bindings use **physical key positions** (scan codes on a US-layout keyboard), so they work with any input language, including the Korean IME. Every binding can be changed in the keymap editor and exported as JSON.

Hold **Ctrl + /** to see the current map drawn on a keyboard (it works while the search box or another text field has the keyboard, too). A quick tap keeps it open until a click or a key; Options > Keyboard map opens it from the menu. **Options > Edit keymap...** (P3-20) changes it: pick an action, SET KEY, press the key (if another action had it, that one loses it and the editor says so); CLEAR, DEFAULT, the presets *Default* and *Laptop compact* (the F-key actions on Alt + the number row: F1 -> Alt+1 ... F10 -> Alt+0, Shift+F1 -> Alt+Shift+1 ...), IMPORT / EXPORT a keymap JSON, SAVE. To change keys before the keymap editor exists, put a `keymap.json` in `Documents\Devil-DJ\Keymaps` (Options > Open keymap folder creates the folder and a `keymap.example.json`), then Options > Reload keymap. Each entry moves one action to a new key, e.g. `{ "action": "deckA.Cue", "key": "C" }`; `"key": ""` removes a key. Action names are `deckA.` / `deckB.` + the deck action (Cue, Play, BendDown, KillLow, ...) or `global.` + the global action (CrossfaderCentre, Quantize, ...), as listed in `src/ui/Actions.h`.

Performance keys are active whenever no text field (search box, code editor, rename field) has focus. A unit test checks that the default map has no conflicts.

Implemented so far (P1-16): cue, play, pitch bend, tempo steps, filter sweep / reset, jump to start, EQ kills, key lock, headphone cue, load (Tab / Enter load the file selected in the browser to deck A / B, or open a file chooser if none is selected), browser Up / Down / Page Up / Page Down and Left (parent folder), crossfader glide / snap / centre, full screen (F11), debug overlay (F12), panic (Esc: releases holds and bends). Every other key below is already reserved for its action and does nothing until the feature exists.

## Decks

| Action | Deck A | Deck B |
| --- | --- | --- |
| Cue (CDJ-style; hold to preview) | Z | M |
| Play / pause | X | , |
| Sync on/off | C | . |
| Auto loop on/off (the size: 4 beats to start; halve / double change it when no loop plays) | V | / |
| Pads 1–4 (current pad mode) | Q W E R | U I O P |
| Pads 5–8 | A S D F | J K L ; |
| Pad alternate function (hot cue mode: delete) | Shift + pad | Shift + pad |
| Hot cues (P3-01): an empty pad sets one, a set pad jumps there (paused: plays while held); F1 switches A-H / I-P | pads | pads |
| Pad modes (P3-06): Beat Loop 1/4 1/2 1 2 / 4 8 16 32 beats (same pad again: exit); Beat Jump back / forward 1 2 / 4 8 beats (odd pads back); Key Shift 0 +1 +2 +3 / -4 -3 -2 -1 (Shift + pad: 0); Keyboard: hot cue A at those pitches; Slicer (P3-07): hold a pad to roll its slice, Shift + pad 1 / 2 / 3 = 8 / 16 / 32-beat domain; Pad FX (P3-12): each pad an effect preset (held, or latched), Shift + pad 1 / 2 = bank 1 / 2; Sampler (P3-13): the sampler's bank, Shift + pad 1-4 = bank 1-4; Sequence Call (P3-15, the mode menu - no F key): pad 1-8 plays the bank's sequence 1-8, the playing one again stops; Drum Swap (P6-05, the mode menu - no F key): pad 1-8 plays the deck's slot 1-8 in place of the drums stem from the next bar (the one playing again: the drums back; multi layers them), Shift + pad captures the drums from the bar into that slot, right-click a pad for capture length, a Beat Maker pattern, clear, single / multi | pads | pads |
| Pitch bend − / + (hold) | 1 / 2 | 7 / 8 |
| Loop halve / double (looping: the loop; else the auto-loop size, 1/64 ... 512 beats) | 3 / 4 | 9 / 0 |
| Loop in / loop out (manual loop) | Ctrl+X / Ctrl+C | Ctrl+, / Ctrl+. |
| Beat jump back / forward (current jump size) | 5 / 6 | - / = |
| Fine jump back / forward 5 ms (repeats while held) | Ctrl+5 / Ctrl+6 | Ctrl+- / Ctrl+= |
| Beat jump size larger / smaller (1/8 ... 128 beats; also the size button on the deck) | Shift+6 / Ctrl+Shift+6 | Shift+= / Ctrl+Shift+= |
| Tempo − / + 0.1 % (repeats while held) | Shift+1 / Shift+2 | Shift+7 / Shift+8 |
| Filter sweep to low-pass / high-pass (hold) | Shift+3 / Shift+4 | Shift+9 / Shift+0 |
| Filter reset | Shift+5 | Shift+- |
| Jump to track start | Shift+Z | Shift+M |
| Reverse (hold; the REV button on the deck toggles it) | Shift+X | Shift+, |
| Smart cues (P6-07): an empty hot cue pad showing "? DROP" (and a dashed flag on the waveform) is a suggestion - the pad takes it as a hot cue, Shift + pad rejects it; right-click a pad: take all / reject all | pads | pads |
| Capture the loop (or slicer range) to the sampler (P3-14; no default key - keymap.json `deckA.CaptureToSampler`; also the loop menu and the pad mode menu) | - | - |
| Release FX (P3-11): echo out / brake / spin back / filter sweep, held (no default keys - keymap.json: `deckA.ReleaseEchoOut`, `ReleaseBrake`, `ReleaseSpinBack`, `ReleaseSweep`; the FX panel has buttons) | - | - |
| Vinyl brake / spin-back (stop a playing deck; times and whether PAUSE brakes: Decks > Pause / stop) | Ctrl+Shift+D / Ctrl+Shift+F | Ctrl+Shift+L / Ctrl+Shift+; |
| Key Sync (transpose to the master's key; turns key lock on) | Shift+C | Shift+. |
| Key shift -1 / +1 semitone (turns key lock on) | Ctrl+1 / Ctrl+2 | Ctrl+7 / Ctrl+8 |
| Memory cue: store one at the playhead (the MEM button lists them) | Ctrl+Z | Ctrl+M |
| Call the previous / next memory cue (it becomes the CUE point) | Ctrl+3 / Ctrl+4 | Ctrl+9 / Ctrl+0 |
| Reloop / loop exit (looping: exit; else the last loop again from its start) | Shift+V | Shift+/ |
| Low / mid / high EQ kill (toggle) | Ctrl+A / Ctrl+S / Ctrl+D | Ctrl+J / Ctrl+K / Ctrl+L |
| Slip mode | Ctrl+Q | Ctrl+U |
| Key lock | Ctrl+W | Ctrl+I |
| Headphone cue (CUE button) | Ctrl+E | Ctrl+O |
| Make master deck | Ctrl+R | Ctrl+P |
| Stems (P6-04): mute drums / bass / other / vocals | Alt+Q / Alt+W / Alt+E / Alt+R | Alt+U / Alt+I / Alt+O / Alt+P |
| Stems: solo drums / bass / other / vocals | Alt+Shift+Q / W / E / R | Alt+Shift+U / I / O / P |
| Stems: FX send on / off (off: the stem skips the deck's effects) | Alt+A / Alt+S / Alt+D / Alt+F | Alt+J / Alt+K / Alt+L / Alt+; |
| Stems: all back to normal | Alt+Z | Alt+M |
| Vocal fade (P8-12): the vocal out over the VOCAL fader's bars, or back in | Alt+V | Alt+/ |
| Vocal fade length: 1 / 2 / 4 / 8 bars | Alt+Shift+V | Alt+Shift+/ |
| Mix points (P6-08): MIX IN / MIX OUT at the bar nearest the playhead (Automix and Auto use them; also right-click the waveform) | Alt+X / Alt+C | Alt+, / Alt+. |
| Mix points: clear MIX IN / MIX OUT | Alt+Shift+X / Alt+Shift+C | Alt+Shift+, / Alt+Shift+. |

## Mixer, FX and global

| Action | Key |
| --- | --- |
| Crossfader left / right (hold to glide) | G / H |
| Crossfader snap fully left / right | Shift+G / Shift+H |
| Crossfader to centre | B |
| Auto-transition from playing deck to the other (T again also cancels; length and style: Mixer > Auto-transition) / cancel | T / Shift+T |
| Load highlighted Next Track suggestion into the idle deck (P3-19: the top one until the panel shows them, P3-24) | N |
| Move highlight down the suggestion list | Shift+N |
| Preview highlighted suggestion in headphones (hold) | Ctrl+N |
| Cycle intent: hold → up → down → switch | Ctrl+Shift+N |
| Rate the last transition 👍 / 👎 (teaches the Track Matcher; P6-11: logged with the choice; also the check / cross buttons in the Next Track panel) | ' / Shift+' |
| Quantize on/off (resolution: Options > Quantize) | ` (backquote) |
| Pad mode: Hot Cue / Beat Loop / Beat Jump / Slicer (both decks; F1 again in Hot Cue: pads A-H / I-P; each deck's mode button picks its own) | F1 / F2 / F3 / F4 |
| Pad mode: Key Shift / Keyboard / Pad FX / Sampler | Shift+F1 / Shift+F2 / Shift+F3 / Shift+F4 |
| FX1 on/off (the slots with an effect) / slot 1's next effect | F5 / F6 |
| FX2 on/off / next effect | F7 / F8 |
| Cycle FX1 / FX2 target (deck A, deck B, master; the sampler, Beat Maker and code deck join when they exist) | Shift+F5 / Shift+F7 |
| Record start/stop (the REC tab beside FX / SAMPLER) | F9 |
| Automix on/off (the AUTOMIX tab: QUEUE the browser's selected tracks first) | F10 |
| Full screen | F11 |
| Debug overlay (CPU, xruns, late events) | F12 |
| Panic: release all loops, rolls, holds and FX | Esc |
| Show keymap overlay (hold; a quick tap keeps it open) | Ctrl+/ |

Space is deliberately unbound in performance view to avoid accidental stops; it plays/stops the Beat Maker when that panel has focus.

## Beatgrid (P2-14)

| Action | Deck A | Deck B |
| --- | --- | --- |
| Set downbeat here (the nearest beat moves to the playhead and becomes beat 1) | Ctrl+Shift+Z | Ctrl+Shift+M |
| Grid 1 ms earlier / later (hold to repeat) | Ctrl+Shift+A / S | Ctrl+Shift+J / K |
| Downbeat one beat earlier / later | Ctrl+Shift+Q / W | Ctrl+Shift+U / I |
| BPM x2 / /2 | Ctrl+Shift+E / R | Ctrl+Shift+O / P |
| Tap tempo (4 taps or more, in time with the track) | Ctrl+Shift+X | Ctrl+Shift+, |
| Metronome on / off (clicks on the beats, in the headphones) | Ctrl+Shift+C | Ctrl+Shift+. |
| Lock / unlock the grid (analysis leaves a locked grid alone) | Ctrl+Shift+V | Ctrl+Shift+/ |

The same tools are on each deck's GRID button (and TAP); editing a grid locks it.

## Browser

| Action | Key |
| --- | --- |
| Move selection | Up / Down, Page Up / Page Down |
| Collapse / expand tree node | Left / Right |
| Focus search box | Ctrl+F (Enter or Esc returns to performance keys) |
| Bigger browser (over the waveforms) / back | Ctrl+B |
| Remove selected tracks from the shown playlist | Delete |
| Select several tracks | Ctrl+click / Shift+click |
| Load selected track to the left / right hand's deck (A / B; C / D on the 4-deck layers) | Tab / Enter |
| 4-deck mode (P7-01): the left hand plays deck A / C, the right hand B / D - the deck the keys play has a red outline | Shift+Tab / Shift+Enter |
| Rate selected track(s) 1–5 / clear | Ctrl+Shift+1…5 / Ctrl+Shift+0 (or click a star; the same star again clears) |
| Preview selected track in headphones (hold) | Ctrl+Space |
| Switch bottom panel: Browser → Beat Maker → MIX (transition editor) → CODE (code deck) | Ctrl+Tab |

## Beat Maker (when its panel has focus)

| Action | Key |
| --- | --- |
| Start / stop (quantized to the bar) | Space |
| Move step cursor | Arrow keys |
| Toggle step | Enter |
| Velocity − / + on cursor step | Shift+Down / Shift+Up |
| Select drum track 1–8 | 1–8 |
| Select pattern A–H | Ctrl+1…8 |
| Copy / paste / clear steps | Ctrl+C / Ctrl+V / Delete |
| Undo / redo | Ctrl+Z / Ctrl+Y |
| Step probability − / + (10 %) | Alt+Down / Alt+Up |
| Step micro-timing earlier / later (10 %) | Alt+Left / Alt+Right |
| Step ratchet 1 → 2 → 3 → 4 | R |
| Step editor (probability, micro-timing, ratchet; also right-click a step) | Shift+Enter |
| Mute / solo the cursor track | M / S |
| Previous / next sound on the cursor track | Shift+Left / Shift+Right |
| Pattern length 16 → 32 → 64 | L |
| Previous / next page of 16 steps | Page Up / Page Down |
| Swing − / + (5 %) | - / = |

| Drums / synth view | Tab |
| Song mode on / off (play the song list) | B |
| Add the pattern shown to the song / remove the song's last pattern | Shift+B / Alt+B |
| Pattern switch while playing: on the next bar / at the playing pattern's end | E |
| Record hits on / off (then 1–8 play drum tracks 1–8 into the nearest step) | Ctrl+R |
| Export menu (pattern / song to WAV, the sampler, the library) | Ctrl+E |
| A sample file on the cursor's drum track (or drop WAVs on a row) | Ctrl+O |

In the synth view (piano roll) the same keys mean: arrows move the cursor (by the snap / a semitone, or a scale step with snap to scale on), Enter adds or removes the note (or chord) at the cursor, Shift+Up / Down its velocity, Alt+Left / Right shorter / longer, Shift+Left / Right the track's sound, 1–4 the synth track, Ctrl+C / V copy and paste the track's notes, Delete clears them. Also:

| Action (synth view) | Key |
| --- | --- |
| Move the note under the cursor | Ctrl+arrows |
| Quantize the track's notes | Q |
| Chord stamp (note, maj, min, 7, maj7, min7, sus2, sus4) | C |
| Scale / snap to scale | K / Shift+K |
| Snap 1/4 … 1/32, then triplets | G |
| Arpeggiator on / rate / mode / octaves | A / Shift+A / Alt+A / Ctrl+A |

Mouse (drums): click a step to toggle it, drag along a row to paint, Alt-drag on a step for its velocity, drag in the velocity lane under the grid, right-click a step for its editor. Mouse (synth): click to draw a note or chord (drag on to draw it longer), drag a note to move it, drag its right edge to resize, right-click to delete, drag in the velocity lane, the wheel scrolls the rows.

## Transition editor (the MIX panel: Ctrl+Tab to it)

| Action | Key |
| --- | --- |
| Lane: volume / low / mid / high / filter / FX | 1 / 2 / 3 / 4 / 5 / 6 |
| The outgoing / incoming deck's lanes | Tab |
| Cursor a beat / a bar | Left / Right, Shift+Left / Shift+Right |
| Previous / next point | Ctrl+Left / Ctrl+Right |
| Point value up / down (adds a point at the cursor if there is none; an EQ below its range = kill) | Up / Down |
| Add / delete the point at the cursor | Enter / Delete |
| Point shape (linear, ease in, ease out, S-curve, hold) | S |
| Length (1, 2, 4, 8, 12, 16, 24, 32 bars; the curves stretch) | L |
| Next / previous preset | P / Shift+P |
| Auto (plan it from the tracks) | A |
| Incoming track a beat earlier / later | , / . |
| Start a bar earlier / later | Shift+, / Shift+. |
| Preview from 2 bars before | Space |
| Save as a preset | Ctrl+S |
| The FX lane's effect (none, echo, ping pong, reverb, spiral, filter LFO, flanger, phaser, bit crush) | F |
| The effect's time (1/4 … 4 beats) | Shift+F |
| Loop out (none, 1, 2, 4 bars) | O |

Mouse: click a lane point and drag it (quarter beats; Alt: free), click elsewhere to add one, right-click to delete, double-click for its shape, Shift-drag a track to move it against the other. The T key plays the transition shown here while it is for the two tracks on the decks.

## Code Beat (when the editor has focus)

| Action | Key |
| --- | --- |
| Evaluate (swap at next cycle) | Ctrl+Enter |
| Evaluate immediately | Ctrl+Shift+Enter |
| Hush (silence code deck) | Ctrl+. |
| Toggle console panel | Ctrl+` |
| Next / previous buffer | Ctrl+PageDown / Ctrl+PageUp |
| Leave the editor (next bottom panel) | Ctrl+Tab |
| Autocomplete (names; sounds inside strings) | Ctrl+Space |
| Help for a name | hover the mouse over it |
| Starter patterns | the EXAMPLES button (a new tab) |
| Render to a WAV file / a sampler loop | the RENDER button |

## Mouse, trackpad and touch

| Gesture | Effect |
| --- | --- |
| Drag on zoomed waveform | Scratch (playing) or scrub (paused); release resumes |
| Scroll on zoomed waveform | Fine nudge |
| Ctrl + scroll on waveform | Zoom |
| Right-click on zoomed waveform | Phrases (P6-06): a phrase starts at this bar / move the nearest phrase line here / remove it / back to the analysis's phrases; mix points (P6-08): MIX IN / MIX OUT at this bar, clear them |
| Click on overview waveform | Seek (quantized if quantize is on) |
| Drag knob / fader vertically | Change value; Alt = fine |
| Scroll over knob / fader | Change value |
| Double-click knob / fader | Reset to default |
| Right-click any control | MIDI Learn / bind key / reset |
| Two-finger touch on two faders | Both move independently (multi-touch) |

Zoomed waveform gestures: grab-and-move (dragging left pushes the track forward, so the waveform follows the hand); one wheel notch nudges 5 ms; Ctrl + wheel zooms between 2 and 32 s visible.

## UI size and keyboard focus (P8-05)

| Action | Default |
| --- | --- |
| UI size 100-200 % (applies at once; touch mode adds 25 %) | Options > UI size |
| Theme: dark (Graphite) or light (applies at the next start) | Options > Theme |
| Report a problem (a zip of the crash file and the log, and a GitHub issue) | Options > Report a problem... |
| Check for updates now / daily check on or off / download a found update | Options > Check for updates now, Check for updates automatically, Download Devil-DJ x.y.z |
| Move between controls in a window (settings, setup guide, MIDI Learn ...) | Tab / Shift+Tab, Space or Enter to press (in the performance view Tab loads deck A instead) |

## Setup guide (P8-02) and user guide (P8-09)

| Action | Default |
| --- | --- |
| The first-run setup guide again | Options > Setup guide |
| The user guide (in the web browser) | Options > User guide, or Start menu > Devil-DJ user guide |
| Next / back / skip | NEXT, BACK, SKIP SETUP (Esc closes it) |

## Bridge (P7-09)

| Action | Default |
| --- | --- |
| Get me to a track | right-click it in the browser > Get me to this track (from the deck leading the clock, else a playing / loaded deck) |
| The path's next track onto the idle deck | LOAD NEXT in the Bridge window |
| Keep a path | SAVE AS PLAYLIST |

## Smart Sort (P7-08)

| Action | Default |
| --- | --- |
| Smart Sort a playlist | right-click the playlist in the tree > Smart Sort |
| Draw your own energy arc | click / drag on the flow view (touch works too) |
| Sort / save | SORT, then SAVE AS NEW PLAYLIST (the original isn't changed) |

## MIDI clock (P7-05)

| Action | Default |
| --- | --- |
| MIDI clock settings | Options > MIDI clock |
| MIDI clock: Start at the next downbeat | START in the MIDI clock window (no key by default) |
| MIDI clock: Stop | STOP in the MIDI clock window (no key by default) |

## Edit mode (P7-04)

| Action | Default |
| --- | --- |
| Open Edit mode for a deck's track | right-click its waveform > Edit mode (no key by default - bind "Edit mode" in Edit keymap or MIDI Learn) |
| Select bars / set the cursor | drag / click on the timeline (snaps to bar lines) |
| Move the cursor one bar / grow the selection | Left / Right, Shift+Left / Shift+Right |
| Cut / copy / paste | Ctrl+X / Ctrl+C / Ctrl+V (paste replaces the selection) |
| Delete the selection | Delete or Backspace |
| Undo / redo | Ctrl+Z / Ctrl+Y (or Ctrl+Shift+Z) |
| Repeat the intro / outro | INTRO + / OUTRO + (by the bars chosen next to them) |
| A section of the track at the cursor | click it in the palette |

## Microphone (P7-03)

| Action | Default |
| --- | --- |
| Microphone on / off | the MIC button in the mixer (no key by default - bind one in Edit keymap or MIDI Learn) |
| Talkover on / off | the TALK button in the mixer (no key by default) |
| Microphone settings | Options > Microphone, or right-click MIC / TALK |

## MIDI controllers (P7-02)

Any action in this file, and every knob and fader on screen, can be played from a MIDI controller: **Options > MIDI Learn**. Pick a row, press **LEARN**, then press the pad or move the knob.
- **Pads and buttons:** a pad (note) or a button (CC) presses the action and lets go of it, the same as a key.
- **Knobs and faders** (CC) move the parameter the way its knob on screen does.
- **Soft takeover** (on by default): a knob only takes over once it reaches the value on screen, so the sound never jumps after a mouse or keyboard change.
- **LEDs:** lit buttons (Play, Cue, Sync, Key lock, Slip, Reverse, Master, loops, headphone CUE and Hot Cue pads) light up on the controller.
- **Presets:** two generic layouts, "2 decks on MIDI channels 1 / 2" and "pad controller (8 pads + 8 knobs)". Mappings can be saved and loaded as `.ddjmidi` files.

## "Laptop compact" preset

For laptops where F-keys need Fn: pad modes move to Ctrl+Shift+Q/W/E/R (Hot Cue, Beat Loop, Beat Jump, Slicer) and FX on/off to Ctrl+Shift+A/S; everything else is unchanged.
