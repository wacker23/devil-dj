# Devil-DJ — full manual test (end of Phase 6)

A step-by-step test of everything built in Phases 0–6, for the owner to run on their own laptop. Each step says what to do and what should happen. Work top to bottom: later parts reuse what earlier parts set up.

**How to record results.** Keep a copy of the results form at the end (or a text file). For every step write **P** (pass), **F** (fail) or **S** (skipped), and for a fail one line on what happened instead. You don't need to explain passes. Send me the fails: I fix them task by task.

**When something goes wrong.** Note the step number and the time, then keep going if you can. F12 shows live numbers (CPU, xruns). The app writes a log and, if it crashes, a crash dump to `%LOCALAPPDATA%\Devil-DJ\logs` (see "Logs" below): tell me the step and I'll ask for the file.

**Time needed.** Parts A–G: about 4–5 hours (can be split over several days). Part H (logged sets): two real sets of 45 minutes or more, on different days. Part I: 15 minutes.

---

## Before you start

- [ ] **0.1** Build the latest version: in the repo folder run
  `cmake --build --preset windows-x64-release` (and `windows-x64-debug` if you use the Debug app).
  The app: `.\build\windows-x64\src\app\DevilDJ_artefacts\Release\Devil-DJ.exe`.
- [ ] **0.2** Have ready: your headphones (and, for one test, a second audio device such as a USB headset); the music folder `C:\Users\sophi\Music\DJ_collection`; a short M3U playlist file if you have one; an XML library export from other DJ software if you have one; 30 minutes of quiet for the listening tests.
- [ ] **0.3** Back up your library first: start the app, Options > **Back up library now...**, note where it saved. (Part B tests restore; this is your safety copy.)
- [ ] **0.4** The stem model is in `Documents\Devil-DJ\Models\htdemucs_core.onnx` (I copied it there in P6-03). Check the file is there (about 174 MB).
- [ ] **0.5** If you use the laptop's touchpad: Windows mutes it for a moment after every key press, so it seems dead while you play pads from the keyboard. At start the app says so ("Touchpad and keyboard pads"); set Windows Settings > Bluetooth & devices > Touchpad > Taps > **Touchpad sensitivity: Most sensitive** (or use a USB mouse). Then check: hold a pad key and move / tap the touchpad at the same time - both work. The tip is also under Options > **Touchpad and keyboard pads together...**

## Part A — Start-up and settings (Phases 0–1)

- [ ] **A1** Start the app. *Expect:* the window opens within a few seconds; menus Decks, Mixer, Options; two decks, the mixer, two waveforms, the browser.
- [ ] **A2** Resize and move the window, close the app, start it again. *Expect:* same size and place.
- [ ] **A3** Options > **Audio settings...**: pick your laptop's output, 48 kHz, buffer 256. *Expect:* no error; the status overlay (F12) shows the device, the buffer and a low CPU load.
- [ ] **A4** Debug menu (if shown) > **Test tone 440 Hz on/off**. *Expect:* a clean steady tone; off again.
- [ ] **A5** F12 (status overlay) open for a minute with nothing playing. *Expect:* xruns stay 0.
- [ ] **A6** Hold **Ctrl+/**. *Expect:* the keymap drawn on a keyboard; release hides it. Tap Ctrl+/ quickly: it stays open until you click or press a key. Options > **Keyboard map** opens it too.

## Part B — Library and analysis (Phase 2)

- [ ] **B1** Decks > **Add music folder to the library...** > `DJ_collection`. *Expect:* the tracks appear in the browser (about 100); the activity line shows "Analyzing n of …" and counts up.
- [ ] **B2** Wait for analysis to finish (a few minutes; you can go on with B3–B9 meanwhile). *Expect:* BPM, key and duration filled for every track; the activity line clears.
- [ ] **B3** Search: Ctrl+F, type part of an artist name, Enter. *Expect:* the list filters as you type; Enter/Esc gives the keys back to the decks.
- [ ] **B4** Click column headers (BPM, Key, Rating). *Expect:* the list sorts; again reverses.
- [ ] **B5** Make a playlist (right-click a track > Add to playlist > New playlist with these tracks...), add 5 tracks, drag one to reorder, Delete removes one from the playlist (not from the library).
- [ ] **B6** Make a smart playlist (in the playlist tree: new smart playlist) for "BPM between 120 and 128". *Expect:* the matching tracks, updated when ratings or tags change.
- [ ] **B7** Rate 3 tracks (Ctrl+Shift+1…5, or click the stars), give one a colour and a tag (right-click > Colour / Tags). *Expect:* shown in the list; survive a restart.
- [ ] **B8** Decks > **Import playlist (M3U / M3U8)...** (if you have one). *Expect:* a playlist with the tracks that are in your library; a count of missing ones.
- [ ] **B9** Decks > **Import library from other software (XML)...** (if you have an export). *Expect:* playlists, cues and grids imported for tracks found on disk; a summary.
- [ ] **B10** Rename one file in Explorer while the app is closed, start it, Decks > **Check for missing files**. *Expect:* it shows under "Missing files" in red. Decks > **Relocate missing files...**, pick its folder. *Expect:* found again (matched by name and size). Rename it back afterwards if you like.
- [ ] **B11** Options > **Restore library from a backup...** with the backup from 0.3. *Expect:* asks, restarts, the library as it was at 0.3 (then redo B5–B7 only if you need them later; nothing else depends on them).
- [ ] **B12** Close and start the app. *Expect:* starts in a few seconds with the whole library; nothing re-analyzed.

## Part C — Decks and mixer (Phases 1–2)

Load with **Tab** (deck A) / **Enter** (deck B) from the browser, or drag a track onto a deck.

- [ ] **C1** Load a track on A. *Expect:* title, artist, BPM, key, the overview waveform and the big waveform; ready in about a second.
- [ ] **C2** X play / pause; Z cue (paused at the cue point; hold Z to preview, release returns). *Expect:* no clicks on start/stop.
- [ ] **C3** Tempo: drag the tempo slider; Shift+1 / Shift+2 (0.1 % steps); 1 / 2 pitch bend while held. Decks > Tempo range (6 / 10 / 16 / 50 %). *Expect:* the BPM shown follows; bend returns when released.
- [ ] **C4** Key lock (Ctrl+W or the KEY LOCK button) at +8 % tempo. *Expect:* the pitch stays the same; off: it rises with the tempo.
- [ ] **C5** Drag the big waveform while playing (scratch), and paused (scrub); mouse wheel on it (nudge); Ctrl+wheel (zoom). *Expect:* the sound follows the hand without stutter; release resumes.
- [ ] **C6** Mixer: TRIM, HI / MID / LOW, FILTER, the channel fader. Ctrl+A / S / D kill low / mid / high. Mixer > **Isolator EQ** and back. *Expect:* each does what it says, no clicks.
- [ ] **C7** Load B, play both. Crossfader with G / H (hold glides), B centre; Mixer > Crossfader curve: Smooth / Linear / Cut. *Expect:* smooth handover; Cut switches sharply.
- [ ] **C8** Headphones: CUE on deck B (Ctrl+O), CUE/MST knob, PHONES level. Options > Audio settings: an output layout that routes the cue (split, or a second device). *Expect:* deck B in the headphones only, the master in the speakers.
- [ ] **C9** With a second audio device: Options > Audio settings > the separate headphone device. *Expect:* cue on the second device in sync, no crackle for 5 minutes.
- [ ] **C10** Sync: C on deck B while A plays. *Expect:* B's tempo matches A, beats line up, and stay lined up for a minute. Ctrl+R / Ctrl+P makes a deck the master.
- [ ] **C11** Quantize (` key) on; beat jump 5 / 6 (A) and - / = (B); jump size Shift+6. *Expect:* jumps land on the beat, still in sync.
- [ ] **C12** Key Sync (Shift+C) on deck A. *Expect:* A transposes to B's key (key lock turns on); Ctrl+1 / Ctrl+2 move a semitone.
- [ ] **C13** Beatgrid: on a track whose grid looks off, GRID button tools (downbeat here, earlier / later, ×2 / ÷2) or the Ctrl+Shift keys; tap tempo (Ctrl+Shift+X, 4+ taps); metronome (Ctrl+Shift+C). *Expect:* the beat lines move, the grid locks (analysis leaves it alone), the metronome clicks on the beats in the headphones.
- [ ] **C14** Options > Auto Gain on. Load a quiet track and a loud one. *Expect:* similar loudness (the trim was set on load).
- [ ] **C15** Esc (panic) while holding a bend and a loop. *Expect:* everything released.

## Part D — Performance tools (Phase 3)

- [ ] **D1** Hot cues (F1, pads Q W E R / A S D F for deck A): an empty pad sets a cue at the playhead; the pad jumps there; Shift+pad deletes; right-click a pad: colour, name, sort. F1 again: pads I–P. *Expect:* cues kept after reloading the track and after a restart.
- [ ] **D2** Memory cues: Ctrl+Z stores one; Ctrl+3 / Ctrl+4 call previous / next; the MEM button lists them. *Expect:* the CUE point moves there.
- [ ] **D3** Loops: V auto loop (4 beats), 3 / 4 halve / double, Ctrl+X / Ctrl+C loop in / out, Shift+V reloop / exit. *Expect:* seamless loops on the beat.
- [ ] **D4** Slip (Ctrl+Q), then loop for a few bars and exit; scratch and release. *Expect:* playback continues where the track would have been.
- [ ] **D5** Reverse (hold Shift+X, or REV); brake Ctrl+Shift+D; spin-back Ctrl+Shift+F. *Expect:* each sounds right and ends paused (brake / spin-back).
- [ ] **D6** Pad modes: F2 Beat Loop, F3 Beat Jump, F4 Slicer (hold a pad: the slice rolls; let go: back in time), Shift+F1 Key Shift, Shift+F2 Keyboard. *Expect:* each as described in KEYMAP.md.
- [ ] **D7** FX panel (FX tab, left of the effects): FX1 on deck A, pick an effect, F5 on/off, F6 next effect, WET and the beat length; Shift+F5 cycles the target. Try 4 different effects. *Expect:* in time with the beat, tails ring out after off.
- [ ] **D8** Color FX: the FILTER button in the middle of the mixer picks what the channels' FILTER knobs do; pick another effect, turn a FILTER knob. *Expect:* that effect instead of the filter; back to FILTER gives the filter again.
- [ ] **D9** Release FX: in the FX panel, hold ECHO OUT / BRAKE / SPIN / SWEEP. *Expect:* the effect takes the track out; let go ends it.
- [ ] **D10** Pad FX (Shift+F3): hold pads. *Expect:* each pad's effect while held; right-click a pad to edit its preset.
- [ ] **D11** Sampler (SAMPLER tab): load a sample into a slot, play it (Shift+F4 pad mode, or the panel), ONE / LOOP / GATE, SYNC. *Expect:* plays in time when synced.
- [ ] **D12** Capture: in a loop, capture it to the sampler (loop "..." menu). *Expect:* a new sampler slot loops in time.
- [ ] **D13** Sequencer: SAMPLER tab > REC, play sampler pads over a bar, SEQ plays it back; Sequence Call pad mode (pad mode menu). *Expect:* the pattern repeats in time.
- [ ] **D14** Recording (REC tab, F9): record 2 minutes of mixing, stop. *Expect:* a WAV (or the chosen format) in the folder the panel shows; plays back without gaps.
- [ ] **D15** Auto-transition: A plays, B loaded; T. *Expect:* B comes in on a phrase line, synced; the crossfader and EQ move by themselves; T again (or Shift+T) cancels. Mixer > Auto-transition (T) sets length and style.
- [ ] **D16** Automix (AUTOMIX tab, F10): select 5 tracks in the browser, QUEUE, AUTOMIX on. *Expect:* plays them one into the next, unattended, every transition on the beat. Try REPEAT, RANDOM, and SMART (it picks the best next track each time).
- [ ] **D17** Next Track panel (Options > Layout > Next Track panel): with A playing, suggestions with reasons. N loads the highlighted one on the idle deck; Shift+N moves down; hold Ctrl+N previews in the headphones; Ctrl+Shift+N cycles the intent; the preset and scope boxes. *Expect:* sensible suggestions with reason chips; the list changes with the intent.
- [ ] **D18** Options > Touch mode. *Expect:* everything larger; fingers (if you have a touch screen) work on pads and faders, two faders at once.
- [ ] **D19** Options > Layout: waveforms across / upright; Ctrl+B enlarged browser. *Expect:* the layout changes and is kept after a restart.
- [ ] **D20** Options > **Edit keymap...**: move one action to another key, SAVE, use it; DEFAULT puts it back. *Expect:* the new key works at once.

## Part E — Beat Maker, transitions, Spotify (Phase 4)

Ctrl+Tab switches the bottom panel: Browser → Beat Maker → MIX → CODE.

- [ ] **E1** Beat Maker: click steps for kick, snare, hats (8 drum tracks); Space starts / stops on the bar. *Expect:* plays locked to the master tempo.
- [ ] **E2** Change sounds (Shift+Left / Right), velocity (Shift+Up / Down), probability and micro-timing (Alt+arrows), ratchet (R), swing (- / =), mute / solo (M / S).
- [ ] **E3** Tab to the synth view: draw a bassline in the piano roll (click to add, drag to move / resize), chord stamp (C), scale (K), arpeggiator (A).
- [ ] **E4** Ctrl+Z / Ctrl+Y undo / redo several edits.
- [ ] **E5** Patterns A–H (Ctrl+1…8): make B different from A; switch while playing (on the next bar); song mode (B) with A A B A.
- [ ] **E6** The Beat Maker's mixer channel: fader, EQ, CUE, FX target (Shift+F5 to Beat Maker). *Expect:* like a deck channel.
- [ ] **E7** Live record (Ctrl+R in the Beat Maker), play drum pads 1–8. *Expect:* hits land on the nearest steps.
- [ ] **E8** Export (Ctrl+E): pattern to WAV, pattern to the sampler (a loop), song to the library. *Expect:* files in `Documents\Devil-DJ\Beats\Renders`; the sampler slot loops in time; the library track gets analyzed.
- [ ] **E9** User samples: Ctrl+O on a drum track (or drop a WAV on a row). *Expect:* the sample plays on that track.
- [ ] **E10** Transition editor (MIX panel) with A playing and B loaded: A (Auto) plans it; edit a lane point (arrows), change a shape (S), length (L), preset (P); Space previews; Ctrl+S saves it as a preset. Then T plays it. *Expect:* the transition follows the curves; the FX lane's effect (F) and loop out (O) work.
- [ ] **E11** Saved transitions in Automix: save a transition for a pair, queue that pair in Automix. *Expect:* Automix plays your saved one, starting where you placed it. (Regression check for a bug fixed in P6-08: it must start at the planned bar, not 32 beats before the end.)
- [ ] **E12** Spotify (Options > Spotify): sign in, Import playlists. *Expect:* your Spotify playlist as a Devil-DJ playlist made of your own files that match; a list of unmatched titles. (No Spotify audio is ever played.)
- [ ] **E13** **Phase 4 gate:** build an 8-track beat with a bassline, play it under a synced track, switch patterns on the bar, render it to a sampler slot.

## Part F — Code Beat (Phase 5)

- [ ] **F1** CODE panel (Ctrl+Tab): EXAMPLES > open a starter; Ctrl+Enter evaluates. *Expect:* plays in time with the master; the code being heard lights up.
- [ ] **F2** Change a number, Ctrl+Enter. *Expect:* the change comes in on the next cycle without a gap. Ctrl+Shift+Enter: at once.
- [ ] **F3** Type a mistake (delete a bracket), Ctrl+Enter. *Expect:* the music keeps playing the last good pattern; the error is marked in the line.
- [ ] **F4** Ctrl+Space in a name and inside `s("...")`. *Expect:* completions (names; sound names in strings). Hover a name: help with an example.
- [ ] **F5** Ctrl+. (hush). *Expect:* silence, the editor stays.
- [ ] **F6** Tabs: make a second buffer, close the app, start it. *Expect:* both buffers back (saved in `Documents\Devil-DJ\Code`).
- [ ] **F7** RENDER: to a WAV (4 / 8 cycles) and to a sampler loop. *Expect:* the file / loop sounds like what played.
- [ ] **F8** The code deck's channel: fader, EQ, crossfader, FX target CodeDeck.
- [ ] **F9** **Beta gate (your part):** live-code a 4-layer pattern locked to deck A's grid and key; crossfade from the track to the code deck and back; introduce a syntax error mid-set: the deck keeps playing, the error shown inline. (The beta gate's "three outside testers" is not part of this test.)

## Part G — Stems and smart features (Phase 6)

- [ ] **G1** Stem separation: in the library, right-click 3 tracks > **Separate stems** > Fast. *Expect:* "Stems: <title> n %" in the activity line; each takes about half the track's length; Show stems in Explorer opens the FLAC folder (drums, bass, other, vocals). Try one with Quality (about 3× slower).
- [ ] **G2** Cancel: start one more, right-click > Separate stems > Cancel stem jobs. *Expect:* it stops; nothing half-written is left.
- [ ] **G3** Stem playback: load a separated track. *Expect:* the DRUMS / BASS / OTHER / VOCALS buttons on the deck light up (dimmed for tracks without stems).
- [ ] **G4** Click VOCALS (mute), Shift+click DRUMS (solo), drag BASS up / down (level), Ctrl+click (back to 100 %), right-click OTHER (FX send off → "DRY"). Keys: Alt+Q/W/E/R mute, Alt+Shift solo, Alt+A/S/D/F FX send, Alt+Z reset (deck B: U/I/O/P, J/K/L/;, M). *Expect:* clean, click-free changes; with FX on, a stem with FX send off stays dry.
- [ ] **G5** With stems muted, use a loop, scratch, key lock at +6 %, slip. *Expect:* the stems stay together and in time.
- [ ] **G6** WAVE button: the stems drawn as four lanes in the waveform; a muted stem dim.
- [ ] **G7** Drum Swap: pad mode menu > DRUM SWAP. Shift+pad 1: captures 8 beats of drums from the bar. Load another separated track, press pad 1. *Expect:* "NEXT" on the pad, then on the next bar the captured drums replace the track's drums, in time, no click; pad 1 again: the original drums back on the next bar.
- [ ] **G8** Drum Swap from the Beat Maker: right-click pad 2 > A Beat Maker pattern > A. *Expect:* your beat replaces the drums on the next bar. Right-click > Multi, press pads 1 and 2: both layered. Restart the app: the slots are still there.
- [ ] **G9** Phrases: after analysis finishes, look at the big waveform. *Expect:* blue lines with bar counts (8 / 16 / 32) at section changes, an energy strip along the bottom. Note how many of 5 tracks look right.
- [ ] **G10** Correct phrases on **10 tracks** (this is the ground truth for the phrase evaluation): right-click the waveform at a bar > A phrase starts at this bar / Move the nearest phrase line here / Remove the nearest phrase line. *Expect:* lines snap to bars; the edits survive a restart and a re-analysis.
- [ ] **G11** Smart cues: load a track with no hot cues (Hot Cue pad mode). *Expect:* empty pads show "? DROP", "? BREAK"…, and dashed flags on the waveform. Press one pad (it becomes a real cue), Shift+pad another (rejected, gone). Right-click a pad > take all / reject all. *Expect:* the F12 overlay line "Smart cues: n of m accepted".
- [ ] **G12** Mix points: Alt+X / Alt+C on deck A sets MIX IN / MIX OUT at the nearest bar (also right-click the waveform). *Expect:* green IN and red OUT flags; Alt+Shift+X / C clears.
- [ ] **G13** Automix with mix points: set a MIX OUT on track 1 a minute before its end, and a MIX IN 16 bars in on track 2; queue both; Automix. *Expect:* the transition starts at track 1's MIX OUT bar, track 2 comes in from its MIX IN.
- [ ] **G14** Vocal presence: a separated track with vocals. *Expect:* magenta "VOX" strips at the top of the phrases with singing; an instrumental shows none.
- [ ] **G15** Next Track and A's outro: play a track and watch the suggestions; let it play into its last phrase (or its MIX OUT region). *Expect:* the list refreshes when A enters its outro (often different tracks at the top).
- [ ] **G16** Thumbs: after a transition, ' (good) or Shift+' (bad), or the ✓ / ✗ buttons in the Next Track panel. *Expect:* a status line "Thumbs up on the last transition".
- [ ] **G17** Choice log: Options > Track Matcher log > Export as CSV. Then in a terminal, in the repo folder:
  `python tools/check_choice_export.py "<folder with the export renamed to choices.csv and choices.json>"`
  *Expect:* "ok", and a count of your logged choices.
- [ ] **G18** Options > Track Matcher log > **What you care about...**. *Expect:* bars per feature, "n choices logged"; TRAIN NOW works once you have choices; RESET goes back to the preset.
- [ ] **G19** **Phase 6 gate, part 1:** mix two tracks using stems — drums from A, vocals from B (mute A's vocals and B's drums, blend).
- [ ] **G20** **Phase 6 gate, part 2:** Drum Swap a Beat Maker pattern into a track (G8 counts).
- [ ] **G21** **Phase 6 gate, part 3:** Automix uses phrase-aware mix points (G13 counts).

## Part J — 4 decks (Phase 7, P7-01)

- [ ] **J1** Options > **4 decks**. *Expect:* C below A, D below B, the mixer C A | master | B D, four waveform lanes; A and B have a red outline (the keys play them).
- [ ] **J2** Load tracks on all four decks (drag from the browser onto each deck, or Shift+Tab / Shift+Enter then Tab / Enter). Play all four with the sampler playing a loop and a Code Beat pattern running. *Expect:* no crackles or dropouts; the debug overlay (F12) shows no xruns.
- [ ] **J3** Shift+Tab. *Expect:* the outline moves to C; Z / X cue and play deck C while M / , still play B. Shift+Enter: the right hand is on D. Hold a pad key on C, press Shift+Tab, let go of the pad: *expect* deck C's pad lets go (nothing stuck).
- [ ] **J4** Each channel's button under CUE: click it through A -> THRU -> B. *Expect:* with the crossfader hard left, B-side channels go silent, THRU ones don't. Restart the app: the sides are kept.
- [ ] **J5** Options > 4 decks off while C plays. *Expect:* C and D stop, their decks hide, the keys play A / B again.

## Part K — MIDI controller (Phase 7, P7-02)

Needs any USB MIDI controller (pads and knobs).

- [ ] **K1** Plug the controller in while the app runs, then Options > MIDI Learn. *Expect:* the window's bottom line names the device within ~2 s.
- [ ] **K2** Pick "Deck A: Play / pause", LEARN, then press a pad. *Expect:* the row shows "Note .. ch .."; the pad plays and pauses deck A; if the pad has a light, it is lit while A plays.
- [ ] **K3** Learn "Deck A: Channel fader" on a knob. Pull deck A's fader down with the mouse, then turn the knob from the other end. *Expect:* nothing happens until the knob reaches the fader's position, then it follows (soft takeover). Untick Soft takeover: the knob jumps it straight away.
- [ ] **K4** Learn a second action on the same pad. *Expect:* the pad moves to the new action and the old row shows "-".
- [ ] **K5** SAVE... a mapping file, Preset > "Generic: pad controller", then LOAD... your file. *Expect:* your mapping is back. Restart the app: the mapping is kept.
- [ ] **K6** Unplug the controller while holding a pad (Cue). *Expect:* deck A's cue preview stops; plug it back in: it works again without restarting.

## Part Y — Vocal fade (P8-12, from 1.0.0-rc.2; needs the stem model)

- [ ] **Y1** Load a track with singing onto deck A (with the stem model in `Documents\Devil-DJ\Models`). *Expect:* the VOCAL fader under the pads says "separating n %", then fills (100 %) when the stems are ready.
- [ ] **Y2** Play it, press **FADE** (or Alt+V). *Expect:* over 2 bars the singer fades smoothly to nothing ("OUT"); the music stays. Press again: the singer comes back over 2 bars.
- [ ] **Y3** Set BARS to 8, FADE, and press FADE again half way. *Expect:* the fade turns round from where it was, no jump.
- [ ] **Y4** Drag the VOCAL fader during a fade. *Expect:* your hand wins at once. Double-click: 100 %.
- [ ] **Y5** Listen at 0 %: is any of the singer left? Note the tracks where some is (that's the separation, not the fader).

## Part X — Crash reports (Phase 8, P8-10)

- [ ] **X1** Start the app with the Debug menu: `Devil-DJ.exe --debug-menu` (or run the Debug build), then Debug > Crash test (UI thread). Start Devil-DJ again. *Expect:* after a few seconds, "Devil-DJ closed unexpectedly" with **Send a report... / Don't ask again / Not now**.
- [ ] **X2** Press **Send a report...**. *Expect:* Explorer shows `devil-dj-crash-<date>.zip` in `Documents\Devil-DJ\Crash reports`; the browser opens a new issue on the GitHub repository with the title "Crash in Devil-DJ <version>". Open the zip: the crash file, `devil-dj.log` (no Windows user name in it) and `report.txt`. Close the issue page without posting, or post it as a test.
- [ ] **X3** Start Devil-DJ again. *Expect:* no question (that crash was already dealt with).
- [ ] **X4** Options > **Report a problem...**. *Expect:* a `devil-dj-report-<date>.zip` and an issue page titled "Problem in Devil-DJ <version>".

## Part U — Updates (Phase 8, P8-08)

- [ ] **U1** Options > **Check for updates now**. *Expect:* before any release is published on GitHub: "No version of Devil-DJ has been published on GitHub yet". After one is published with a higher version than yours: "Update available" with its notes and **Download / Skip this version / Later**.
- [ ] **U2** In the update window press **Download**. *Expect:* your browser downloads `Devil-DJ-x.y.z-setup.exe` (or opens the release page, when no installer is attached).
- [ ] **U3** Turn off **Options > Check for updates automatically**, restart, then turn it back on. *Expect:* the tick stays as you left it.
- [ ] **U4** Without internet, Check for updates now. *Expect:* "couldn't check for updates: no connection to GitHub"; the app keeps working.

## Part W — Look and themes (Phase 8, P8-01)

- [ ] **W1** Start the app. *Expect:* dark grey surfaces, red for what plays, text in Segoe UI; the play, cue and sync buttons show their icons, the mixer's CUE buttons a pair of headphones.
- [ ] **W2** Play a track; look at the waveform, the beat lines and the playhead. *Expect:* low red, mid amber, high pale; everything easy to read.
- [ ] **W3** Options > Theme > **Light (for daylight)**. *Expect:* a notice that it applies at the next start. Close and start the app.
- [ ] **W4** *Expect:* light surfaces, dark text, waveforms, meters and lines still clear; nothing white-on-white or invisible. Open a few windows (Audio settings, the keyboard map with Ctrl+/, Beat Maker) and check the same.
- [ ] **W5** Options > Theme > **Dark (Graphite)**, restart. *Expect:* back to the dark look.

## Part V — UI size, accessibility (Phase 8, P8-05)

- [ ] **V1** Options > UI size > 150 %. *Expect:* everything grows at once and stays sharp. 100 % takes it back, and touch mode on top makes it 25 % bigger still.
- [ ] **V2** Optional, with Windows Narrator (Ctrl+Win+Enter): move over a mixer knob. *Expect:* it reads the knob's name (e.g. "TRIM") and its value as a slider.

## Part U — Performance (Phase 8, P8-03)

On the laptop you'll play on, plugged in, with the power plan you'll use at a gig:

- [ ] **U1** Start Devil-DJ with your full library. *Expect:* the window is ready in under 3 seconds. The log (`%LOCALAPPDATA%\Devil-DJ\logs`) has a "Startup: ..." line with each stage's time.
- [ ] **U2** Options > 4 decks, a track on each deck, all playing with key lock, and the waveforms move smoothly. Then start Devil-DJ with `--debug-menu` and use Debug > Soak test > Run for 5 minutes, with tracks on A and B. *Expect:* PASS, and the report (Documents\Devil-DJ\Soak) shows audio CPU, memory, UI frames and paint time.
- [ ] **U3** The same on battery. *Expect:* it still passes (Windows slows the CPU on battery; a bigger buffer helps if it doesn't).

## Part T — User guide (Phase 8, P8-09)

- [ ] **T1** Options > User guide (and, after installing, Start menu > Devil-DJ user guide). *Expect:* the guide opens in your web browser; its links go between the six pages.
- [ ] **T2** Read Getting started and try "Your first mix" step by step. *Expect:* every key and menu named is there and does what it says. Note anything that doesn't match.
- [ ] **T3** Code Beat tutorial: paste each example into the CODE panel and press Ctrl+Enter. *Expect:* each one plays as described.
- [ ] **T4** Anything a first-time user would ask that the guide doesn't answer: tell me, and it goes in.

## Part S — Reliability (Phase 8, P8-04)

- [ ] **S1** With a USB audio interface (or USB / Bluetooth headphones) as the output in Audio settings, play a track and pull the plug. *Expect:* within a second or two the music carries on from the laptop speakers, at the right speed. The status line says "... is gone - playing on ...; back to it as soon as it returns".
- [ ] **S2** Plug it back in. *Expect:* the sound moves back to it by itself ("Back on ..."). Restart Devil-DJ: it opens on the interface, not the speakers.
- [ ] **S3** Start Devil-DJ with the interface unplugged, then plug it in. *Expect:* it plays on the speakers first, then switches to the interface.
- [ ] **S4** Import a folder with a damaged audio file (e.g. a download that stopped half way, or a .mp3 renamed from a text file). *Expect:* the app keeps running; that track shows an error, or plays as much as there is.
- [ ] **S5** Only with a fresh backup (Options > Back up library now): quit Devil-DJ, open `%APPDATA%\Devil-DJ\library.db` in a hex editor (or Notepad, which breaks it) and overwrite the start of the file, then start Devil-DJ. *Expect:* "The library was damaged" with the backup's date, your tracks back as of that backup, and the broken file kept as library.db.damaged-....

## Part R — Setup guide (Phase 8, P8-02)

- [ ] **R1** Options > Setup guide. *Expect:* Welcome, then NEXT through Sound, Music, Keys, Done. BACK works; SKIP SETUP and Esc close it.
- [ ] **R2** Sound: pick the device, a headphone mode, play the test tones. *Expect:* the same page as Options > Audio settings, applied at once.
- [ ] **R3** Music: "Add ...\Music" (or Choose another folder). *Expect:* the import starts, and the line under it counts the tracks and the analysis.
- [ ] **R4** Keys: *Expect:* your keymap drawn (deck A red, deck B blue), plus the keys to start with. If you changed a key in Edit keymap, the guide shows the new one.
- [ ] **R5** On a fresh install (another PC, or after uninstalling with "delete the library"), start Devil-DJ. *Expect:* the guide opens by itself, once. The touchpad tip, if it applies, comes after it, and the guide doesn't come back at the next start.

## Part Q — Installer (Phase 8, P8-06)

Close Devil-DJ first. `tools\build_installer.ps1` builds `build\windows-x64\installer\Devil-DJ-0.1.0-setup.exe`. Copy it to another PC if you can.

- [ ] **Q1** Run the setup. *Expect:* no administrator prompt. It offers English / Korean and a desktop icon, installs to `%LOCALAPPDATA%\Programs\Devil-DJ`, and can start Devil-DJ at the end. (Windows SmartScreen may warn: the exe isn't signed yet - that is P8-07.)
- [ ] **Q2** Start it from the Start menu. *Expect:* your library, settings and sound as before (they live in AppData, not in the program folder).
- [ ] **Q3** Double-click a `.ddjbeat` file (e.g. Documents\Devil-DJ\Beats\Current.ddjbeat copied elsewhere). *Expect:* Devil-DJ opens with it in the Beat Maker, and Beats\Previous.ddjbeat holds the project it replaced. With Devil-DJ already running, the same file opens in the running window.
- [ ] **Q4** Settings > Apps > Devil-DJ > Uninstall, answer **No** to "Also delete your Devil-DJ library and settings?". *Expect:* the program, its Start menu entry and the `.ddjbeat` association are gone; reinstalling brings your library back.
- [ ] **Q5** Uninstall again answering **Yes** (only on a test PC, or after a library backup). *Expect:* `%APPDATA%\Devil-DJ` and `%LOCALAPPDATA%\Devil-DJ` are gone, and Documents\Devil-DJ and your music are untouched.
- [ ] **Q6** Open `THIRD_PARTY_NOTICES.txt` in the program folder. *Expect:* every library Devil-DJ ships, with its licence.

## Part P — Bridge (Phase 7, P7-09)

- [ ] **P1** Start the app with an analyzed library and wait about 20 s. *Expect:* the log says "Bridge: neighbour graph of N tracks".
- [ ] **P2** Play a track. Right-click a track in the browser that's a fair distance away (another key, a few BPM off) > Get me to this track. *Expect:* the window opens at once with up to 3 paths of 1-3 steps. Each hop shows its score (blue good, yellow fair, red weak), and the status says how many ms it took (well under 200).
- [ ] **P3** LOAD NEXT on the best path. *Expect:* its next track loads on the idle deck. Mix into it, then ask again from there.
- [ ] **P4** SAVE AS PLAYLIST. *Expect:* "Bridge to ..." in the playlists, in path order.
- [ ] **P5** Ask for a track no path reaches, e.g. 90 BPM from 128. *Expect:* "No way there in up to 3 mixable steps".
- [ ] **P6** Import and analyze new tracks. *Expect:* about 10 s after analysis ends, the graph is rebuilt (the log line again) and the new tracks can be reached.

## Part O — Smart Sort (Phase 7, P7-08)

- [ ] **O1** Right-click a playlist of 20 or more analyzed tracks > Smart Sort. *Expect:* a window with the warm-up arc.
- [ ] **O2** SORT. *Expect:* within about 2 seconds, the energy line roughly follows the arc. Bars show each transition's score, the weakest in red, and they're listed below with the tracks' names.
- [ ] **O3** Pick Wave, then Cool-down, and SORT again. Drag on the flow to draw your own arc and SORT. *Expect:* the order follows each shape.
- [ ] **O4** Tick "Keep the first track first" and SORT. *Expect:* the playlist's first track stays first.
- [ ] **O5** SAVE AS NEW PLAYLIST. *Expect:* "<name> (Smart Sort)" appears next to the original, which is unchanged. Unanalyzed tracks are at its end.
- [ ] **O6** Play the first few transitions of the sorted playlist. *Expect:* they mix at least as well as Next Track's suggestions would.

## Part N — MIDI clock with a DAW (Phase 7, P7-05)

To reach a DAW on the same PC you need a virtual MIDI port: Windows MIDI Services' loopback (newer Windows 11), or the free loopMIDI. In the DAW, enable that port's clock / sync input (e.g. "Sync" in its MIDI settings) and set the DAW to follow external clock.

- [ ] **N1** Options > MIDI clock: "Send the master clock", Output = the virtual port. *Expect:* "Sending 120.00 BPM to ... - stopped". The DAW's tempo display follows Devil-DJ's master BPM.
- [ ] **N2** Play a track. *Expect:* "Start at the next downbeat", then the DAW starts on that downbeat and stays on the beat. Change the tempo: the DAW follows within a second.
- [ ] **N3** Stop the deck. *Expect:* the DAW stops. START / STOP in the window do the same by hand.
- [ ] **N4** If the DAW's beat sits a little before or after the deck's, move Offset until they line up. Restart the app: the settings are kept.
- [ ] **N5** "Follow another app's clock", the DAW sending clock to the port. *Expect:* "Following ... BPM"; synced decks play at the DAW's tempo. Stop the DAW's clock: after a second the master clock goes back to what it was.
- [ ] **N6** Optional, without a DAW: `DevilDJTests.exe "MIDI clock: through a loopback port"` lists the MIDI devices. With `DEVILDJ_MIDI_LOOP_OUT` / `DEVILDJ_MIDI_LOOP_IN` set to the two ends of a loopback, it sends 4 s of 126 BPM through the port and measures it.

## Part M — Edit mode (Phase 7, P7-04)

- [ ] **M1** Load an analyzed track, right-click its waveform > Edit mode. *Expect:* a window with the track's waveform, its bar lines and a palette of numbered sections (section . bars).
- [ ] **M2** Drag over 8 bars in the middle, CUT. *Expect:* the edit is 8 bars shorter, a white line marks the cut, the info line shows the new length. UNDO brings it back, REDO cuts again.
- [ ] **M3** Click near the start, PASTE. *Expect:* the cut bars play there (same colour as where they came from). Click a palette section: it goes in at the cursor.
- [ ] **M4** 8 bars, INTRO + and OUTRO +. *Expect:* the intro and outro are 8 bars longer.
- [ ] **M5** RENDER TO LIBRARY. *Expect:* "Rendered: ..." and a new track "... (edit ...)" in the library, analyzed. Load it: it plays your edit, the cuts land on the beat with no click, and the BPM is the original's.
- [ ] **M6** The original track is unchanged (same length, cues, grid).

## Part L — Microphone (Phase 7, P7-03)

Needs a microphone (the laptop's own works; a USB mic or interface is better) and headphones, to avoid real feedback at first.

- [ ] **L1** Options > Microphone: tick "Use a microphone", choose the mic. *Expect:* "Input open: ..." (if it says it didn't open, check Windows Settings > Privacy > Microphone, "Let desktop apps access your microphone"). The audio may drop for a moment as it opens, never later.
- [ ] **L2** MIC in the mixer. *Expect:* it lights; speaking moves the meter in the Microphone window and you hear it in the master. LEVEL, TRIM and HI / MID / LOW change it. CUE puts it in the headphones.
- [ ] **L3** Play a track, TALK on, speak. *Expect:* the music dips (the window shows "talkover: music -12 dB") and comes back about a second after you stop. DEPTH changes how far.
- [ ] **L4** Careful, low volume: point the mic at the speaker and slowly raise LEVEL until it starts to ring. *Expect:* within about half a second the ring is pulled down and the window lists a notch at its frequency. RESET forgets the notches.
- [ ] **L5** Record a short mix (REC) while speaking with MIC on. *Expect:* your voice is in the recording.
- [ ] **L6** Restart the app. *Expect:* the input reopens (Use a microphone kept), MIC itself starts off.

## Part H — Logged sets and the Track Matcher evaluation (Phase 6 gate, P6-13)

These need real DJing. Make sure Options > Track Matcher log > **Log my choices** is ticked.

- [ ] **H1** **Set 1** (45 minutes or more): DJ normally with two decks. For most transitions, pick from the Next Track panel (N, or click), sometimes pick something else from the browser — both are useful. Play each mixed-in track at least a minute. After good / bad transitions press ' / Shift+'. Close the app at the end (the personal ranker trains then).
- [ ] **H2** **Set 2** on another day, the same way. Close the app at the end.
- [ ] **H3** What you care about (Options > Track Matcher log): *Expect:* "Learnt from n choices", bars different from the preset outline.
- [ ] **H4** Run the evaluation, in the repo folder (close the app first):
  `.\build\windows-x64\tools\matcher_eval\Release\matcher_eval.exe`
  *Expect:* a summary in the terminal and a report `docs\reports\matcher-<date>.md` with HitRate and MRR per preset, the personal ranker's row, the ablations and a tuned-weights suggestion.
- [ ] **H4b** Phrase detection on your corrections (G10), in the repo folder with the app closed:
  `.uild\windows-x64	ests\DevilDJTests_artefacts\Release\DevilDJTests.exe "[.phraseeval]"`
  *Expect:* one line per corrected track and a total "F" (1.0 = the detector agreed with every line you set). Write down the total.
- [ ] **H5** **Phase 6 gate, part 4:** in the report, is the Personal row's MRR higher than Balanced's? Write down both numbers. (If not, the report's notes may say why — e.g. too few choices.)
- [ ] **H6** Retune: run `matcher_eval.exe --write-presets`, start the app, pick **Tuned** in the Next Track panel's preset box. Use it in your next set and tell me if the suggestions feel better or worse.
- [ ] **H7** Send me the report file (`docs\reports\matcher-<date>.md`) — it holds no audio and no file names, only numbers and weights.

## Part I — Persistence, reliability and the MVP gate

- [ ] **I1** Close and start the app. *Expect:* library, playlists, cues, grids, phrases, mix points, settings, layout, keymap, code buffers, Drum Swap slots all as you left them.
- [ ] **I2** Debug menu > Soak test > Run for 60 minutes, with tracks on A and B (leave the laptop plugged in). *Expect:* the report at the end: 0 xruns.
- [ ] **I3** During one of the sets: F12 now and then. *Expect:* xruns 0 (write down any number above 0 and what you were doing).
- [ ] **I4** **MVP gate checklist** (from PLAN.md), during set 1 or 2:
  - [ ] 1-hour set using only keyboard + mouse, headphone cueing via split mode or two devices.
  - [ ] No xruns in the debug overlay; the recording of the set has no gaps (record it with F9).
  - [ ] Hot cues, loops, beat jump, two FX, a sampler loop and an auto-transition used during the set.
  - [ ] At least 5 tracks picked straight from the Next Track panel (N key), and the reasons shown made sense.
  - [ ] App restart restores library, cues and settings.

## Logs

The app's log files and crash dumps are in `%LOCALAPPDATA%\Devil-DJ\logs` (paste that into Explorer's address bar); Debug > **Open log folder** opens it too (the Debug menu shows in Debug builds, or start the app with `--debug-menu`). The library is `%APPDATA%\Devil-DJ\library.db`. My tools can't see those folders on your laptop, so paste the relevant log lines (or attach the file) when you report a fail.

---

## Results form

Copy this, fill it in, and send me the F lines.

```
Date(s): ____________   App build (git log -1 --oneline): ____________
Audio device / buffer: ____________

Part A: A1 _ A2 _ A3 _ A4 _ A5 _ A6 _
Part B: B1 _ B2 _ B3 _ B4 _ B5 _ B6 _ B7 _ B8 _ B9 _ B10 _ B11 _ B12 _
Part C: C1 _ C2 _ C3 _ C4 _ C5 _ C6 _ C7 _ C8 _ C9 _ C10 _ C11 _ C12 _ C13 _ C14 _ C15 _
Part D: D1 _ D2 _ D3 _ D4 _ D5 _ D6 _ D7 _ D8 _ D9 _ D10 _ D11 _ D12 _ D13 _ D14 _ D15 _ D16 _ D17 _ D18 _ D19 _ D20 _
Part E: E1 _ E2 _ E3 _ E4 _ E5 _ E6 _ E7 _ E8 _ E9 _ E10 _ E11 _ E12 _ E13 (Phase 4 gate) _
Part F: F1 _ F2 _ F3 _ F4 _ F5 _ F6 _ F7 _ F8 _ F9 (Beta gate, owner's part) _
Part G: G1 _ G2 _ G3 _ G4 _ G5 _ G6 _ G7 _ G8 _ G9 (__ of 5 right) G10 _ G11 _ G12 _ G13 _ G14 _ G15 _ G16 _ G17 _ G18 _ G19 _ G20 _ G21 _
Part H: H1 _ H2 _ H3 _ H4 _ H4b (phrase F ____) H5 (Personal MRR ____ vs Balanced ____) H6 _ H7 _
Part I: I1 _ I2 (xruns __) I3 (xruns __) I4 MVP gate: _ _ _ _ _

Fails (step: what happened instead):
-
```
