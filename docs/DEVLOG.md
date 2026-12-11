# Devil-DJ Dev Log

One entry per finished task, newest first. Keep each entry to a few lines: what changed, numbers measured, anything surprising.

Template:

```
## YYYY-MM-DD · P0-00 Task title
- What changed:
- Tests / measurements:
- Notes / follow-ups:
```

## 2026-12-11 · P8-11: 1.0.0-rc.3 (the overview and the stutter fixes)
- The owner asked for rc.3 with the two fixes above. The version is now `1.0.0-rc.3` (`DEVILDJ_PRERELEASE`), built from `release/1.0`.
- `make_release.ps1` now only refuses when the build's own exe is running, so an installed Devil-DJ can stay open while a release is built.

## 2026-12-11 · Fix (beta, rc.2): the deck overview was a thin line; waveforms stuttered while a track was separated
- The owner's report on rc.2: the overview (the whole track with the hot cues) had become a thin line, and the moving waveforms lagged.
- Overview: rc.2's VOCAL row took its height from the overview, which gets what's left of a deck capped at 326 px (~4 px remained). Decks now grow to `DeckView::kPreferredHeight` (402 px: an 80 px overview), which fits under the mixer's preferred height; a shorter deck puts VOCAL beside the stems before the overview drops under 56 px. Test: the overview's height at both sizes; screenshot `docs/images/rc3-deck-overview.png`.
- Lag: since rc.2 a track is separated as soon as it's loaded, and ONNX Runtime ran on every core with spinning threads, so the UI lost frames. Background models now get the physical cores less two (`analysis::backgroundThreads`, 6 on the owner's 8-core laptop) and their threads sleep when idle. A 25 s piece still separates in 16.6 s (0.67x real time, as before). Test for the thread count.
- Not checked in the app: the owner's Devil-DJ was running, so no instance of mine. The cancel-stems test failed once under parallel load (a file left in the folder); it now names what was left.

## 2026-12-09 · P8-11: 1.0.0-rc.2 (with the vocal fade)
- The owner asked for the new version on GitHub, so `main` (P8-12, the vocal fade) was merged into `release/1.0`, as an exception to its fixes-only rule and at the owner's choice. The version is now `1.0.0-rc.2`.
- Testers get the VOCAL fader but no separation: the stem model isn't in the installer (it stays on the owner's PC), so their fader says "no stem model". The release notes say so.

## 2026-12-07 · P8-12 Vocal fade (the owner's request; on main)
- What changed:
  - Engine: `SetStem` gains `seconds`, so Level with a time is a fade. `Deck::fadeStemLevel` moves a stem's level once per block, with the fader position linear in time and the gain its square, so the fade sounds even to the end. The existing 20 ms ramps make it smooth inside each block. A hand-set level, a reset or a new track stops a fade. `DeckState::stemFading`.
  - UI: `ui::VocalFader` on each deck. In full size it has its own row above the stem buttons; with 4 decks it sits beside them. It has the level fader, FADE (out, or back to the level before, turning round mid-fade) and BARS (1 / 2 / 4 / 8, 2 by default). Seconds come from the deck's tempo (`DeckView::barsSeconds`), or 120 BPM without a grid.
  - Keys: Alt+V / Alt+/ (A / B) fade and Alt+Shift+V / Alt+Shift+/ set the length.
  - App: a track loaded on a deck without stems is separated at once (Fast), ahead of the queue (`StemService::enqueue(r, first)`). The fader says "separating n %", "waiting to separate" or "no stem model" until its stems load.
- Tests / measurements: `[vocalfade]` covers the deck fade (square law at half way, exact end, fully silent after, no steps, stopped by hand / reset / zero time), the engine command and state, the fader's clicks, drag, double-click, fade out / back / turn round, the bars, nothing without stems, the bars-to-seconds timing, and the new keys.
- The owner tried it in the app: "Sounds good" (2026-12-07).
- Notes / follow-ups: the model stays on the owner's PC only (owner, 2026-12-07). How clean the vocal is at 0 % is the separation's (HTDemucs Fast), not the fader's: TESTPLAN Y5 collects the tracks where some is left. "Quality" separation is still in the library's right-click menu.

## 2026-11-30 · P8-11 Release candidate (the process; the beta itself is the owner's)
- What changed:
  - `DEVILDJ_PRERELEASE` beside `project(... VERSION)`, so the app shows `1.0.0-rc.1`. `tools/version.ps1` reads both for the installer (`Devil-DJ-1.0.0-rc.1-setup.exe`; Windows' file version stays numeric) and the tag.
  - Release builds now write a PDB (`/Zi`, `/DEBUG /OPT:REF /OPT:ICF`), so testers' crash files can be read.
  - The update check of an rc build reads `/releases` and takes the newest non-draft release, pre-releases included. A final build still reads `/releases/latest`, so it never sees a pre-release.
  - `tools/make_release.ps1`: clean tree, Release build, tests (failed ones rerun alone), installer, then `build/release/<version>/` with the setup, symbols zip, SHA256SUMS and draft notes.
  - `docs/RELEASE.md` (versions, the fix-only `release/1.0` branch, publishing on GitHub, the beta, 1.0.0) and `docs/BETA.md` (for testers).
- Tests / measurements: `[updates]` gained "release candidates are offered to release-candidate builds only".
- Published: the owner published `v1.0.0-rc.1` on 2026-11-30 as a GitHub pre-release on `release/1.0` (34fda55), with the setup attached (19,875,444 bytes, the same file as built). The download link works. `/releases/latest` still answers 404, so final builds see no update, as intended.
- Notes / follow-ups: the 2-week beta, rc.2+ and the `v1.0.0` tag wait on the owner. The 1.0 gate still needs P8-07 signing (owner's choice) and the TESTPLAN run.

## 2026-11-30 · P8-10 Crash reporting (to GitHub issues, the owner's choice)
- What changed: `app/CrashReport`. At start, dumps newer than the last one dealt with lead to "Devil-DJ closed unexpectedly" (Send a report... / Don't ask again / Not now); old dumps beyond 5 are deleted. Send writes a zip (the dump, the crashed session's log with the Windows user folder and name taken out, report.txt) to Documents\Devil-DJ\Crash reports, shows it in Explorer and opens a pre-filled GitHub issue where the person drags it in. Options > Report a problem... does the same at any time.
- Tests / measurements: 5 `[crashreport]` cases (finding / counting / pruning dumps, the log that names the dump, scrubbing, the zip's entries and contents, the issue URL and the question's text).
- Notes / follow-ups: "upload" is the person posting the issue (they need a GitHub account); the app holds no token. The repository must stay public for testers to open issues. Reading a dump: open it in Visual Studio with the matching build's .pdb (keep the PDBs of every released build).

## 2026-11-30 · P8-08 Updates (from GitHub releases, the owner's choice)
- What changed: `app/UpdateCheck` (version parse and compare with pre-releases, the GitHub reply read into a release, a checker on its own thread). Options menu: Check for updates now, Check for updates automatically (once a day), and Download Devil-DJ x.y.z once one is found. The automatic check runs 5 s after start and only leaves a status notice; the manual one answers with Download / Skip this version / Later. Download opens the installer (`*-setup.exe` asset) in the browser.
- Tests / measurements: 8 `[updates]` cases (versions, newer / equal / older, links outside the project refused, 404 / offline / 403 / broken replies, the daily timing, the threaded checker and its teardown, a local file in place of GitHub).
- Notes / follow-ups: no auto-update library (the plan's optional part); the owner runs the new installer, which keeps the data. A release needs a tag like `v0.2.0` and the installer attached as an asset; the repository must stay public. The app's version comes from `project(DevilDJ VERSION ...)` in CMakeLists.txt and the installer's `/DAppVersion`, which must match the tag.

## 2026-11-30 · Fix 4: the right Ctrl under the Korean layout (found with the F12 key line)
- The owner: the left Ctrl works, the right one doesn't (it did before). Their F12 line: the hook saw Ctrl go down, but neither the queue nor the physical state said Ctrl.
- Cause: with the Korean layout active, Windows turns the key at the right Ctrl position into Hanja (and right Alt into Hangul). So it worked whenever English was the active layout.
- Fix: the right Ctrl / right Alt positions count by position, as every other key already does. The hook must have seen the key go down at that scan code, and the physical state of what it produced (Ctrl or Hanja, Alt or Hangul) must still be down. A missed release can't leave Ctrl stuck, and a separate Hanja key on a Korean keyboard is not Ctrl.
- Test "the right Ctrl / Alt positions count under the Korean layout". Suites: Debug 781 of 781; Release: one test failed in the parallel run and passes alone. Right Ctrl on the Korean layout still needs checking on the owner's laptop.

## 2026-11-30 · Fix 3: Ctrl shortcuts lost on the owner's laptop
- The owner: no Ctrl shortcut works (Ctrl+/, Ctrl+Enter / Ctrl+. in Code Beat); plain keys and Shift do.
- On my own instance, Ctrl+/ sent through SendInput (scan codes) shows the map, so the path works there. The owner's laptop (Razer Blade 14) has English, Korean and Persian layouts and Razer Synapse running. The key hook read the modifiers only from `GetKeyState`, the message-queue state, which an input method or a key tool can leave out of step.
- Now a modifier counts when the queue state or the physical state (`GetAsyncKeyState`) says it is down.
- F12 shows the last key the hook saw: its scan and virtual-key codes, and whether Ctrl was down by the queue state, the physical state and the hook's own view of the Ctrl key. If Ctrl is still lost, that line says where.
- Test "Hook modifiers: queue or physical state". Suites: Debug 780 of 780; Release: one timing test failed in the parallel run and passes alone.

## 2026-11-30 · Fix 2: the keyboard map is easier to open (owner: still not showing)
- After the text-field fix the owner still saw no map. Two likely causes I could not check while their app ran:
  - a quick tap shows nothing, because the map was shown only while Ctrl+/ is held;
  - another program takes Ctrl+/ first (Razer Synapse, NVIDIA Share and Copilot were running).
- Now:
  - a quick tap of Ctrl+/ (under 0.4 s) keeps the map open until a click, a key or Ctrl+/ again; holding works as before;
  - Options > Keyboard map opens it from the menu, whatever happens to the shortcut.
- Test "held, tapped, toggled, opened from the menu". Suites: Debug 779 of 779. Release: five timing tests failed in the parallel run (the owner's app was running). All five pass alone.

## 2026-11-30 · Fix: Ctrl+/ showed no keyboard map (owner's report)
- Likely cause: a text field had the keyboard (e.g. after clicking the library search box). In a text field no shortcut was taken, Ctrl+/ included.
- Fix: the keyboard map (hold Ctrl+/) now opens from a text field too. Ctrl+/ types nothing, and every other shortcut still stays out of text fields.
- Regression test "the keyboard map opens from a text field". Plain "/" and Ctrl+Z in a field stay the field's own.

## 2026-11-30 · Fix: the zoomed waveform blinked with the beat (owner's report)
- Cause (from P8-03): the cached bar strip is drawn with `Graphics::drawImage`, which uses the opacity of the current colour. The last colour set was the last beat line's: 18 % for a plain beat, 80 % for a downbeat. So the bars dimmed and brightened as the beats scrolled past the right edge.
- Fix: `setOpacity(1.0f)` before the strip is drawn.
- Regression test "bars at full strength whatever beat line was drawn last": grids shifted by 0-3 beats. All 4 fail without the fix and pass with it.

## 2026-11-30 · P8-01 Visual identity (Graphite)
- The owner chose direction C, "Graphite", from five on the design canvas (A Hellfire, B Neon Hex, C Graphite, D and E mixes of B and C).
- What changed:
  - `ui/Theme.h`: the colours as named roles (ground, panel, raised, well, line, text, soft, dim, ink, accent, gold, amber, green, blue, deck A-D and their tints, the three waveform bands), dark and light. `theme::apply` runs at start, before any window exists.
  - The UI's ~170 colour constants in 37 files are now references to those roles (`const juce::Colour& kText = theme::text;`), so nothing copies a colour at static-init time. Inline literals, waveform bands and white overlays (beat lines, playheads, now `ink`) follow the theme too.
  - `ui/GraphiteLookAndFeel`: JUCE's own widgets in the theme, Segoe UI (built into Windows, nothing shipped), 6-unit corners.
  - `ui/Icons.h`: our own 10 line icons (play, pause, cue, sync, loop, FX, mic, record, phones, settings) on a 24-unit grid, drawn beside button labels (icon alone when the button is narrow). Used on play/pause, cue and sync on every deck, the mixer's headphone cue, and record.
  - Options > Theme: Dark (Graphite) / Light (for daylight), saved as `theme`, applies at the next start.
- Tests: `[theme]`, 6 cases. Contrast in both themes (text 7:1 or more on every surface, labels 4.5:1 on the window), deck A and B differ in lightness, references follow a switch, the look-and-feel takes the theme, every icon parses inside its grid, an icon button draws its icon.
  - The lightness check caught light deck B (#1d6fa3) having the same lightness as light deck A. It is now #14507a.
- Checked on my own instance with 4 decks playing, screenshots in both themes. That pass found the master meter's black well and the selected left-hand tab's white text in the light theme; both fixed.

## 2026-11-30 · Fix: a test that crashed instead of failing (the one-off segfault)
- What happened: "Analysis service: 500 tracks while two decks play" crashed once in a parallel run.
  - The test declares the audio device, then the engine and the deck buffers, and only detached the engine from the device at its very end.
  - So when any REQUIRE failed (most likely "the decks play" after a fixed 300 ms, which a loaded machine can miss), the unwind destroyed the deck buffers and the engine while the fake device's thread was still calling them: a use-after-free.
  - Proved by forcing a failure at that point: a segfault 3 times out of 3.
  - The app is not affected (it detaches the engine before tearing anything down); only the tests had the order wrong.
- Fix:
  - `test::ScopedAudioCallback` attaches on construction and detaches on destruction. It replaces the bare `setAudioCallback(&x)` in all seven tests that had the same latent bug (device service, engine, cue device, track loader, analysis service).
  - The analysis test waits up to 5 s for the decks to start instead of a fixed 300 ms.
- Checked: the same forced failure now fails cleanly (exit 42, one FAILED line) 3 times out of 3; the affected groups pass (1,736 assertions).
- Full suites: Debug 770 of 770. Release: one parallel run had this test fail cleanly (no crash: the guard at work); the next parallel run passed 764 of 764. That failure is the test's own load-sensitive check (no audio glitches while four heavy tests share the CPU), as before.

## 2026-11-30 · P8-05 follow-up: English only (owner's decision)
- The owner wants the app only in English. Removed:
  - Options > Language and the follow-Windows default, so a Korean Windows also gets English;
  - the Korean table (`src/app/lang/ko.txt`) and its embedding;
  - `app/Language`, the `language` setting and `tools/check_translations.py` with its ctest;
  - the Korean switch in the setup guide snapshot.
- Kept:
  - the `TRANS()` / `NEEDS_TRANS()` wrappers: with no translation installed they return the English text, so nothing on screen changes, and a language can come back later without touching the code;
  - the menu bar's lookup by index;
  - UI size;
  - the knob / fader accessibility (its test moved to `tests/app/AccessibilityTests.cpp`).
- Tests: Release 763 of 764 and Debug 769 of 770 pass in the parallel runs. Debug's Code render test (against real-time playback) passes alone.
- Seen once in the parallel Release run: "Analysis service: 500 tracks while two decks play" ended in a segfault after 3 s (found and fixed next: the test's own teardown order).

## 2026-11-30 · P8-05 Accessibility + localization (English + Korean UI)
- What changed:
  - Language: 276 owner-facing strings in `TRANS()` / `NEEDS_TRANS()`:
    - every menu (the bar's names too: menus are now found by index, not name);
    - the setup guide, including its starter-key names;
    - the audio settings page;
    - the library browser: columns, filters, right-click menus, buttons, tooltips, the search hint;
    - the keyboard map's title and legend.
  - The Korean table is `src/app/lang/ko.txt`, embedded. Options > Language: English / 한국어, applied at the next start; the default follows Windows' display language.
  - `tools/check_translations.py` runs as a ctest and fails on a string without Korean. It found its own bugs on the way: my script had wrapped quotes inside already wrapped strings, and a comment.
  - The deck / mixer labels (CUE, SYNC, KEY LOCK, TRIM, HI / MID / LOW ...) stay in English, as on DJ gear. The less-used dialogs (MIDI Learn, Mic, MIDI clock, Smart Sort, Bridge, Edit mode, transition editor) are still English: a follow-up.
  - Hangul is drawn through JUCE's font fallback (a Korean font Windows has), checked by rendering.
  - UI size: Options > UI size, 100-200 %, applied at once, times 1.25 in touch mode.
  - Accessibility:
    - every knob and fader (`ValueControl`) is a screen-reader slider with its label and value (readable and settable);
    - Tab / Shift+Tab move through a dialog's controls in reading order (JUCE's traverser);
    - in the performance view, Tab stays "load deck A".
  - `AppMenu` moved into app_core, so the tests can build the menus.
- Tests:
  - the language choice (setting, else Windows' language);
  - the Korean table through TRANS, line breaks included, the English fallback for unknown strings, and English again after switching back;
  - the menu bar's Korean names and the Options menu found by index;
  - Hangul pixels drawn;
  - a knob's accessibility (slider role, title, value read / set / onChange, the title following its label);
  - the translation check (ctest).
- Checked here:
  - the setup guide rendered in Korean, every step (hidden snapshot test with `DEVILDJ_LANGUAGE=ko`);
  - my instance started in Korean ("Language: ko (276 strings)") and passed a short soak.
- TESTPLAN Part V: the owner reads the Korean and tries the UI size and Narrator.

## 2026-11-29 · P8-03 Performance pass
- Measuring:
  - a test profile (`DEVILDJ_PROFILE_DIR`);
  - a 20,000-track library (the hidden `[makelibrary]` test: 20,000 analyzed tracks with grids, features, 60,000 cues and 60 playlists, 16 MB, written in 2 s);
  - start-up stage timing to the first frame;
  - a 4-deck soak with UI frame timing (VBlank intervals: mean, 99th percentile, longest, missed frames) and paint time per component.
- Results on this laptop (165 Hz 2560x1440 display; the runs were on battery, 26 % and discharging, which slows the CPU between runs):
  - **Start-up with 20,000 tracks:** the first frame comes 1.0-2.0 s after the process starts, inside the 3 s target. The stages: settings ~0.1-0.2 s, the audio device ~0.3-0.5 s, the library open and its integrity check 0.08 s, the main component (the browser's 20,000 rows) ~0.4-0.9 s.
  - **Audio, 4 decks with key lock:** no glitches, callback CPU mean 13-22 %, peak 33-46 % of the block time (512-sample buffer).
  - **Memory, 4 decks:** 731-738 MB with four 4-7 minute tracks, steady over the run.
  - **UI:** waveform painting was 47 % of the message thread's time (3.04 ms per view, four views a frame).
    - Each frame drew every pixel column as up to three blended rectangles. Now the bars are rendered once into a cached strip and copied: **0.31 ms per view** in the app, 5 % of the time.
    - In the 2-deck benchmark (`[.perf]`, 1240 px): 2.09 -> 0.99 ms a frame.
    - A stopped deck's view repaints at a sixth of the rate.
    - The frame interval stayed ~22-24 ms (about 44 fps of the 165 Hz display) both before and after, while our own painting fell from ~60 % to ~16 % of the time. The cap is outside our paint code (JUCE's window rendering at 2560x1440, the hybrid GPU, the battery power plan).
- The soak debug overlay costs 1.9 ms a frame while it is shown (soak runs only).
- Tests:
  - the frame meter (intervals, 99th percentile, missed frames, the ring);
  - the soak test on four decks (it refuses without C / D, then plays all four with key lock and tempos, and pauses all four at the end);
  - the waveform tests unchanged; the screenshot looks the same (beat lines on the played side slightly dimmer under the veil).
- During the runs the owner saw four decks playing without sound: my soak runs use `--soak-silent` (master muted, everything still processed), on purpose.
- TESTPLAN Part U is the owner's check on the gig laptop, plugged in.

## 2026-11-29 · P8-09 User guide
- What changed:
  - `docs/user-guide`, written against the app as it is (menu names and keys checked in the code):
    - the index;
    - Getting started: install and where data lives, the setup guide, sound and headphone modes, adding music, the screen, a first mix step by step, troubleshooting;
    - Keys: the first keys, pad modes, 4 decks, MIDI;
    - Beat Maker: a first beat, sounds and samples, patterns and songs, synths, export;
    - a Code Beat tutorial in 9 steps: sounds, mini-notation, stack and controls, notes / scales / chords, signals, change over time, named parts, following the decks, into the mix;
    - Everything else: a tour of the rest.
  - `tools/make_user_guide.py`: Markdown to HTML with no dependencies. `tools/build_installer.ps1` runs it, and the installer ships the pages with a Start menu entry.
  - Options > User guide opens the pages.
  - `js/codebeat/tests/guide.test.js`: every tutorial example runs on the real pattern engine and plays something, and mute / unmute work as the text says. JS tests: 133 pass.
- Fixed on the way:
  - The setup guide and the damaged-library message said "File > Import", but there is no File menu: it's Decks > Add music folder to the library.
  - Code example 14 said its tempo follows deck A live, but the deck values are read when the code is evaluated. The comment now says so.
- Checked here: the installer (silent install / uninstall) ships the 6 pages and the Start menu entry and removes them again. TESTPLAN Part T is the owner's read-through.

## 2026-11-29 · P8-04 Reliability pass
- Decoder fuzz (`tests/engine/DecoderFuzzTests.cpp`):
  - Over 250 corrupt files, from the WAV / AIFF / FLAC / Ogg / MP3 test signals:
    - truncated at 7 points;
    - header bytes flipped (24 per format) and body blocks overwritten (8);
    - each 4-byte field of the first 64 bytes set to 0xFFFFFFFF;
    - the right bytes under the wrong extension;
    - noise and empty files with every extension.
  - Each must decode to finite stereo audio or be refused with a message, and the tag reader must survive it too. It runs in ~7 s.
  - What it found, all fixed:
    1. A WAV whose data size says 0xFFFFFFFF: the decoder trusted it, took 8.6 GB and minutes. Declared lengths are now held to what the file can hold.
    2. A flipped AIFF rate (an 80-bit float): "vector too long". Rates outside 1 kHz - 768 kHz and more than 64 channels are refused.
    3. Three damaged MP3 headers: `bad_alloc` from the reserve sized by the declared duration, now capped. And `decodeTrack` now never throws, since on the loader / analysis thread an exception would end the app.
  - A float WAV with NaN / ±infinity / 1e30: silence and ±16 now, so a NaN can't silence the mix (the P7-01 no-sound bug, from the file side).
- Library recovery (`backup::recoverDamaged`, before the library opens):
  - `quick_check` on the live file. A damaged one is moved aside as library.db.damaged-<time>, and the newest good backup is restored; with none, an empty library. A message box says which.
  - Tests: a sound library is left alone; a destroyed header, pages overwritten mid-file (open succeeds, the check finds it), the newest backup damaged too (the older one is used), and no backup at all.
- Audio device unplugged:
  - The service remembers the owner's choice, follows JUCE's fallback to the default device, keeps the rate when the fallback can (otherwise it says the loaded tracks now play off-speed), and switches back when the device is listed again. Main no longer saves the fallback as the choice. Started without the device, it switches to it when it is plugged in. Notices go to the status line.
  - Tests (fake devices that can be unplugged): fallback at the same rate, then back; a fallback that can't run the rate; started without it; a deliberate change isn't a fallback.
- In my own instance: "Library check: ok in 13 ms" at start, and sound plays (Windows peak 0.97).
- Not done: corruption detected while the app runs (only at the next start), and the separate headphone device's own unplug. The real unplug and the damaged-library start are TESTPLAN Part S.

## 2026-11-29 · P8-02 Onboarding
- What changed:
  - `app/OnboardingWizard`, the first-run setup guide, with step markers, BACK / NEXT / SKIP SETUP:
    - Welcome.
    - Sound: the real audio settings page - device, headphone mode, test tones.
    - Music: add the Music folder, or choose one, with the library's track and analysis count.
    - Keys: the live keymap picture and 16 starter keys from the bindings in use.
    - Done: what to try first, and where the rest is.
  - It opens by itself on a fresh install (no `onboardingDone`, empty library), once; an existing library just sets the key. Options > Setup guide opens it any time. The first-run touchpad tip waits until it closes.
  - Main's audio settings hooks are shared by the menu and the guide (`audioCallbacks()`). `MainComponent::librarySummary()` / `libraryTrackCount()` / `keyBindings()` are new.
- Tests: the starter keys from the default keymap and from a changed one (F5 shown for Play), the empty keymap; the step flow and which page is shown at each step, the music import and chooser hooks, SKIP and START PLAYING; no audio page.
- Checked here: each step drawn by the hidden `[snapshot]` test. That fixed the Music page: its intro was squeezed onto one line, and the hint ran under a button.
- Not checked here: the real audio settings page inside the guide on this PC's screen, and a real first run - TESTPLAN Part R.

## 2026-11-29 · P8-06 Installer
- What changed:
  - `installer/DevilDJ.iss` (Inno Setup 6):
    - Per-user, no admin rights, `%LOCALAPPDATA%\Programs\Devil-DJ`, x64 on Windows 10 1809+, English / Korean.
    - Start menu entry and an optional desktop icon.
    - It ships the exe, the ONNX Runtime and DirectML DLLs, and `THIRD_PARTY_NOTICES.txt` (plus `docs/user-guide` once P8-09 writes it).
    - `.ddjbeat` is registered in HKCU as `DevilDJ.BeatProject`.
    - The uninstaller asks, default No, whether to delete the library / settings / logs; a silent uninstall keeps them. Documents\Devil-DJ is never touched.
  - `tools/make_notices.py`: the notices from LICENSES.md's shipped packages and their licence texts in the build tree. It fails on a missing one.
  - `tools/build_installer.ps1`: Release build, notices, ISCC, with the version from CMakeLists.
  - The app opens a `.ddjbeat` from its command line, at start and when handed to the running instance. `MainComponent::openBeatProject` makes it the Beat Maker's project and keeps the replaced one as Beats\Previous.ddjbeat.
  - Inno Setup 6.7.3 was installed here with winget (owner approved; from the project's GitHub release, hash verified). It is added to LICENSES' development tools.
- Checked here (the setup is 19.8 MB):
  - Silent per-user install into a test folder: the files, the Start menu entry and the uninstall entry are there, and the shell resolves `.ddjbeat` to the installed exe.
  - The installed exe opened a `.ddjbeat` given on its command line (a copy of the current project; the Beats folder was backed up first and restored byte for byte) and passed a short soak.
  - Silent uninstall: the program folder, the shortcut, the uninstall entry, the ProgID and the `.ddjbeat` key are gone, and the library stays.
  - The first uninstall left two empty keys. `uninsdeletekeyifempty` on `.ddjbeat` and `Applications\Devil-DJ.exe` fixed it; checked again, nothing left.
- Not checked here: the interactive uninstall question (a dialog) and a PC without the build tools - TESTPLAN Part Q. The exe isn't signed (P8-07 is outside this week's scope), so SmartScreen may warn.

## 2026-11-29 · P7-09 Bridge
- What changed:
  - `matcher/Bridge`:
    - The neighbour graph: every analyzed track's best 50 next tracks by S among the mixable ones, stored in `track_neighbors` (schema v2 already had it).
    - `findPaths`: the best 3 paths of 1-3 hops by Σ −log S, searched exhaustively under the hop limit (exact; cheaper than a Dijkstra at k = 50). The alternatives share no middle track with a better one.
  - The app loads the graph on a worker 15 s after start; it builds it if empty, and rebuilds it 10 s after each analysis run.
  - "Get me to this track (Bridge from the playing track)..." in the browser's track menu opens `app/BridgePanel`:
    - The paths from the deck leading the clock (else a playing, else a loaded deck), each hop's score coloured, and the time the query took.
    - LOAD NEXT (the path's next track onto an idle deck other than the one playing) and SAVE AS PLAYLIST ("Bridge to ...").
- Tests:
  - **Done when** — the hand-built graph: the best path, an alternative that doesn't reuse a middle track, straight in as the third, the 4-hop path never offered, the hop limit, and no path / same track / unknown track.
  - 300 random tracks: at most 50 neighbours each, best first, all within reach of each other's tempo.
  - The table stored, replaced and read back.
  - **Done when** — paths shown within 200 ms: 100 queries on a 5,000 x 50 graph, the worst well under 200 ms.
  - The window's buttons.
- Measured: the build takes 1.3 s for 3,000 tracks (hidden `[bridgebench]`).
- In my own instance: the empty graph loaded, then built itself from its 32 analyzed tracks (259 edges); sound plays (Windows peak 0.97).
- TESTPLAN Part P is the owner's test in a real library. This finishes the Phase 7 core six.

## 2026-11-29 · P7-08 Energy arcs + Smart Sort
- What changed:
  - `matcher/SmartSort`:
    - Energy arcs: Warm-up, Peak, Wave, Cool-down, a 9-point Custom curve, and None.
    - `buildProblem`: every transition's score, with the energy feature off since the arc is the energy plan, on up to 8 threads.
    - `smartSort` maximizes J (§9.2). Beam search of width 16, then first-improvement or-opt, swap and reversal passes, with each move scored exactly over the stretch it touches.
    - Then seeded kicks (a double bridge or a shuffled short window), with local search again, until the 2 s budget or 10·n kicks without gain.
  - `app/runSmartSort`: a playlist's unique analyzed tracks in its order, so "keep first" keeps its first; the rest after them.
  - `app/SmartSortPanel`, the window from a playlist's right-click menu:
    - Arc, keep first, SORT on a worker.
    - The flow view: energy against the arc, Camelot keys when there's room, one bar per transition with the weakest 10 % (at least 3) in red. Click / drag draws a custom arc.
    - The weakest 8 transitions with names, and SAVE AS NEW PLAYLIST ("<name> (Smart Sort)", next to the original).
- Tests:
  - Arcs, including a custom curve.
  - **Done when**:
    - n = 8 within 2 % of brute force: 36 cases (12 seeds × warm-up / wave / none, half with keep-first, half on matcher scores of random tracks). All reach the optimum.
    - 300 random tracks: matrix and sort in 2.0 s, every track once, better than the playlist's own order.
  - Fixed first track, artist spacing and the arc on a hand-made problem; the weakest transitions.
  - In a real library: a playlist with a duplicate and an unanalyzed track (kept first, the rest at the end), plus the window's SORT / SAVE / custom-arc drawing.
- The first try got stuck at 0.21 against the optimum's 0.44 on a random 8-track problem. Iterated kicks, a second kick type and reversals fixed it.
- The window was checked with the hidden `[snapshot]` test (60 tracks on the wave arc).
- In Debug, the 300-track case only checks correctness, since the 2 s target is Release's. My own instance still plays (Windows peak 0.97).
- TESTPLAN Part O is the owner's test on real playlists.

## 2026-11-29 · P7-05 Tempo sync with other apps (MIDI clock)
- Evaluation: Ableton Link is GPL-2.0-or-later or a commercial agreement, so it waits for D1 (noted in LICENSES). MIDI clock needs no dependency.
- What changed:
  - The engine publishes `blockEndMs`: when the last block ends, on the hi-res ms counter.
  - `app/MidiClockOut` (24 ticks per beat):
    - It follows the master clock with a smoothed beat-vs-time line (heard = block end + output latency + offset) and schedules 50 ms ahead through JUCE's MIDI output sender thread.
    - The bar's phase is kept through jumps: a burst of the skipped ticks, or a wait. After a stall, whole bars are skipped.
    - Start goes out just before a downbeat's tick; Stop at once.
  - `app/MidiClockIn`: the tempo of incoming ticks (two beats). The app smooths it and sets the internal tempo with the clock source on Internal, and puts the source back 1 s after the clock stops.
  - `MidiService`:
    - Clock / Start / Stop / Continue go to `onClock` (stamped on arrival) while following.
    - A named clock output opens even with no controller, and is shared when it is also a controller's output.
  - Options > MIDI clock (`MidiClockPanel`): Off / Send / Follow, the output, an offset (±100 ms), "Start / stop with the decks", START / STOP, a status line. Saved in settings.
  - Actions `MidiClockStart` / `MidiClockStop` (no default keys).
- Tests:
  - Steady 120 BPM with ±2 ms reading jitter: 480 ticks in 10 s, every interval within 0.5 ms of 20.83 ms, each tick at its beat.
  - Start right before the downbeat's tick, and the 96th tick after it on the next bar's downbeat; Stop at once, only once.
  - Jumps of +0.5, +8.25 and -0.25 beats keep the count in phase; 8.25 gives a few ticks, not 198.
  - 120 -> 130 BPM bends the ticks without a burst. A 3 s stall skips a bar.
  - Incoming 125 BPM with ±1 ms per tick reads 125 ± 0.3; it goes quiet after 0.5 s.
  - The window's mode, output and offset.
- My own instance still plays (Windows peak 0.97).
- Not checked here: this PC has no MIDI port but Windows' GS synth, so the hidden `[midiloop]` test (real port, JUCE's sender thread, measured on the other end) and the DAW test are the owner's. The Done-when ("works with a DAW") is TESTPLAN Part N.

## 2026-11-29 · P7-04 Edit mode
- What changed:
  - `app/TrackEdit` holds the edit: pieces of the source (sample ranges) played in order.
    - Operations: extract, erase, insert (contiguous pieces join again), INTRO + / OUTRO + (repeat the first / last complete N bars), bar lines and snapping, and the palette of sections (the phrases on their bars, or every 8 bars).
  - `renderEdit` copies the pieces sample for sample. A non-contiguous join gets a 64-sample crossfade *after* the cut, so the cut doesn't move and doesn't click. A cut end fades out over 64 samples.
  - `app/EditModePanel`, the Edit mode window:
    - The timeline: pieces tinted by where they come from, the waveform, bar lines, cuts in white.
    - Drag to select bars, click for the cursor. CUT / COPY / PASTE / DELETE, UNDO / REDO, INTRO + / OUTRO + with 1-32 bars, and the palette.
    - Keys: Ctrl+X / C / V, Delete, Ctrl+Z / Y, and Left / Right (Shift to grow the selection).
  - It opens from the waveform's right-click menu ("Edit mode ...") or the new deck action `EditMode` (no default key).
  - RENDER TO LIBRARY renders on a worker thread into Documents/Devil-DJ/Edits, imports the file and analyzes it. The source file is never touched.
- Tests:
  - Downbeats and bar lines are the grid's, rounded (127 BPM at 44.1 kHz, so the beats fall between samples).
  - Cut / paste / delete keep whole pieces, and putting a cut back gives one piece again.
  - **Done when** — the render is sample-accurate at the cut points:
    - Without fades, every output sample is the source's.
    - With the 64-sample fade, everything except the 64 samples after each cut is still the source's, and the sample at the cut is mostly the old piece's tail.
  - A cut in a 997 Hz sine at an odd phase: the jump without the fade, no step bigger than the sine's own with it.
  - INTRO + / OUTRO + lengths and positions; the palette from phrases (snapped) and without them.
  - The window: select (snapped), cut, undo, redo, paste, a section, OUTRO +, render, Delete and Ctrl+Z.
- Checked here:
  - The window drawn by the hidden `[snapshot]` test: the timeline, the cut lines and the palette are in place. That fixed the bar count, which had counted the lead-in and the tail.
  - My own instance still plays (Windows peak 0.97).
- TESTPLAN Part M (M1-M6) is the owner's listening test.

## 2026-11-29 · P7-03 Microphone
- What changed:
  - Engine: a mic mixer channel (`kMicChannel`; `kMaxChannels` 7 -> 8) with the normal strip. It is not on the crossfader and has no FX unit target.
    - `process()` gets the device's inputs.
    - New `ParamId`s `MicOn`, `Talkover`, `TalkoverDepth`, `FeedbackReducer`, and the `ResetFeedbackReducer` command. State shows the mic, talkover, the duck amount, the input count and the notches.
  - Talkover: everything else on the master dips while the mic is over -40 dBFS (10 ms down, 400 ms up, ~1.9 s back after speaking stops).
  - `dsp::FeedbackReducer` (own radix-2 FFT, no allocation after `prepare`):
    - A howl is one frequency 30 dB over the spectrum's mean and 12 dB over the next peak, staying within a bin for ~256 ms.
    - The first test notched a sustained chord; the dominance rule fixed it. A voice gliding through its syllables is left alone.
    - A notch starts at -12 dB and deepens to -30 dB if the howl stays. Up to 6.
  - `AudioDeviceService::setMicInput`: one input channel of an input device.
    - "Use a microphone" opens it and keeps it open (opening it restarts the device), saved with the device. MIC only flips the channel.
    - A new output device drops the input; the app reopens it once.
  - The mixer's centre: MIC | TALK under FILTER. MIC with no input open opens the settings; right-click opens them too.
  - Options > Microphone (`MicSettingsPanel`): input device / channel, MIC, CUE, LEVEL / TRIM / EQ, TALKOVER + DEPTH, the feedback reducer with its notches and RESET, a meter.
  - The actions `MicOnOff` / `Talkover` have no default keys. MIDI Learn gets the mic's level and trim.
  - Recording: the mic is on the master, so the mix recording has it.
- Tests:
  - Reducer: a howl is notched within 0.5 s and is down >10 dB; two howls get two notches; noise, a gliding voice and a chord are left alone; off passes the input through.
  - Engine: off / on, the fader, mono, not on the crossfader, no input = silence; talkover dips ~12 dB and recovers, and does nothing when off; the reducer through the engine and its reset; no allocation (Debug).
  - Mixer: MIC asks for the settings until an input is open; TALK.
- In my own instance: the mixer shows MIC (dimmed: no input yet) | TALK, and sound plays as before. I didn't open this laptop's microphone from my instance. TESTPLAN Part L (L1-L6) is the owner's test with a real mic: the Done-when is a manual test.

## 2026-11-29 · P7-02 MIDI Learn
- What changed:
  - `ui::MidiMap`: any `CommandId` or knob / fader parameter (`MidiParamTarget`: a `ParamId`, or a deck's tempo) mapped to a note or a CC.
    - Notes and CC buttons press and release once.
    - Knobs use `MixerView`'s knob mappings.
    - Soft takeover: pickup within 3 / 127 or by crossing the screen's value. A knob left alone for 0.3 s can be overtaken by a mouse or keyboard change, so the engine state's lag doesn't break a fast move.
    - Learn replaces the old bindings of both the control and the target.
    - LED feedback sends only changes, at 15 Hz, and everything again when a device is connected.
    - JSON mapping files (`.ddjmidi`), skipping entries a file doesn't know.
    - Two generic presets with no brand: "2 decks on MIDI channels 1 / 2" and "pad controller (8 pads + 8 knobs)".
  - `app::MidiService`:
    - Opens every MIDI input, looks again every 2 s (hot-plug) and hands notes and CCs to the message thread (mutex + `AsyncUpdater`; not the audio thread).
    - Opens LED outputs only while a controller is in. Never a software synth: the first run opened "Microsoft GS Wavetable Synth", which would have played the LEDs as piano.
    - A device that goes away releases its held buttons.
  - `ui::MidiLearnEditor` (Options > MIDI Learn): a filterable list of every action and knob, LEARN / CLEAR / Soft takeover / Preset / LOAD / SAVE.
  - The mapping is saved in the settings (`midiMapping`).
- Tests (10 cases): every target's key reads back; the mapping-file round trip (unknown entries skipped); buttons press and release once; soft takeover (no jump, pickup by crossing, overtaken after a screen change, off = jump); learn replaces old bindings; LED diffs; the presets are valid; parameter mappings both ways; the learn window; no LEDs to a software synth.
- In my own instance: starts and plays as before (Windows peak 0.97). No MIDI controller here, so TESTPLAN Part K (K1-K6) is the owner's real-device test.

## 2026-11-28 · P7-01 4-deck mode
- Owner decisions:
  - Phase 7 starts now; P6-13's report and the Phase 6 gate wait for the logged sets.
  - Layout: stacked, A above C and B above D.
  - Keys: a layer key per hand.
  - A switch, with 2 decks the default.
- What changed:
  - Engine: nothing. It already had four deck slots, strips, crossfader sides and FX targets.
  - `DeckView::setCompact`: shorter rows and smaller type, about 224 px.
  - `setKeyFocus`: a red outline on the deck the keys play.
  - `MainLayout`'s `fourDecks`: the stacked decks and four lanes across. Upright waveforms are 2-deck only.
  - `MixerView`: four channels, C A | master | B D, and a crossfader-side button (A / THRU / B) on every channel.
  - `KeyboardController::setDeckLayer` / `route`, and the actions `DeckLayerLeft` / `DeckLayerRight`.
    - Shift+Tab / Shift+Enter flip the hands. These were the reserved "load to C / D" keys; Tab / Enter now load the hand's deck.
  - `MainComponent`: `deckView(d)` / `waveView(d)`; every per-deck array, loop and guard now covers four decks.
    - Automix, the matcher's idle deck, the choice log and the two FX units stay A / B.
    - Key Sync falls back to the deck's pair partner (A-B, C-D).
  - Drum Swap banks: four decks.
  - Settings `fourDecks` and `crossfaderAssignC` / `D`, under Options > 4 decks.
  - Turning the mode off pauses C and D and puts both hands on A / B.
- Tests / measurements:
  - Engine: C and D reach the master; each channel's crossfader side holds (A / C sound and B / D are cut with the crossfader left; THRU ignores it; D's fader closes it). Decks C / D don't allocate on the audio thread (Debug).
  - Done-when: 4 decks (two with key lock) + a sampler loop + code-deck 16ths, block 256 @ 48 kHz: median 0.69 ms, p99 1.25 ms = 23 % of the budget (limit 60 %).
  - Keys: the layers route A's / B's keys to C / D; a release goes to the pressed deck across a flip; keys bound to C / D are never moved.
  - Layout: four window sizes, nothing overlaps, A above C, lanes in order, the browser keeps 100+ px.
  - Mixer: column order, C / D controls reach their channels, the assign button cycles.
  - In my own instance: the 4-deck screen looked right, and Shift+Tab (sent as a hardware scan code) moved the left hand's outline to C.
- Bug found by the owner before the commit: no sound at all, while the decks ran and their time moved.
  - Cause: five arrays in `MainComponent` (smart-cue suggestions, their pads, this session's rejections, memory cues and their panels) were still sized for 2 decks. The 4-deck loops wrote past their end, over Auto Gain's target, which became NaN. Every trim was then NaN, and NaN silenced every channel.
  - Found by reading Windows' own per-app peak meter (0 from Devil-DJ, 0.97 from the last commit) and logging the engine state.
  - Fix: the arrays now hold 4 decks.
  - Guards:
    - The engine ignores a NaN or infinite `SetParam` (test: a NaN or infinite trim, EQ, filter, fader, master or crossfader leaves the sound unchanged).
    - The soak test fails when the decks play but their meters stay at zero (before, it passed in silence).
- Notes / follow-ups:
  - The browser's LOAD A / LOAD B buttons stay A / B; C / D load by dragging or with the layers.
  - The window is wider than this laptop's screen (as before P7-01).

## 2026-11-28 · Touchpad tip (owner report from the manual test, outside the plan)
- Report: while playing pads and keys, the touchpad didn't work.
- Cause: not the app. Windows' precision-touchpad palm rejection ("Touchpad sensitivity", AAPThreshold) mutes the touchpad for a moment after every key press. The owner's laptop is at Medium, the Windows default. Devil-DJ's keyboard hook (WH_KEYBOARD, this thread) only sees keys, and the pads take mouse and keys side by side.
- What changed:
  - `app/TouchpadCheck` reads the setting: 0 Most sensitive, 1 High, 2 Medium, 3 Low; none = no precision touchpad.
  - At start, when the touchpad is muted while typing, a tip says so and how to change it. It has three buttons: Open touchpad settings (`ms-settings:devices-touchpad`), Don't show again (setting `touchpadTipDismissed`) and OK. It isn't shown for `--soak` / `--import` runs.
  - Options > Touchpad and keyboard pads together... shows it at any time.
  - TESTPLAN 0.5.
- Checked: unit tests for when it shows and for its text; this computer's setting reads without failing; seen in my own instance of the app (Medium, all three buttons).
- Also: the query-speed timing test failed once in a full run on a busy machine (it judged a single pass against 1.6 ms). It now runs three passes and judges the fastest against 1.8 ms. The old engine measured 2.03 ms at full speed and still fails it; this one is 1.1-1.3 ms depending on the laptop's power state.

## 2026-11-28 · Code Beat query speed (owner request, outside the plan)
- Why: the producer gives each ~25 ms window 5 ms (Release) and drops the window's sound past it. Ordinary 7-9 part patterns averaged ~2 ms per window in QuickJS, so GC pauses pushed some windows over (found while writing two 3-minute test songs).
- What changed (js/codebeat; same events, same results):
  - `Fraction`: no gcd for whole numbers and coprime parts; add / sub on equal denominators without cross products; results of exact arithmetic built without the constructor's re-checks; `instanceof` before `F()`; `floor` / `sam` fast for whole numbers.
  - `Span`: spans whose order is already known built without the check; a query within one cycle is not split (`spanCycles`, `splitQueries`).
  - `timecat` (every mini-notation sequence): only the steps near the query are asked - a float pre-test with a margin, so it can only let too many through; each step's `compress` still makes the exact test. `compress` maps times with one operation fewer.
- Measured:
  - The new test (a 7-part pattern, 25 ms windows over 32 bars, QuickJS Release): mean 2.03 ms before, 1.08 ms after; worst ~6 ms before, ~3 ms after; windows over 5 ms 1-2 before, 0 after.
  - The two 3-minute songs (Node, interpreted): 0.72 -> 0.37 ms per window.
- Checked:
  - Every onset of the 12 help examples, the two loops and the two songs, over windows of 1, 1/3, 1/7, 1/16 and 1/66 bar, plus whole events over odd spans (209 checks), is the same as the old engine's.
  - Within a window the order of events can differ when a query crosses a cycle line. After the engine's stable sort by time it is the same.
  - JS tests 120/120, Release and Debug suites.

## 2026-11-28 · Program icon (owner request, outside the plan)
- The owner's `devil_dj.ico` (16-256 px) is embedded in the exe through `src/app/DevilDJ.rc` (Windows only). Explorer, the taskbar and the window title bar use it (JUCE takes the exe's first icon for its windows).
- Checked: Release and Debug build; the icon read back from the Release exe is the owner's.

## 2026-11-26 · P6-13 Matcher evaluation tool (built; the real report is the owner's)
- Owner decision: build P6-13 now. After Phase 6 the owner logs sets and runs a full manual test that I wrote: `docs/TESTPLAN.md`.
- What changed:
  - `matcher/Evaluation` (offline replay): for every transition in the history, B is ranked among the library as it was then, with history and play counts from before it only.
  - It reports HitRate@1/5/10, MRR and misses per preset, for the personal ranker's blend, and for Balanced with each feature left out (ablation).
  - It tunes the weights by coordinate ascent on MRR, adds the choice-log metrics, and writes a markdown report.
  - `tools/matcher_eval` is the command-line tool (Windows; it finds the app's library and the Documents folder itself). It writes `docs/reports/matcher-<date>.md`, and `--write-presets` adds a "Tuned" preset.
  - The app now reads `Documents\Devil-DJ\Matcher\presets.json` when it exists.
  - `docs/TESTPLAN.md`: the full manual test of Phases 0-6 (Parts A-I, 112 numbered steps plus the 5-point MVP checklist), the two logged sets, the evaluation run, the phase-gate checklists and a results form.
- Tests / measurements:
  - Ranks with ties and misses, HitRate and MRR by hand; the weight sets; tuning finds a groove-led owner (MRR to 1.0).
  - The replay sees nothing from later: history 0 before the first a->b and above 0 at the second; a track added later is left out; A itself is never a candidate. The report's sections are checked.
  - Run end to end on the library my tools can see: 32 tracks, no history, so the report says so.
- Notes / follow-ups:
  - Done-when ("first report from the owner's real history; presets retuned from it") is TESTPLAN H4-H6, so the PLAN box stays open until the owner's report.
  - Smart Sort orderings come with Smart Sort (Phase 7).

## 2026-11-26 · P6-12 Personal ranker v1
- What changed:
  - `matcher/Ranker`: pairs from the choice log, weighted and turned round by the outcome. A pairwise logistic loss plus a pull toward the preset (λ = 20), trained by Adam with weights kept non-negative.
  - The learnt weights are scaled to the preset's sum, then blended with α = n/(n+200). Stored in `matcher_models` "personal-v1".
  - `Weights` gains the three interaction terms; the scorer adds them, and they are 0 in the presets.
  - A request can carry its own weights. `MatcherService` uses them, and `scoreOne` does too.
  - App:
    - loads the model at start and blends it into the current preset for every suggestion;
    - logs the model version with each choice;
    - trains at exit when there are new choices.
  - New window: Options > Track Matcher log > "What you care about", with bars for the weights in use against the preset, the α, TRAIN NOW and RESET.
- Tests / measurements:
  - Synthetic-log check (done-when): a synthetic owner who cares about groove, vocals and tags (unlike the Balanced preset) over 1,500 impressions (13,500 pairs). The weight ordering comes back with Spearman 0.99 (the preset's is 0.34), groove > vocal > tags at the top, and every weight ≥ 0.
  - With 3 impressions the weights move under 0.1 from the preset.
  - Training time (done-when): 10,008 pairs in 65 ms (Release).
  - Also tested: pairs and their weights per outcome, blending (α 0 / 0.5 / 0.9), the scorer's interaction terms, the stored model (versions, reset), and the care view.
- Notes / follow-ups:
  - No easy negatives (see MATCHER_SPEC §7.2 as built).
  - The model learns relative to whichever preset was selected when it trains; it is blended into whichever preset is selected at suggestion time.
  - The Phase 6 gate's "the ranker beats Balanced" needs real logged sessions and the evaluation tool (P6-13).

## 2026-11-26 · P6-11 Choice logging + thumbs
- What changed:
  - `matcher/ChoiceLog`: x(A, B) is the 11 features plus 3 intent interactions (14 values, null when missing). It stores the `choice_log` rows (the table was already in schema v2) and exports CSV (one row per shown track) and JSON.
  - Each suggestion now carries its energy delta. A result remembers its request. `MatcherService::scoreOne` scores a chosen track that wasn't in the list.
  - `app/ChoiceTracker`, the outcomes: 60 s played = mixed; replaced before that = ejected; thumbs up/down go to the last impression heard.
  - App:
    - An impression is logged when a library track goes on the idle deck while the other deck plays (not during Automix), with the shown list for that A.
    - The `'` / `Shift+'` keys (bound earlier but unhandled) and new check/cross buttons in the Next Track panel give the thumbs.
    - Options > Track Matcher log: on/off (kept in the settings), export CSV/JSON, delete (asks first).
    - Ids are handed out by the app so the writes stay in the background.
  - `tools/check_choice_export.py` checks an export with pandas.
- Tests / measurements:
  - x(A, B) per intent, and the shown_json round trip (nulls kept).
  - Done-when check: a session of 3 loads gives the right rows. One was replaced after 30 s (ejected); one played 70 s and got thumbs up, then down (the last one counts); one was not from the list (no rank, scored on the spot). A load with logging off writes nothing.
  - Exports: CSV quoting and JSON escaping; delete clears the log.
  - pandas 2.2.1 reads both exports: 6 rows in 2 impressions, one chosen per impression, all 14 dimensions.
  - The panel's buttons call the thumbs.
- Notes / follow-ups:
  - Model version is "rules" until P6-12's personal ranker.
  - "Mixed" counts any play of the deck, even with its fader down.

## 2026-11-25 · P6-10 Matcher v2 features
- What changed:
  - `util::mixRegions`: the mix-in region (32 beats from the MIX IN, else the first phrase) and the mix-out region (32 beats before the MIX OUT, else before the outro phrase, else before the end), shared by analysis, matcher and app.
  - Analysis version 8: the phrase step also stores the intro and outro regions' sound vectors (`track_embeddings`).
  - Matcher:
    - Each candidate gets its regions' energy (from the energy curve, computed when the matcher runs, so mix points count at once), intro/outro sound, vocal_intro/outro and phrase lengths.
    - Vocal clash: `1 - 0.8 x vocal(A out) x vocal(B in)`.
    - Mixability: intro and outro quality from length, sparseness and vocals.
    - B is judged over its mix-in region. A uses whole-track values until its playhead enters its mix-out region, then that region's energy and outro sound.
  - App: tells the matcher whether A is in its outro, and the change triggers new suggestions.
  - Scorer: reasons are now sorted by index rather than by copying strings. Scoring 5,000 candidates had crept to 27-28 ms against the 30 ms budget; it is now about 24 ms.
- Tests / measurements:
  - The regions from mix points, phrases and the ends.
  - Vocal clash and mixability values and reasons.
  - Done-when check: before A's outro the peak-energy B ranks first; once A is in its outro, the low-energy B that sounds like A's outro ranks first.
  - A vocal clash and a short intro rank lower. The trigger fires when A enters its outro.
  - Loaded from the library: regions' energy 0.2 and 0.8 from the curve, MIX OUT used, phrase lengths, vocals and the outro vector.
  - The analyzer makes the intro/outro vectors.
- Notes / follow-ups:
  - The intro/outro sound vectors come from the analysis's phrases. Edited phrases or mix points change the regions' energy at once, but the sound vectors only after the next analysis.
  - The library is analyzed once more (version 8).
  - Debug only: the Code Beat evaluation budget is now 1000 ms (Release stays 200 ms). The starter-examples test hit 200 ms in unoptimised builds on a busy machine, in a different example each run. The endless-loop test pins 200 ms.

## 2026-11-25 · P6-09 Vocal presence
- What changed:
  - `app/VocalPresence`: the vocal stem's level per 0.1 s window, cached as `vocal.json` beside the stems. A window counts as vocal above -40 dBFS and within 18 dB of the track's loud vocals (95th percentile), so separation bleed and instrumentals read as no vocals.
  - Per phrase: the share of vocal windows. `track_features.vocal_intro` / `vocal_outro` are the first and last phrase's; the columns were already in schema v2.
  - When it runs:
    - the stem service writes `vocal.json` after each separation and reports which track finished, and the app then stores that track's intro/outro;
    - a separated track loaded on a deck;
    - after a phrase edit;
    - once at start for separated tracks that have none yet.
  - The waveform draws a magenta strip per phrase along its top (stronger with more vocals, "VOX" from half up).
- Tests / measurements:
  - Curve from a vocal stem: sung windows read at the sine's RMS level and bleed at -50 dB.
  - About 40 active windows for 4 s of singing. An instrumental's -48 dB bleed reads as none.
  - Per phrase: 0, 0.75 and 0.25 as built. Intro/outro come from the first and last phrase.
  - `vocal.json` is made once and read back (to 0.1 dB).
  - Storage creates the row when missing, keeps the analysis columns, and survives the analysis writing its features later. The stem service writes `vocal.json` after a separation.
- Notes / follow-ups:
  - Only separated tracks get vocal presence. The owner's real tracks aren't checked yet; none has been separated in my test cache.

## 2026-11-25 · P6-08 Mix points
- What changed:
  - MIX IN / MIX OUT per track, stored as `cues` rows of kind MixIn / MixOut (already in the schema). Set at the bar nearest the playhead: Alt+X / Alt+C on deck A, Alt+, / Alt+. on deck B, and Alt+Shift clears. Also from the waveform's right-click menu at a bar.
  - They show on the zoomed waveform as a green IN flag and a red OUT flag.
  - Auto plan: a MIX OUT starts the transition there, as long as fits before the end (4 bars at least). A MIX IN is where the incoming track comes in. The reasons say "your MIX OUT / MIX IN".
  - Automix:
    - A saved pair transition still wins; next the Auto plan with the points; then its own style from the MIX OUT.
    - The first track starts from its MIX IN, and the next one is cued at its MIX IN when there's no plan.
  - Fixed an Automix bug from P4-19: it re-decided the mix-out every tick and dropped a planned start once it was within 8 beats, so planned (saved or Auto) starts fell back to "32 beats before the end". It now decides once per transition, when it asks for the plan.
- Tests / measurements:
  - Done-when check: Automix plays two tracks with A's MIX OUT at beat 48 (its default would be 64) and B's MIX IN at beat 16. A starts from its MIX IN (within 1 sample), the transition starts at A's beat 48, and B comes in from beat 16.
  - Regression test: a planned transition at beat 40 starts at 40.
  - The Auto plan takes the MIX OUT and MIX IN, and a late MIX OUT gives a 4-bar transition.
- Notes / follow-ups:
  - Auto's own choice without points still uses its 4-bar lines, not the P6-06 phrases.
  - Not tried in the app by the owner yet.

## 2026-11-25 · P6-07 Smart cues
- Owner decisions:
  - Suggestions show on empty pads and as dashed flags on the waveform.
  - Answers are kept in a library table (schema v5 `cue_feedback`).
- What changed:
  - `app/SmartCues`: every phrase start is a candidate (START, DROP, RISE, BREAK, OUTRO or PHRASE), with a rule score and 9 features.
  - A logistic regression learns the owner's habit from every track they cued or answered. It trains on a background thread at start and after every 5 answers, and counts once it has 12 cued and 12 not-cued examples. The score is then half rule, half model.
  - Up to 8 suggestions, at least 0.35, skipping set cues and rejected ones, on the empty pads A-H in time order.
  - UI: a suggested pad reads "A ? DROP" (dimmed in its colour) and a dashed "A?" flag marks it on the waveform. Pad = take it as a hot cue named by its reason; Shift+pad = reject. The pad menu has take all / reject all (on what is shown at that moment).
  - Every answer goes into `cue_feedback` and is logged with the running acceptance rate. The status overlay shows the rate and whether the habits are learnt yet.
- Tests / measurements:
  - Candidates and reasons on a typical track; suggestions skip set and rejected cues and keep time order; a flat track only gets START; pad assignment.
  - The model learns an owner who cues breaks rather than drops: break p > 0.8, drop < 0.3, and the break then outranks the drop.
  - Examples are gathered from library cues and answers (unlabelled tracks are left out); answers are stored and counted.
  - Acceptance rate: no answers yet, so it starts at 0 of 0. It is logged as the owner answers.
- Notes / follow-ups:
  - Not tried in the app by the owner yet.
  - A pad showing a suggestion takes the suggestion, not the playhead; reject it first to cue the playhead on that pad.
  - Full suites: Release 664/664. Debug 669/670: once, the P5-09 code deck test counted one slow pattern query (over its 50 ms Debug limit) under the suite's load. Kick timing was still exact (0 samples) and it passes alone. It is an existing timing-sensitive check, not touched here.

## 2026-11-25 · P6-06 Phrase detection
- Owner decisions:
  - Evaluate on a generated set now, plus the owner's tracks once their markers are corrected in the app.
  - Phrases get their own library table (schema v4).
- What changed:
  - `analysis::detectPhrases`: per-bar chroma, band levels and onset density; a bar self-similarity matrix and Foote novelty (8-bar checkerboard); a DP for phrases of 8/16/24/32 bars (4 at a cost); energy 0..1 per phrase. Starts are stored in seconds. Analysis version 7 (every track is analyzed again once).
  - Library: schema v4 `phrases` and `library::PhraseRepository`. Analysis writes a track's phrases only when the owner hasn't edited them.
  - App: phrase lines with their bar count, and an energy strip, on the zoomed waveform. Right-click to start a phrase at the nearest bar, move the nearest line here, remove it, or go back to the analysis (which re-analyzes the track). Edits are saved as the owner's (`app/PhraseEdit`).
- Tests / measurements:
  - Evaluation set: 40 generated tracks with known sections, 331 boundaries. Hard cases on purpose: hat patterns changing every 4 bars, snare fills, 4-bar extensions, chord-only changes.
  - Result on the bar: F 0.82 (P 0.77, R 0.88; 292 hits, 380 found). Every hit is on the exact bar, so within a bar gives the same F. Recall after a 20-bar section is weakest at 9/16; after 36 bars it's 7/7.
  - Parameters were tuned on 30 other seeds (best F 0.82 there), not on the evaluation set. Speed: about 1000x real time.
  - Also tested: the writer keeps edited phrases, the analyzer runs on the beat analyzer's grid, and the edit functions (add, move, remove, bars from the grid).
  - The owner's edited tracks: hidden test `[.phraseeval]` (reads the library, changes nothing). It reports nothing yet because no track has been edited.
- Notes / follow-ups:
  - Phrases use the grid the analysis finds. A track whose grid the owner locked or moved may need its phrases corrected by hand.
  - Auto transition (P4-16) still uses its own 4-bar lines. Using phrases there is P6-08 (mix points).
  - Not checked on the owner's tracks yet.

## 2026-11-25 · P6-05 Drum Capture + Drum Swap
- Owner decisions:
  - Single mode plays one slot at a time, and the slot playing again brings the drums back; multi layers the loops.
  - The slots are kept across runs.
- What changed:
  - `Deck`: 8 swap slots read in place of the drums stem, on the deck's beatgrid from the bar each loop started on. The drums stem's level, mute, solo and FX send apply to them. Switching is a 4 ms per-sample crossfade.
  - Engine: `SetSwapLoop` (registry-owned loops), and `DrumSwap` with Single, Layer and Off, queued as a `Swap` action. It fires 4 ms plus key lock's read-ahead before the next downbeat, so the fade ends on the bar. Paused, it applies at once. `DeckState` gains swapLoaded, swapActive and swapQueued.
  - App: `DrumSwapBank` keeps 8 slots per deck in `Documents\Devil-DJ\DrumSwap\Deck A|B` (24-bit WAV and bank.json), reloaded at the device rate. `captureDrums` takes 4/8/16/32 beats of the drums stem from the bar at or before the playhead. A Beat Maker pattern is rendered as a seamless loop at the deck's tempo (shared `beatRenderOptions`).
  - UI: a DRUM SWAP pad mode, picked from the mode menu. A pad swaps on the next bar and shows NEXT while waiting; Shift+pad captures with the set length. Right-click a pad to capture 4/8/16/32 beats, take a Beat Maker pattern A-H, clear the slot, switch single/multi, set the Shift+pad length, or bring the drums back. "+" on the mode button means multi.
- Tests / measurements:
  - Playing, the fade runs from sample 95808 to 95999 against the bar at 96000. With key lock, the stretched output crosses the fade's midpoint at 95904, exactly 2 ms before the bar.
  - No click: the largest sample-to-sample step through swapping in and out is 0.0034, where a cut would be 0.18.
  - The loop's position follows the grid within 4e-8. Also tested: single, layer and off; presses before the bar; empty slots; no stems; loops handed back; a new track keeping the bank but playing its own drums; no audio-thread allocation (Debug).
  - The bank survives a restart, is resampled at another device rate, and can be cleared. Capture starts on the bar.
- Notes / follow-ups:
  - Not checked by ear in the app yet.
  - A seek between pressing and the bar keeps the queued swap at its bar position.

## 2026-11-25 · P6-04 Stem playback
- What changed:
  - `engine::StemBuffer` (4 stems, 16-bit stereo at the device rate) and `engine::loadStems` (the cache's FLACs resampled to the track's rate and length, plus peaks for the view). `BufferRegistry` owns stems like tracks.
  - `Deck` mixes the stems where it reads: each read head reads the four stems with a gain each, so loops, scratch, slip, reverse and key lock work unchanged and the stems stay in sample-exact step. Level, mute, solo and FX send per stem, ramped over 20 ms. At the defaults the deck reads the track itself (bit-exact).
  - Stems with the FX send off go to a dry output, through a second stretcher with key lock and their own strip (the channel's trim / EQ / filter). They skip color FX, pad FX, release FX and the FX units.
  - `dsp::Resampler` reads 16-bit data. New engine commands `LoadStems` and `SetStem`, and stem fields in `DeckState` (ARCHITECTURE §3.2-3.8 updated).
  - App: `StemDeckLoader` loads a deck's stems in the background when its track has them, or when a separation of it finishes. `ui::StemStrip` adds DRUMS / BASS / OTHER / VOCALS / WAVE on each deck: click mutes, Shift+click solos, drag or wheel sets the level, Ctrl+click is 100 %, right-click toggles the FX send. The buttons are dimmed without stems. WAVE draws four stem lanes in the waveform.
  - Keys: Alt+Q/W/E/R (A) and Alt+U/I/O/P (B) mute; with Shift, solo. Alt+A/S/D/F and Alt+J/K/L/; toggle the FX send; Alt+Z / Alt+M reset (KEYMAP.md).
- Tests / measurements:
  - Defaults are bit-exact to the plain deck. Mute, solo, level, the dry output, loops and the engine's FX routing all match references within 1e-6. Mute ramps without a click.
  - Key lock: the dry output's envelope follows a key-locked reference, correlation above 0.98 at zero lag.
  - The engine releases late stems at once and a deck's stems with its track. Also tested: the loader, the deck loader's cancel and supersede, and the stem buttons.
  - CPU, 2 decks x 4 stems with key lock, one muted stem on A and a dry stem on B, block 256 at 48 kHz, owner's machine: p99 0.55 ms = 10.4 % of the 5.33 ms block (median 0.32 ms). The same decks on their tracks: p99 7.8 %. ARCHITECTURE §11 budget: 60 % for 4 decks with stems on 2.
  - RAM for a 6-minute track: 138 MB track (float) + 276 MB stems (16-bit) per deck, 829 MB for 2 decks. The 8 GB target has room; the §11 table's 260 MB line is without stems.
- Notes / follow-ups:
  - The target-laptop numbers (D4) are still to measure.
  - Stems are converted to the track buffer's rate on load (sinc), so they always match the track on the deck.
  - Not checked by ear in the app yet.
  - Drum Capture and Drum Swap are P6-05.

## 2026-11-25 · P6-03 Stem separation job: HTDemucs on the CPU, stems as FLAC in the cache
- What changed:
  - `tools/htdemucs/export_onnx.py` (dev-only PyTorch venv) exports the network core of HTDemucs, without its STFT, to `build/models/htdemucs_core.onnx` (174 MB), with reference input and output. The weights are the owner's own copy: not committed and never shipped (LICENSES: weights not cleared).
  - `analysis/StemSeparator`: the STFT and inverse STFT ported from demucs; the track normalised and cut into 7.8 s segments with a quarter overlap and triangular weights; output streamed through a rolling window; "quality" adds two shifted passes. "other" is the remainder, so the four stems add back to the track exactly.
  - `InferenceOptions::fullOptimization`.
  - `app/StemService`: one job at a time on a background thread. It decodes at 44.1 kHz, separates, and writes four 16-bit stereo FLACs plus stems.json to `%LOCALAPPDATA%\Devil-DJ\cache\stems\<content hash>\`. It writes into `<hash>.part` and renames it at the end, so a cancelled or failed job leaves nothing.
  - Library right-click > Separate stems: Fast or Quality, Cancel stem jobs, and Show stems in Explorer. Progress shows in the browser's activity line and the status overlay. With no model, a message says where to put it.
  - The model is read from `Documents\Devil-DJ\Models\htdemucs_core.onnx` (copied there on the owner's machine).
- Tests / measurements:
  - One segment against PyTorch: max error 2.84e-5 on the CPU.
  - 25 s streamed (Release): fast 26 s, quality 55 s; stems sum back at -153 dB.
  - StemService on 9 s at 48 kHz: the four FLACs add back to the resampled track at -71 dB (16-bit rounding). Tests also cover no model, a decode failure, repeats, and cancel.
  - Owner's 6.6-minute track (hidden `[.stemseval]` test): 243 s on the CPU (0.61 x real time), sum -153 dB. The task's limit is -30 dB.
- Notes / follow-ups:
  - Always on the CPU: DirectML (ORT 1.24) gives wrong results for this network at every optimisation level (off by about 1e5).
  - The target-laptop timing (D4) is still open; these numbers are from the owner's current machine.
  - Shipping a stem model in a release stays open: HTDemucs's weights aren't cleared.
  - Playing the stems is P6-04.

## 2026-11-24 · P6-02 Beat tracker v2: dropped
- Owner decision (2026-11-24): drop v2 and keep v1. The evaluation was on the owner's 100 tracks, none BPM-tagged: the two agree on 89, and on 10 of the other 11 v1 gives a whole BPM where v2 is 0.5-3.5 BPM off. So v2 doesn't show itself better.
- Done by the task's own rule ("or v2 is dropped"). The analysis service and the app stay on v1; nothing is re-analysed.
- The port stays, off, so it can come back if a later model or a tagged evaluation set says otherwise:
  - `analysis/BeatThis`, with its reference tests;
  - `Options::beatModel`;
  - `tools/beatthis/export_onnx.py`.
  - The model file isn't shipped.

## 2026-11-24 · P6-02 Beat tracker v2 (part 1: the port; the evaluation is the owner's)
- Owner decision (2026-11-24): do P6-02, PyTorch installed (dev-only) to export the model.
- Licence verified at the source: Beat This! code and published weights are MIT (github.com/CPJKU/beat_this, README "License"). The authors note that some training data is copyrighted or under limited CC licences. Recorded in LICENSES.md.
- What changed:
  - `tools/beatthis/export_onnx.py` (dev-only, in `build/venv-beatthis` with PyTorch 2.15 CPU, torchaudio, beat-this, onnx, onnxruntime):
    - exports `final0` to `build/models/beat_this_final0.onnx` (83 MB, dynamic length; ONNX matches PyTorch to 3e-5). The model is not in git.
    - writes the reference data to `tests/data/beatthis`: our own 8 s synthetic clip at 22.05 kHz; torchaudio's mel filterbank; the original front-end's spectrogram; the original chunked inference's logits for the clip and for 77 s of its first 16 beats; the original post-processing's beats.
  - `analysis/BeatThis` is our own C++ port, written from the original's description and checked against that reference:
    - the front-end (STFT 1024 / hop 441, centred, reflect-padded, periodic Hann, divided by sqrt(n_fft) as torchaudio's "frame_length" normalisation does; 128 Slaney mels from 30 Hz to 11 kHz; log1p(1000 x));
    - chunked inference (1500 frames, 6-frame borders, earlier chunks kept);
    - the minimal post-processing (+-3 frame peaks with logits above 0, neighbours merged, downbeats on their nearest beat);
    - a constant beatgrid from the beats, numbered gap by gap so the 20 ms frame grid doesn't drift over long tracks;
    - `chooseGrid(v1, v2)` per track, by which grid fits more of its own beats within 25 ms (v1 on a tie, and for live bands unless v2 is clearly better).
  - `AnalysisService::Options::beatModel`: when set and loadable, the beat analyzer runs both trackers and keeps the better grid. **The app doesn't set it yet**: making v2 the default bumps the analysis version, which re-analyses the library, and waits for the evaluation.
  - The owner's evaluation (`[.eval]`) reports v1, v2 and the per-track choice side by side when the model is in build/models.
- Tests: 8 new Catch2 cases (Release and Debug).
  - Filterbank within 1.2e-5 of torchaudio's. Spectrogram within 1.1e-4. Logits within 3e-5. 77 s of chunked logits within 8e-5. Beats equal.
  - The grid: 126 BPM with jitter, missing and stray beats, the bar from downbeats.
  - The choice rules.
  - 77 s through the chunks gives 124 BPM with 100 % of beats on the grid.
  - The service's analyzer with and without v2 on 120 BPM clicks.
  - ONNX Runtime now logs errors only.
- First run on the owner's folder (Music\DJ_collection, 100 MP3s, none with a BPM tag, so no accuracy yet):
  - The evaluation now also runs both trackers on untagged tracks and lists where they disagree.
  - v1 and v2 agree within 0.5 BPM on 89 of 100, with none an octave apart.
  - On the other 11, v1 mostly says a whole BPM (128.00, 130.00, 145.00) and v2 is 0.5-3.5 BPM off it (129.47, 130.54, 143.54). For produced music that points to v1.
- Still to do (the done check): run `[.eval]` on the owner's evaluation folder with known BPMs. Then keep v2 (enable it in the app, bump the analysis version, ship the model) if it beats v1, else drop it.

## 2026-11-24 · P6-01 ONNX Runtime integration
- Owner decision (2026-11-24): ONNX Runtime with DirectML.
  - ONNX Runtime 1.24.4 is MIT, already on the approved list.
  - DirectML 1.15.4 (`DirectML.dll`) is under Microsoft's DirectML licence: not open source, but redistribution with an app is allowed, Windows / Xbox only.
  - The licence check allows it as an explicit exception (`LicenseRef-Microsoft-DirectML`); LICENSES.md has both packages.
- What changed:
  - Both NuGet packages come in as FetchContent URLs with pinned SHA-256 hashes. They are unpacked only (no CMake in them).
    - The imported target `devildj::onnxruntime` gives the headers and the import library.
    - `devildj_copy_inference_dlls(<target>)` copies `onnxruntime.dll`, `onnxruntime_providers_shared.dll` and `DirectML.dll` next to Devil-DJ.exe and the tests.
  - `analysis/InferenceSession` opens an ONNX model.
    - It runs on DirectML when preferred (DirectML needs memory patterns off and sequential execution), and falls back to the CPU on any failure, keeping the reason.
    - It reports its input / output names, and runs float tensors in model order, checking element counts.
    - Errors (no model, a broken model, wrong inputs) come back as Result errors.
    - It is for analysis threads only, never the audio thread.
  - `tools/make_toy_onnx.py` writes our own 159-byte toy model, `tests/data/toy_scale_add.onnx` (y = 2x + 1 over float[1, 8]), as raw protobuf with the standard library only (no onnx package).
- Tests: 3 new Catch2 cases (Release and Debug).
  - The toy model on the CPU, and **on DirectML on this laptop** (exact results; 3 runs on one session).
  - ONNX Runtime reports version 1.24.4.
  - Errors: no model, a broken file, a wrong input count, values not filling the shape, the wrong shape.
- For later:
  - The installer (Phase 8) must ship the three DLLs and DirectML's LICENSE.txt in the notices.
  - Every real model's weight licence still needs the owner's OK before it is merged (P6-02, P6-03).

## 2026-11-24 · P5-17 Render
- What changed:
  - `app/CodeRender::renderCode(code, options)` renders N cycles offline.
    - It uses a private AudioEngine at the tempo (internal clock) and a private CodeDeckProducer on a simulated clock. That producer is ticked every ~25 ms of audio (5 blocks of 256 at 48 kHz), exactly as playback does, and its new sounds are installed the same way.
    - It renders from the first cycle line after the code is loaded (where a pattern evaluated "now" first sounds whole).
    - Events at or after the last cycle's end are dropped, so the tail has only decays and sends.
    - Sample folders' files are decoded for the render itself, because the app's sample bank may only be used from the message thread.
    - The result carries the code's error (nothing rendered), its warnings, beats per cycle (setcpb) and the loop length.
    - Call it on a thread with a big stack.
  - The CODE page has a RENDER button for the shown tab at the master tempo:
    - 4 or 8 cycles to a WAV file (24-bit, with a 2 s tail, in the Beat Maker's renders folder by default);
    - 1 or 4 cycles to the sampler as a seamless loop (no tail; the shown bank's first empty slot; named "Code <tab> <bpm>").
    - It runs on its own 16 MB-stack thread, one at a time; the result is reported under the editor.
- Tests: 3 new Catch2 cases (Release and Debug).
  - **Render vs real-time playback** of a deterministic three-part pattern (drums, a filtered saw with reverb, a sub bass with echo): 384,000 samples (4 cycles at 120 BPM) are compared with playback driven the app's way. **0 samples differ.**
  - Lengths from cycles, tempo and setcpb(3); no tail for a loop; nothing played after the end.
  - A user sample folder is decoded and heard; a code error renders nothing and says why; an unknown sound is a warning.
- Phase 5 is done except its Beta gate (owner, with outside testers).

## 2026-11-24 · P5-16 Autocomplete + help
- What changed:
  - `src/codebeat/help/reference.json` is a reference table of 85 names, written for Devil-DJ. Each has a kind (control, function, method, signal, program, hook), a signature, a line of help and a working example.
  - `src/codebeat/help/examples/` holds 15 starter patterns, our own:
    - beats: four on the floor, a house groove, euclid percussion, every-fourth-bar fills, random but repeatable hats, a broken beat;
    - melody and bass: a minor bass, chords, a filter sweep, an arpeggio, acid, a palindrome melody;
    - mixing and mood: named parts to mute, following the deck, ambient.
  - Both are embedded (`juce_add_binary_data`, `devildj_codebeat_help`) for the ui library.
  - `ui/CodeHelp`: the reference and the examples, read from the embedded data. `completionsAt(text, caret, sounds)` offers:
    - in a string: the sound names (the bank's built-ins and sample folders), or the scale names after ":";
    - after ".": the methods and controls;
    - elsewhere: the functions, controls, signals, program functions and hooks.
    - Matches are case-insensitive, with exact-case matches first. `wordAt()` finds the name under the mouse.
  - `CodeEditorPanel`:
    - Ctrl+Space completes: one option at once, more in a menu at the caret (with signatures, up to 40).
    - Resting the mouse on a Code Beat name for 0.45 s shows its signature, help and example in a bubble, kept inside the panel.
    - The EXAMPLES button opens a starter pattern in a new tab, saved like any buffer.
  - The app passes the sound names (`CodeSoundBank::names()`) each time completion is asked for.
- Tests: 5 new Catch2 cases (Release and Debug).
  - The reference covers every name the editor colours, once each, with all fields.
  - **Every reference example (85) and every starter example (15) evaluates without error, the starters play, and every sound they name exists in the sound bank.**
  - Completion in strings, after a colon, after a dot and elsewhere, in comments, with no match; `wordAt`.
  - The panel completes a single option at the caret, in code and in a string; hover help shown, hidden and kept in view; the examples button.
  - One reference example was fixed by these tests: `seed()` takes a number, not a pattern.
- Owner (the done check): Ctrl+Space in code and in a string, hover over `every`, open a few examples and play them.

## 2026-11-24 · P5-15 Active highlighting
- What changed:
  - `codebeat/PreTokenizer` (C++, CODEBEAT_SPEC §8.3): before evaluation, every string literal in argument position (after `(`, `,` or `[`) becomes `__mini("...", <offset>)`. The offset is where its text starts in the buffer, counted in characters as the editor counts them, so UTF-8 is handled.
    - It covers "...", '...' and backtick literals without `${}`; escapes are kept as written.
    - Left alone: comments, object keys, assignments / comparisons / case labels, templates with `${}`, unclosed strings.
    - No line is added. `originalColumn()` takes the inserted characters back out of an error's column.
  - `mini.js`: `MiniString extends String`, so every string method still works, and it carries its offset. The parser adds it, so atoms carry their places in the buffer. `prelude.js` defines `__mini`, and `play()` accepts editor strings as patterns.
  - `CodeEvaluator` pre-tokenizes the code. An error with its own place (a MiniError's `index`, now read by JsRuntime as `sourceIndex`) is reported at exactly that line / column. Other errors' columns are mapped back to the code as typed.
  - `CodeDeckProducer` keeps each pushed event's code ranges with its start and end samples (whole length; pruned a second after they end; at most 4096). `highlightsAt(sample)` returns what sounds then, sorted and unique.
  - `CodeEditorPanel::setHighlights(tab, ranges)` draws lit ranges in an overlay: a green wash and underline, line by line for a range over a line break, only on its own tab.
  - MainComponent lights what is heard now: the engine's sample clock less the output latency, in the evaluated tab, from the app's timer.
- Tests:
  - 3 pre-tokenizer cases: offsets, what's left alone, character counting, lines, column mapping.
  - **Done check**: `s("kick snare hat*2")` on the producer at 128 BPM, sampled every 1/12 cycle through two cycles. kick (3-7) is lit in the first third, snare (8-13) in the second, hat (14-17) in the last; nothing else, never two at once.
  - The editor's lit rectangles: on the right characters, on their own tab only, over a line break, past the end, cleared.
  - Exact error places after rewritten strings, a mini-notation error at its own character (line 2, column 9), and strings still working as strings.
  - 1 node test (120 in total): editor strings act as strings, and atoms, scale names and control values carry their places.
- Owner: watch the highlight follow a pattern in the app (Ctrl+Enter on the starter).

## 2026-11-24 · P5-14 Keys + feedback
- What changed:
  - The keys in the code editor:
    - Ctrl+Enter evaluates the shown tab; the pattern takes over at the next cycle line.
    - Ctrl+Shift+Enter evaluates it at once.
    - Ctrl+. hushes: `hush()` at once, and the code deck's queue emptied and its voices released.
    - The evaluated text is saved first, so what plays is what is on disk.
  - Feedback under the editor, in a bar:
    - An error is marked on its line (a red band from the first character, following scrolling, on its own tab only).
    - The message shows with its place: `line 2:9  SyntaxError: ... - the last good pattern keeps playing`. The last good pattern does keep playing (P5-08).
    - Otherwise the bar shows the last result ("plays from the next cycle", "playing", "silent", the evaluator's message, the last print line) or the newest warning in amber (`unknown sound "bdd" - did you mean "bd"?`).
    - At the right of the bar is the status line: cycle, cycles per second (master BPM / 60 / beats per cycle), events per second, late events (producer + engine), and "too slow" windows when there are any.
  - `CodeDeckProducer::Status` carries `evaluations` and the `last` EvalResult, so the message thread sees each result once.
  - setbpm() is reported as not applied (the code deck doesn't lead the clock yet).
- Tests: 2 new Catch2 cases (Release and Debug).
  - The panel: the marker on line 2 and only on its tab, a place past the text kept inside it, no place means no marker, notes and the status line.
  - The producer status: each evaluation counted, a syntax error with line 2 while the old pattern plays, then a pattern waiting for the cycle line.
- Owner (the done check): type a pattern, Ctrl+Enter, change it, Ctrl+Enter (the swap at the next bar), make a typo (the red line and the message while the music goes on), Ctrl+. (silence), and watch the status line.

## 2026-11-24 · P5-13 Editor component
- What changed:
  - `ui/CodeTokeniser` colours the code for `juce::CodeEditorComponent`.
    - JavaScript: keywords, identifiers, the Code Beat names (functions, controls, methods), numbers, comments, operators, brackets.
    - Inside string literals (" ' `) it switches to mini-notation: sound / note names, numbers, rests (~ -) and mini operators each in their own colour.
    - It is stateless: whether a token is in a string is found from its line's start, so lines re-colour independently.
  - `ui/CodeEditorPanel`: tabs over the editor, each with its own CodeDocument (its own undo).
    - Line numbers, monospace 15 px, our colours, tab = 2 spaces.
    - "+" adds a tab. Right-click or double-click a tab to rename or close it.
    - Typing is reported per tab.
    - It uses JUCE's `juce_gui_extra` module, part of JUCE (no new dependency).
  - `app/CodeBuffers`: the buffers in `Documents\Devil-DJ\Code`, one `<name>.js` each, plus `tabs.json` (order and the tab shown).
    - Files dropped into the folder show up as tabs.
    - Names are legal, unique and case-insensitive ("Code 2", "bass 2").
    - Renaming moves the file. Closing moves it, with its latest text, to `Code\Closed`; the last buffer is never closed.
    - The first start gets a starter pattern (our own).
  - MainComponent shows the editor in the CODE page (Ctrl+Tab): the editor at the left, the CODE strip at the right.
    - Buffers are saved a second after typing stops, on a tab switch, and on quit.
    - Ctrl+PageDown / Ctrl+PageUp switch tabs.
  - Keys (KeyboardController): typing in the code editor, only the CodeBeat context's keys are shortcuts. Those are Ctrl+Enter, Ctrl+Shift+Enter, Ctrl+., Ctrl+`, Ctrl+PageUp / PageDown, Ctrl+Space, and Ctrl+Tab (new, to leave the editor). No deck key ever fires while typing (Z, Enter ... are text). Other text fields are unchanged: no shortcuts.
- Tests: 7 new Catch2 cases (Release and Debug).
  - Buffers: the starter, and a restart keeping text (umlaut and Korean), order, names and the tab shown; legal / unique names, outside files picked up; closing into Closed, the last one kept.
  - Tokeniser: token sequences for mini strings, a comment, a block comment with a quote in it, a template string, an escaped quote, and lines inside a multi-line program.
  - Panel: tabs, typing reported for the right tab, per-tab undo, wrap-around switching, add / rename / remove, clicks after a removal.
  - Keys while typing: the code keys work, deck keys don't, other text fields are unchanged.
- Evaluating with those keys (and the error marker, status) is P5-14.

## 2026-11-24 · P5-12 Code deck channel
- What changed:
  - Engine:
    - Mixer channel 6, `kCodeDeckChannel` "CODE" (`kMaxChannels` is 7; parameter ids are not stored anywhere, so nothing moves).
    - The Beat Maker's voice parts are now one `VoiceModule` shape (voices, event queue, due events, scratch, echo / reverb sends). There are two of them, the Beat Maker's and the code deck's, rendered by the same `renderVoices(module, channel)`.
    - The `room` / `delay` controls feed the code deck's own reverb / echo; the echo is 3/16 of a bar (0.75 beat).
    - The channel has its strip, color FX, pad / release FX, cue, crossfader side and meter like every channel. The FX units can target it (FxTarget::CodeDeck; the FX panel's target cycle and menu include CODE).
    - `codeDeckEvents()`: the producer's queue.
    - `SetDrumSound` / `SetSynthSound` / `SetSampleSound` have a `source` (Beat Maker by default), so the code deck has its own sound tables.
    - `CodeDeckStop` (hush) drops its queued events and releases its voices.
    - The state reports `codeLateEvents` / `codeVoices`.
  - App:
    - MainComponent runs the code deck's producer (its own thread) with the sound bank on the samples folder.
    - The app timer hands it the clock and the DJ hooks (each deck's tempo, beat, bar, phrase, playing).
    - It installs new sounds into the code deck's voices: drums and synths as commands; samples decoded by the sample bank, with a retry when the command queue is full.
    - It sends `CodeDeckStop` when the code goes silent (hush).
  - UI:
    - `ui/CodeChannelStrip`: level, filter, CUE, A / THRU / B, and a status line (playing / silent, voices, late, the last warning or error).
    - It sits in a new fourth page of the bottom panel (browser -> Beat Maker -> MIX -> CODE). The page's editor area waits for P5-13.
- Tests: 2 new Catch2 cases (Release and Debug).
  - **Crossfade** with a deck playing 300 Hz on A and the code deck holding C7 (2093 Hz) on B. At the A side the deck is 0.40 and the code deck 0.0004. At the centre they are 0.28 / 0.09. At the B side they are 0.0001 / 0.12. No late events or unknown sounds.
  - The code deck's kicks are on the CODE channel only (BEATS silent, no Beat Maker voices); cue works; CodeDeckStop releases every voice.
- Not done here: there is no way to type code in the app yet (P5-13 editor, P5-14 keys), so the crossfade is checked by the test, not by hand. setbpm() is reported but not applied (it needs the code deck as clock master).

## 2026-11-24 · P5-11 Sound bank
- What changed:
  - `app/CodeSoundBank` maps names to sounds (CODEBEAT_SPEC §10). It is thread-safe and only lists files; decoding stays with the sample bank (P5-12).
    - Drums: kick / bd, snare / sd, clap / cp, hat / hh, ohat / oh, tom / lt / mt / ht, rim / rs, cow / cb, shaker / sh play the Beat Maker drum synths; `:n` picks that drum's n-th preset, wrapping.
    - Synths: sine / saw / square / tri / supersaw (7-voice unison) / subbass / fm play synth voices, with plain waves the code's filters shape.
    - Sample folders: any folder in `Documents\Devil-DJ\Samples` with wav / aif / aiff / flac files, sorted in natural order; `:n` picks one, wrapping, also negative. A folder wins over a built-in of the same name, so a "kick" folder plays the owner's kicks.
    - Folders are rescanned at most every 2 s when a name isn't found, so a folder copied in while playing is picked up.
    - Unknown names give a warning with the nearest name (edit distance <= 2): `unknown sound "bdd" - did you mean "bd"?`.
    - `names()` lists everything, for completion (P5-16).
  - `CodeDeckProducer` resolves each new name through the bank:
    - The event gets its voice kind.
    - A synth is one sound whatever its n, and its n is a pitch (60 + n) when no note is given; a note with no s plays the triangle synth.
    - Sounds are capped at Voices::kSounds (256), with a warning past that.
    - New sounds wait in `takeNewSounds()` for the engine to install (P5-12).
    - Unknown names: one warning each (`onWarning` and `status().warnings`); their events are counted (`unknownSounds`) and not played; the name is looked up again after 2 s.
    - With no bank set, names pass as before (the P5-09 tests).
- Tests: 5 new Catch2 cases (Release and Debug).
  - All 20 drum names and their kinds, presets picked by n and wrapping.
  - The 7 synths and their settings.
  - Sample folders: natural sort, wrap, negative n, case, a folder over a built-in, an empty folder that isn't a sound, a new folder found on rescan.
  - Warnings with and without a suggestion.
  - On the producer: drum, synth and sine events with their kinds and notes (c4 = 60, n 0 / 7 = 60 / 67), 4 sounds installed once, the unknown name warned once and its 8+ hits not played.

## 2026-11-24 · P5-10 Hot swap
- What changed:
  - `prelude.js`: a new pattern waits as `session.next` and takes over exactly at the next cycle line (Ctrl+Enter).
    - `__query` splits the window there: the old pattern up to the line, the new one from it.
    - The new pattern's events that began before the line have no onset in the window, so no half notes start.
    - A newer evaluation replaces a pattern still waiting.
  - `__endEval(now)` swaps at once for Ctrl+Shift+Enter, when the code called `hush()` (silence never waits), and for the very first pattern. The reply says `swap=cycle|now`.
  - Code without a pattern swaps nothing; errors swap nothing.
  - `__show` shows the newest pattern (waiting, else playing).
  - `CodeEvaluator::evaluate(code, swapNow)`, with `EvalResult::waitsForCycle`; `CodeDeckProducer::submit(code, swapNow)`. The keys themselves come with the editor (P5-14).
- Tests:
  - 5 node tests (119 in total):
    - The swap: a*3 to the line, then b*5 from it, exactly.
    - The same onsets for windows of 1/7, 1/3, 3/10, 1/96, 5/4 and 2 cycles, including windows that span the line.
    - No half notes from the new pattern; only the newest waiting pattern plays; a bad pattern swaps nothing.
    - Immediate swaps and hush.
  - 1 Catch2 case on the producer (Release and Debug), at 128 BPM with jittered 25 ms ticks:
    - With Ctrl+Enter, kicks on beats 0-7, then hats every half beat from beat 8 (the cycle line). Each sample is exact, nothing doubled or missed, no hat before the line and no kick after it.
    - With Ctrl+Shift+Enter, the hats start at the first grid point after what was already sent (before the line), and no kick follows them.

## 2026-11-24 · P5-09 Pattern bridge + scheduler
- What changed:
  - `app/CodeDeckProducer` runs on its own thread (a juce::Thread with a 16 MB stack), which owns the CodeEvaluator. Every 25 ms (or at once when code is submitted):
    - It evaluates submitted code; setbpm() requests reach `onEvaluated`, and setcpb() takes effect.
    - It takes the next exact window of beats up to 100 ms ahead (the shared ScheduleCursor) and turns it into cycles (beats / cpb, exact).
    - It queries the pattern's onsets through the new JS `__query`.
    - Each onset becomes a `ScheduledEvent` (source CodeDeck) at `ClockSnapshot::sampleAt(exact beat)`, carrying gain / pan / speed / filters / ADSR / sends / crush / choke, with the duration from the whole and legato. Then it is pushed.
  - Sounds are numbered by name in order of first use ("bd", "bd:3", "saw"); `soundName()` maps back, and P5-11 resolves them to voices.
  - Events already in the past when they are made are dropped and counted (late). A clock jump re-anchors the cursor (counted). A query over its budget leaves that window silent (counted).
  - Jitter stats: the tick spacing (mean / max) and the lead (how far ahead of now events are made, min / max) in `status()`.
  - `prelude.js __query(bn, bd, en, ed)`: the onsets in the window, one per line: exact whole begin / end, the controls, the source places. Plain values become controls, and format characters are replaced.
  - JsLimits: the query budget is 50 ms in Debug builds (5 ms in Release), because unoptimised QuickJS is much slower.
  - Engine wiring (the code deck's queue, sounds, channel) is P5-11 / P5-12. The producer takes a push function, as the Beat Maker's does.
- Tests: 5 new Catch2 cases, all on Release and Debug.
  - **10 minutes at 128 BPM** (44.1 kHz, so a beat is 20671.875 samples), ticked every 25 ms plus 0-8 ms of jitter: 1281 kicks, every beat exactly once, worst error **0 samples**. No late, re-anchored or slow windows; lead 0-100 ms.
  - A 200 ms stall drops 2 late events. A 1.5 s stall re-anchors once. Nothing is ever pushed for a past moment or twice.
  - Every control reaches its event field. Sound names. Durations with legato. setcpb(3) gives one kick per beat.
  - Bad code keeps the last pattern playing, with its error; hush stops; there is nothing before any code.
  - On its own thread in real time (logged): 1.5 s gives 56-59 ticks (mean 25-27 ms, max 28.6 ms), lead 75-99 ms, 0 late.
  - One new node test for `__query` (114 in total).

## 2026-11-24 · P5-08 Evaluation
- What changed:
  - `js/codebeat/prelude.js` puts the language on globalThis: constructors, controls, signals, `run`, `euclid`, the note and scale helpers.
    - Program functions: `play(pattern)` / `play(name, pattern)` (named slots, all stacked), `mute` / `unmute` (kept across runs), `hush()`, `setbpm(20-300)`, `setcpb(1-16)`.
    - DJ hooks: read-only, frozen views `deckA`..`deckD` `{ bpm, key, keyName, beat, bar, phrase, playing }` and `master { bpm, beat }`.
    - The session runs `__beginEval` / `__endEval` / `__abortEval`. `__endEval` picks the new pattern (play() slots, else the completion value, a pattern or a mini-notation string). It test-queries cycles 0-2 and only then makes it the playing one, so errors that only show when the pattern runs (a bad control value, a broken function) are caught while the old pattern plays.
    - Code with no pattern (e.g. only `setbpm(128)`) keeps the last pattern playing and says so.
    - `Error.stackTraceLimit = 64`, so a mini-notation error still reaches the user's line.
  - `codebeat::CodeEvaluator` (C++):
    - It loads the prelude, then evaluates the whole buffer as one block, so `const` can be written again next time.
    - The completion value is kept through the new `JsRuntime::evalScript(..., keepAs)`.
    - `EvalResult` holds: ok / error / line / column (first-line columns corrected for the block), timed out / out of memory, changed / playing / slots / muted, bpm / cpb requests, a message, and the print() lines.
    - `setDj(DjHooks)` passes the DJ hooks in (strings escaped). `show(begin, end)` and `beatsPerCycle()` are for tests and the console.
  - Tests: the QuickJS ones run on a shared 16 MB-stack helper thread (`tests/codebeat/BigStack.h`).
- Tests:
  - 9 node tests (113 in total): the API, completion values, slots / mutes / hush, no-pattern code, errors never replacing the pattern, setbpm / setcpb, the DJ hooks, and user code shadowing API names.
  - 5 Catch2 cases, all on Release and Debug, cover good code (5 kinds), bad code and first-line columns:
    - bad code: a syntax error (line 2), a TypeError (line 3), a mini-notation error (line 1), a bad control value caught by the test query, a broken function inside the pattern (line 2), an endless loop, a thrown string. In each case the last good pattern keeps playing.
  - Also hush / mute / no-pattern code / setbpm / setcpb / an out-of-range bpm, and the DJ hooks with print().

## 2026-11-24 · P5-07 QuickJS integration
- What changed:
  - quickjs-ng v0.18.0 (MIT; owner approved the dependency 2026-11-24) comes in through FetchContent.
    - Only its `qjs` library is built: no quickjs-libc and none of its executables (EXCLUDE_FROM_ALL).
    - `CMAKE_POLICY_DEFAULT_CMP0091 NEW`, because its CMake 3.10 minimum would otherwise build it with /MD against our static runtime.
    - Its own warnings are silenced.
    - Listed in the LICENSES.md manifest; check_licenses passes.
  - `codebeat/JsRuntime` is a plain static library (no JUCE code): one runtime and one context per instance.
    - Limits: memory 64 MB, JS stack 1 MB (4 MB in Debug, whose C frames per JS call are far bigger), and per-call time budgets (eval 200 ms, query 5 ms) through the interrupt handler.
    - `evalScript` (the completion value), `evalModule` (settles the module's promise), `callGlobal(name, numbers)`.
    - Errors come back with their message and line / column (from the stack), and flags for timed out / out of memory.
    - `print()` lines are kept for the console (the last 1000).
    - Thread-confined (asserted); the code-deck thread needs stackBytes + 1 MB of stack.
  - The pattern language (js/codebeat/*.js, not the tests) is embedded with `juce_add_binary_data`.
    - `import` resolves only those files, by plain name ("mini.js", "./mini.js").
    - Anything else is refused: system modules, paths, drive letters, "..".
- Tests: 6 cases, 91 checks, all on Debug and Release.
  - Completion values and errors with their lines.
  - No std / os / require / process / fetch / timers. Imports of os, std, paths, win.ini and a test file are refused, and so is dynamic import.
  - An endless loop is stopped after 200 ms, also inside try/catch and in a module; a spinning query after 5 ms; the runtime stays usable.
  - 16 MB memory exhausted gives an out-of-memory error and then recovers; endless recursion gives a RangeError.
  - print() lines are collected and capped.
  - Every library file is embedded. Fractions, mini-notation, controls, signals and every() run inside QuickJS on a 16 MB-stack thread, and a mini-notation error reaches C++ with its message.
- Note for P5-09: the code-deck thread must be created with a large stack (juce::Thread's stack size), at least stackBytes + 1 MB.

## 2026-11-24 · P5-06 Signals
- What changed:
  - `js/codebeat/signals.js`: continuous patterns, all in [0, 1] over one cycle.
    - `sine`, `cosine`, `saw`, `isaw`, `tri`, `square`.
    - `rand` (seeded white noise), `irand(n)` (patterned n), `perlin` (seeded random values at each whole cycle, smoothstep between).
    - A `signal(f)` constructor.
    - A signal answers a query with one event (no whole, the part is the query) valued at the query's begin. Used as a control, each event takes the value at its own start.
  - Methods `range(lo, hi)` (patterned bounds) and `segment(n)` (n discrete samples per cycle, with wholes).
  - Randomness uses the pattern's seed (`.seed(n)`), so the same seed gives the same values.
- Tests: 10 new (104 in total).
  - Each shape at quarter points and periodic over positive and negative cycles; every signal stays in [0, 1].
  - range and segment.
  - The spec's `s("hat*8").gain(sine.range(0.4, 1))` example checked value by value.
  - rand: seed determinism, and a mean of 0.5 +- 0.03 over 4000 samples. irand: every value is reached. perlin: smooth (steps of 1/100 cycle move it less than 0.03, continuous across the cycle line).
  - Signals with fast / slow / early / add.

## 2026-11-24 · P5-05 Transformations tier 1
- What changed:
  - `js/codebeat/transforms.js` adds these as Pattern methods; numeric arguments may be patterned:
    - time and cycles: `every(n, fn)` (cycles where cycle mod n = 0), `whenCycle(pred, fn)`, `iter(n)`, `palindrome()`, `ply(n)` (via a new `squeezeJoin`), `hurry(f)`;
    - layering: `superimpose(fn)`, `layer(...fns)`, `off(t, fn)`;
    - randomness: `degradeBy(p)` / `degrade()`, `sometimesBy(p, fn)` / `sometimes` / `often` / `rarely`, `seed(n)`;
    - structure: `struct("x ~ x x")`, `mask("1 0 1 1")`, `euclid(k, n, r)`;
    - arithmetic: `add` / `sub` / `mul` / `div` (on numbers; on a control object's note, else n; or field by field), `scale("C:minor")`;
    - new functions `run(n)` and `euclid(k, n, r)`.
  - Random choices are seeded by the hash of (seed, a salt from the call's text and chance, the event's start). The same code gives the same choices, and two different calls choose independently.
  - `js/codebeat/scales.js`: the 13 scales of §5.4; the root defaults to octave 3; negative and over-the-octave degrees wrap.
  - Mini-notation: `:` may also join a name ("C:minor"), so scale names work inside patterns like `"<C:major F:major>"`.
- Tests: 19 new (94 in total, no todo left).
  - The last two §3 rows, `every(2, rev)` and `s("kick").off(1/8, x => x.gain(0.5))`, now pass.
  - Every transform is covered, including the shares of the random ones within +-7 % over 640 events.
  - All 13 scales are checked.
  - A chain of transforms queried in 1/5-cycle windows gives exactly the onsets of one 8-cycle query.

## 2026-11-24 · P5-04 Controls
- What changed:
  - `js/codebeat/controls.js` has every control as a function and as a method, with structure from the left and fields merged (the later one wins).
    - The controls: `s` / `sound`, `n`, `note`, `gain`, `pan`, `speed`, `lpf` / `cutoff`, `hpf`, `resonance`, `attack` / `decay` / `sustain` / `release`, `legato`, `room`, `delay`, `crush`, `cut` (choke group), `bank`.
    - Arguments may be values, patterns or mini-notation.
  - Note names become MIDI numbers: c3 = 48, a4 = 69, `#` / `s` sharp, `b` flat, several allowed, octave 3 by default; MIDI numbers (also fractional) pass.
  - Values are kept inside the §5.6 ranges: gain 0-1.5, pan 0-1, speed +-4, filters 20 Hz-20 kHz, crush 1-16 ...
    - Anything that isn't a number (or a whole number where one is needed) is a `ControlError` naming the control: `gain needs a number, got "loud"`.
  - Plain mini-notation takes controls too: words become `s`, numbers `n`. So `mini("kick hat").gain(0.5)` works, and `"bd:2"` keeps its sample number.
- Tests: 9 new (75 in total, 2 todo for P5-05 transforms).
  - Every control and alias, and note names with their edge cases.
  - Clamping, the error messages, merging and chains, patterned controls keeping the left's structure, and source locations carried.
- The §3 `off` row now needs only `off` itself (P5-05).

## 2026-11-24 · P5-03 Mini-notation parser
- What changed:
  - `js/codebeat/mini.js`: a hand-written tokenizer and recursive-descent parser for the §4.1 grammar.
    - Sequences, rests `~` / `-`, `[ ]`, `< >`, `,`.
    - `*` / `/` with a number or a [pattern], `!n` and a bare `!`, `@` weights, `?` / `?p` (seeded), `(k,n,r)` euclid with patterned arguments, `:n` making `{ s, n }`.
    - Numbers (including `.5` and `-1`) are values; words allow `#`, `_`, `.` and letters of any alphabet.
  - Each atom's event carries `{ start, end }` in the string, plus the literal's offset (an editor string-literal object works too).
  - Errors are a `MiniError` (a SyntaxError) with a short message, the column, and the buffer index for the editor, e.g. `column 4: unexpected ")" - did you forget "("?` and `missing "]" for the "[" at column 3`.
  - Loading mini.js makes every string given to a pattern function mini-notation.
  - `js/codebeat/euclid.js`: Bjorklund, written from the algorithm's description; rotation; negative pulses invert.
  - `js/codebeat/random.js`: a deterministic 32-bit hash of (seed, salt, exact time) -> [0, 1).
    - Each `?` is salted by its string's text and its number in the string, so moving code keeps its randomness, and different strings don't drop together.
  - `pattern.js` gains `compress(begin, end)` and `timecat` (weighted steps).
- Tests: 26 new (66 in total, 2 todo for P5-04 / P5-05).
  - Every §4.2 row.
  - Bjorklund (3,8), (5,8), (7,16), (4,12), the edges, and the onset count for every k <= n <= 24.
  - Nesting, patterned factors, modifier chains, words, and source locations with offsets.
  - 17 error messages with their columns.
  - The hash's spread (10 buckets within +-15 %).

## 2026-11-24 · P5-02 Pattern core
- What changed:
  - `js/codebeat/event.js`: `Event{whole, part, value, context}` (frozen).
    - The onset test (§2), and withSpan / withValue / withContext.
    - Combined source locations, and a readable `show()`: "a [0, 1/2)", "a [0, 2) part [1, 2)", "a ~[0, 1/4)" for signals.
  - `js/codebeat/pattern.js`:
    - `Pattern(query)` over `State{span, controls}`, with queryArc, `onsets`, splitQueries.
    - withQuerySpan / withQueryTime / withEventSpan / withEventTime / `withTime`, `fmap` / withValue, filters.
    - `appLeft` / `appRight` / `appBoth`, and `innerJoin` / `outerJoin`.
    - `fast`, `slow` (0 is silence, negative reverses), `early`, `late`, and `rev` (per cycle; long events reflected whole).
    - `pure`, `silence`, `stack`, `slowcat` / `cat` (each pattern sees its own cycles in turn), `fastcat` / `seq`, `lift2`.
    - Patterned arguments through `patterned()`: the argument picks the value per event, and the structure stays the changed pattern's.
    - Strings become patterns through a hook that the mini-notation parser (P5-03) will fill.
- Tests: 25 new (40 in total in js/codebeat), plus 2 todos.
  - Every §3 row that needs only the core: pure, fastcat, slowcat, stack, fast, slow, rev, early.
  - The two todo rows need later tasks: `every` (P5-05) and `s().off` (controls P5-04, off P5-05).
  - Also covered: cross-cycle and zero-width queries, nesting, fractional / zero / negative factors, the three app forms, patterned fast / early, contexts carried, and determinism.
  - Windows of 1/7 cycle add up to the whole 4-cycle query with no gaps or doubles.

## 2026-11-24 · P5-01 Fraction + time spans
- What changed:
  - `js/codebeat/fraction.js`: exact rationals on plain numbers (no BigInt).
    - Always normalised and frozen.
    - add / sub / mul (cross-reduced) / div / neg / abs, compare (exact even past the cross-multiplication range), min / max.
    - Exact floor / ceil (no float division), sam / nextSam / cyclePos.
    - `fromNumber(x, maxDenominator)` by continued fractions, for clock positions and typed decimals.
    - `parse` for "1/3", "0.1" (exactly 1/10) and "1.5e-1".
    - `F()` accepts fractions, numbers, strings, [n, d] pairs and the editor's string literals.
    - Any result that would leave the safe-integer range throws a RangeError instead of drifting.
  - `js/codebeat/span.js`: [begin, end) spans.
    - duration, midpoint, contains, spanCycles (split at whole cycles), wholeCycle, cyclePos.
    - withTime / withEnd / withCycle (ends kept in order, so a reflection works for rev).
    - intersection: touching spans don't overlap; a zero-width span inside or at the begin of another does, for point queries.
  - `package.json` (`"type": "module"`, for node only).
- Tests: 15 node tests (`cd js/codebeat; node --test`), also run by ctest as `js.codebeat` when Node.js is found; CI installs Node 20.
  - 96,000 steps of 1/96000 sum to exactly 1.
  - Overflow throws.
  - Every n/d with d <= 200 round-trips through `fromNumber`.
  - Span splitting leaves no gaps.

## 2026-11-23 · P4-21 Spotify playlist import
- What changed:
  - `app/SpotifyApi` reads the owner's playlists (`/v1/me/playlists`, following `next`) and each one's tracks (title, artists, album, duration, ISRC; local files and episodes are skipped). It waits on 429 (Retry-After, 1-30 s) and refreshes the token once on 401. Only track lists are read: no Spotify audio is ever streamed or cached.
  - `app/PlaylistMatch` matches each track to the library by name and duration:
    - Titles are split into a base and a version (remix / edit / dub / VIP ...). Featuring credits move to the artists. Remaster and "original mix" are noise. A radio edit counts as the plain song. Accents are folded.
    - Scores combine: the same base (else word overlap of at least half), the version (a remix is not the original), artists in common, and the duration within 3 s.
    - Clearly best and >= 0.85 is matched; a close call is ambiguous (the owner picks); otherwise missing.
    - A word index with per-entry word lists, candidates scored best-overlap first with an exact early stop: 500 tracks against 20,000 in about 1.5 s (Release).
    - The plan's "ISRC tag" step is not used: the library stores no ISRC yet, so the ISRC is only kept for the report.
  - `app/SpotifyImport`: library tracks from the database (the file name for untagged ones), an import plan per playlist, a library playlist "<name> (Spotify)" (numbered if taken) from the matches, and the missing list as "Artist - Title (Album) [ISRC]".
  - `app/SpotifyImportWindow` (Options > Spotify > Import playlists...):
    - Tick the playlists (click or Space), then IMPORT, which works on a worker thread.
    - A review shows the counts, a choice box per ambiguous track (or leave it out), and the missing tracks with COPY MISSING / SAVE MISSING....
    - Then CREATE PLAYLISTS.
- Tests: 5 new cases, all run offline.
  - Splitting and normalising.
  - Fixture matching: exact, featuring, the edit vs the original, a remix of another song sent to ambiguous, a duration tie-break, accents, the radio edit, duplicates ambiguous, missing.
  - The 20k x 500 timing.
  - The API against a fake `get`: paging, 429, 401 then refresh, skipping non-tracks.
  - An import into a temporary database through the window: playlists created, a name clash numbered, the missing text.
- Owner: after signing in (P4-20), import one real playlist and check the matches, the ambiguous choices and the missing list.
- Follow-up fix: Spotify's 2026 change refuses `/playlists/{id}/tracks` (403); tracks are read from `/items` now. Apps in development mode may read only playlists the user made or collaborates on, and the window now says so.
- 2026-11-24: owner signed in with their own Client ID (D8) and imported one of their playlists successfully. Done check met.

## 2026-11-23 · P4-20 Spotify sign-in
- What changed:
  - `app/SpotifyAuth` does OAuth 2 authorization code with PKCE (RFC 7636), so there is no client secret.
    - A 64-character verifier; the challenge is base64url of its SHA-256 (JUCE's `juce_cryptography`).
    - The authorize URL carries the client id, the scopes (playlist-read-private and playlist-read-collaborative only), S256 and a random state. It opens in the system browser.
    - A listener on `127.0.0.1:<port>` waits up to 3 minutes for `/callback`. It checks the state and handles `error=access_denied`, then answers the browser with a short page.
    - The code and verifier are swapped for tokens at `/api/token` (JUCE networking, no new library).
  - Tokens are sealed for the Windows user with DPAPI (`app/SecretBox`, crypt32, kept apart from the JUCE code) in `%LOCALAPPDATA%\Devil-DJ\spotify.tok`, loaded at start, and refreshed when within a minute of expiry (the refresh token is kept when the reply has none). Sign out deletes them. Tokens are never logged.
  - Menu: Options > Spotify > Client ID... (with instructions: create the app, register `http://127.0.0.1:43879/callback`), Sign in, Sign out. Settings: `spotifyClientId`, `spotifyRedirectPort` (decision D8).
- Tests: 3 cases, all against a fake accounts server on 127.0.0.1 (nothing talks to Spotify).
  - The RFC 7636 challenge vector, the verifier charset, and sealing (the text isn't in the file, and it opens again).
  - Sign-in: the authorize parameters are right; the token request carries the code, client id, redirect and a verifier matching the challenge (the fake refuses otherwise); the tokens are back after a restart; a refresh within the minute (grant_type=refresh_token, the refresh token kept); a refused refresh says to sign in again; sign out removes the file.
  - Errors: cancelled at Spotify, a wrong state, a refused exchange, no Client ID.
- Owner (D8): create the Spotify app, register the redirect, enter the Client ID, sign in once in the real app.

## 2026-11-23 · P4-19 Saved transitions in Automix
- What changed:
  - Library schema v3 adds the `transitions` table: one row per (outgoing track, incoming track), with the curves as JSON (a 0..1 shape plus its length), the start and in beats, and the preset.
  - `app/TransitionStore` saves (upsert), loads and deletes them. `TransitionLabels` backs the browser's new **Mix** column (an arrow and the preset name on a row whose transition into the next row is saved).
  - The MIX editor saves what the owner edits for the pair 0.6 s after the last change. AUTO deletes the saved one and plans again. Opening a pair shows its saved transition (with that as the reason), else Auto.
  - **T** plays the editor's transition for the pair on the decks, else the pair's saved one, else Auto, else (tracks not analyzed) the Mixer menu's style as before.
  - **Automix** asks `transitionFor` once per transition (the app returns saved, else Auto). It starts at the planned beat on the outgoing track if that is still ahead and fits before the end, else at its own mix-out. The incoming track is cued at its planned in beat. The curves are kept alive through `takeCurves` / `AudioEngine::startTransition`.
- Tests: 2 cases.
  - The store: saved and read back (curves equal at real length, beats, preset), the reverse pair separate, replaced, deleted, tracks without ids refused, and the labels.
  - A 10-track Automix where every pair has its own transition (Quick cut 4, Bass swap 16, Smooth blend 32, Filter rise 8 beats). It runs unattended: 9 transitions, each with curves, each started on a master-clock beat, with the outgoing deck at beat 64 ± 0.05 as planned and each at its own length, in queue order.
  - The database test now expects schema v3.
- Note: while on battery the matcher timing test ran 33 ms against its 30 ms budget three times in a row (the voices perf test was 1.5x slower too, with no code change); the full ctest run afterwards passed it. A timing test, so the machine's power state matters.

## 2026-11-23 · P4-18 Effects and loops in transitions
- What changed:
  - **FX lane:** each deck's FX lane sends into an effect of its own, chosen from the beat FX (`TransitionCurves.fx`, time `fxBeats`).
    - It is a send: the channel after its volume lane, × the lane value, goes into the effect, and the effect's wet output goes straight to the master. So an echo rings on after the deck is cut and after the transition ends.
    - The tails run up to 16 s, then the effect stops being processed.
    - The effects are made and prepared on the message thread by `startTransition` (new command `TransitionFxSetEffect`) and retired like the FX units' effects.
  - **Loop out:** the outgoing deck loops the last 1 / 2 / 4 bars before the start beat, from the first block, using the deck's sample-accurate loop. It exits when the transition ends or is cancelled.
  - **Presets and files:** the Echo out preset now really echoes (a ¾-beat echo). Saved presets keep the effect, its time and the loop.
  - **Editor:** an FX type button (F; it adds a send lane to start from if there is none), the time (Shift+F) and LOOP (O).
- Bug fixed: the master clock went back with every loop of the leading deck. It was the leading deck's beat plus a bar offset chosen only at takeover, so a loop wrap moved it back by the loop length. Quantize, sync targets and the Beat Maker followed it back. A curve transition with loop out never reached its end, and the new test hung until stopped. Now the bar offset is chosen again whenever the leading deck jumps more than half a beat (loop, beat jump, seek): the beat count goes on and the phase stays the deck's.
- Tests:
  - An echo out measured with the incoming deck silent: peak 0.68 during the transition, 0.21 a beat after the cut, 0.015 after the end, silent 20 s later. Without the effect it is silent at once after the cut. A send of 0 feeds nothing.
  - Loop out: deck A stays inside the bar before the start and wraps exactly twice in 8 beats, then the loop is off.
  - Presets / JSON / editor: FX and loop kept and edited.
  - The clock: a leading deck looping 3 times keeps the clock running as if it had played on, in the deck's phase; a 3-beat jump takes the new phase.
- Listening check (owner): Echo out and Loop out between two real tracks, by ear.

## 2026-11-23 · P4-17 Transition editor UI
- What changed:
  - `ui/TransitionEditor` is a third bottom panel, MIX (Ctrl+Tab: Browser → Beat Maker → MIX).
    - The outgoing track's waveform (from its start beat) sits above the incoming track's (from its in beat), on one transition-beat grid running from 2 bars before to 1 bar after, with bars marked and the transition span lit.
    - The 12 lanes are drawn over their halves in our own colours. The chosen lane is bold with its points; the reasons and preset show along the bottom.
    - Toolbar: AUTO, the preset box (built-ins, then the owner's), length, the six lanes, PREVIEW, SAVE PRESET.
    - Mouse: click a point and drag it (snapped to quarter beats; Alt for free), click elsewhere to add one, right-click to delete, double-click to change its shape, Shift-drag a half to move that track (the incoming by beats, the outgoing by bars).
  - A new key context, `KeyContext::Transition`, with 28 actions; every control has a key (see KEYMAP.md).
  - In the app the next transition goes from the leading (or playing) deck to the other one. Auto is planned when the two tracks change (Smooth blend when they aren't analyzed), and the editor's changes are kept.
  - T plays the edited transition when it is for the two tracks on the decks: the incoming deck is cued and synced at its in beat, and it starts at the outgoing track's start beat in master-clock beats (the next phrase line if that has passed). Otherwise T plays P3-17's style as before.
  - Preview: the outgoing deck jumps to 2 bars before, then the transition starts on its beat. It plays on the master (the owner's headphones can CUE the decks).
  - User presets are saved from the editor (a name dialog) and listed straight away.
- Tests: 3 cases.
  - Keyboard: lanes, sides, the cursor by beats and bars, add / next / previous / delete points, values with clamping and the EQ kill, shapes, length stretching the curves, moving both tracks, presets / Auto / preview reaching the app.
  - Mouse: add (snapped), drag to a new beat and the bottom value, double-click for the shape, right-click delete, a point on the incoming half, Shift-drag moving the incoming track by beats and the outgoing one by bars, the length box. An empty editor paints its message.
  - Keys: all 28 bound in the Transition context, no conflicts, Ctrl+Tab still switching panels.
- Manual test (owner): load two analyzed tracks, play one, Ctrl+Tab twice, look at Auto's reasons, edit, Space to preview, T for the real thing. Then the P4-16 rating: is Auto usable on at least 7 of 10 of the owner's tracks?

## 2026-11-23 · P4-16 Auto transition
- What changed: `app/AutoTransition` plans a transition by analysis and rules, not a trained model.
  - **Bar profile:** from the waveform (150 points per second, 3 bands) and the grid, the low / mid / high level of every bar from the first downbeat.
  - **Track shape:**
    - Intro end: the first 4-bar phrase line in the first 45 % where the bass steps up 6 dB and is really there.
    - Outro start: the last phrase line in the last 45 % after which the bass stays at least 6 dB down to the end.
    - Content end: the last bar with sound.
  - **Timing:** the incoming bass entry lands on the outgoing bass exit, with the basses swapped there. The transition starts at outro − intro (on a phrase line, not before the middle of the track) and lasts to the content end (4–32 bars).
  - **Preset:**
    - no outro, or tempi more than 8 % apart → Echo out over the last 4 bars;
    - keys that clash → High-pass out, at most 8 bars;
    - a 16-bar intro with keys that fit → Long blend;
    - more energy coming → Filter rise;
    - an intro without bass → Bass swap;
    - otherwise → Smooth blend.
  - The chosen preset's bass swap is moved onto the swap bar. Every decision comes with a plain-language reason (shown in the editor, P4-17).
- Tests: 4 cases on generated tracks with known structure.
  - Intro, outro and end are found. The main case (bass bars 8–55, a 16-bar intro coming in) gives bar 41, 24 bars, the swap at bar 16 of them, on a phrase line, as a Long blend.
  - Each preset rule is checked: smooth blend, filter rise, bass swap, key clash, no outro, tempo gap.
  - A grid whose first beat isn't a downbeat, and missing analysis (refused with a reason).
- Not yet: the owner rating Auto on real tracks from `DEVILDJ_EVAL_DIR` (7 of 10 usable) happens in the app, once the editor (P4-17) shows the plan and its reasons.

## 2026-11-23 · P4-15 Transition presets
- What changed: `app/TransitionPresets` holds 8 presets of our own, each drawn on a 0..1 timeline and stretched to the length chosen:

  | Preset | Default length |
  | --- | --- |
  | Smooth blend | 8 bars |
  | Bass swap | 8 bars |
  | Filter rise | 8 bars |
  | High-pass out | 8 bars |
  | Echo out | 4 bars |
  | Quick cut | 1 bar |
  | Long blend | 32 bars |
  | Loop out | 4 bars |

  - `scaled` stretches a shape to any length and `unitShape` squeezes a transition back onto 0..1.
  - User presets are saved as JSON (format "devil-dj transition", the 0..1 shape) in `Documents\Devil-DJ\Transitions`, so one saved preset works at any length. Files that aren't transitions are ignored.
  - `TransitionCurves` gains `loopBeats`. Loop out loops one bar whatever its length; P4-18 plays it, and the Echo out FX lane.
- Tests: 4 cases.
  - Every preset hands over: the outgoing deck ends silent; the incoming deck ends at full level with EQ and filter neutral; nothing drops at the start.
  - Each preset's shape (bass swap points, filter directions, the cut beat, the mid dip, the echo send, the loop length).
  - The same shape at 4 and 128 beats, and the round trip back to 0..1.
  - An edited preset saved, loaded and stretched to 24 and 48 beats equals the original. A preset without a name is refused, and other JSON files are ignored.
- Not yet: the app still starts P3-17's styles. Presets reach the app with the editor (P4-17) and Automix (P4-19).

## 2026-11-23 · P4-14 Transition curves in the engine
- What changed:
  - `engine/TransitionCurves`: per deck (outgoing / incoming), 6 lanes:
    - volume 0..1 (after the fader);
    - EQ low / mid / high in dB (kill below −100);
    - filter −1 LP … 0 off … +1 HP;
    - FX send 0..1 (played in P4-18).
  - Each lane is breakpoints with shapes (linear, ease in, ease out, S-curve, hold). `evaluate` doesn't allocate.
  - `StartTransition` gained a `curves` pointer. `AudioEngine::startTransition(command, shared_ptr)` keeps the last 4 curve sets alive on the message thread and sends the pointer.
  - During a curve transition:
    - Both decks come off the crossfader (THRU). The outgoing deck's lanes are scaled by the crossfader gain it had, so nothing jumps (the test found a 3 dB jump before this).
    - Volume is a gain ramped sample by sample across each block after the fader. EQ and filter go through the channel's own parameters (smoothed).
    - The lanes' current values are published in `TransitionState.lanes` / `lanesUsed`.
    - At the end the outgoing deck pauses, both channels' EQ, filter and crossfader assign go back to what they were, and the crossfader goes to the incoming deck's side. Cancelling restores everything and the outgoing deck plays on.
  - Without curves, P3-17's three styles run unchanged (P4-15 turns them into presets).
- Tests: 4 new cases.
  - The shapes, plus before / after, hold and normalizing.
  - 1,500 blocks of a 16-beat transition: published lanes, EQ and filter equal their curves (worst error 0 / 0 dB / 3e-8). Everything is back afterwards, including a −3 dB mid set by the DJ.
  - The volume lane measured within 0.1 dB at 0.5 (outgoing, crossfader centred) and 0.25 (incoming).
  - Cancel midway. The old transition and Automix tests still pass.

## 2026-11-23 · Planning: transition editor and Spotify playlist import
- The owner asked for a transition editor like the playlist mixers in streaming apps: two waveforms with volume / EQ / filter curves over them, presets, an Auto transition, effects and loops. They also asked to import their Spotify playlists. Added P4-14 … P4-21 before Phase 5 (the owner chose that over folding it into Phase 6).
- Spotify: no outside app may play or mix Spotify audio. It is DRM-protected, and the Developer Policy / Terms list DJ / mixing ("segue, mix, re-mix or overlap") as a prohibited use. So the import reads track lists only and matches them to the owner's own files. The owner chose sign-in (PKCE) over CSV import. Their own Spotify developer app's Client ID is decision D8.
- Auto transition: built as analysis plus rules (phrases, intros / outros, tempo, key, energy) with reasons shown, not a trained model. Learning from the owner's edits can follow in Phase 6, next to the matcher's ranker.
- P4-14 changes the engine's transition command (curves instead of the three fixed styles). That is an ARCHITECTURE-level change; the owner approved this block of work.

## 2026-11-23 · P4-13 User samples
- What changed:
  - `app/SampleBank` decodes WAV / AIFF / FLAC once, mono or stereo at their own rate, up to 60 s. Every sample stays loaded for the session, so the audio thread never reads freed memory.
  - A missing path is looked for by file name in `Documents\Devil-DJ\Samples`, including its sub-folders ("relocated"). Otherwise the track is missing, with a reason. Missing results are remembered until `retryMissing()`.
  - The engine gets a new command, `SetSampleSound{index, sample}`. With nullptr the sample plays nothing; its events are counted as unhandled, with no voice and no crash.
  - The app sends each drum track's sample, or the drum synth, when it changes. Exports use the same samples.
  - Grid:
    - drop WAV / AIFF / FLAC files on a row (several files go to the rows below it);
    - or use "Sample file..." in a track's sound picker, or Ctrl+O, which opens a file chooser in the Samples folder.
    - The header shows "Sample: name", or "MISSING: name" in red with a tooltip saying what to do.
  - `beatmaker::setSample` sets a track's sample and names the track after the file.
- Tests: 3 cases.
  - The bank decodes once, finds a moved file in the samples folder after `retryMissing`, and refuses a non-audio file and an empty path with a reason.
  - A render plays the sample on each beat, while the missing sample's steps are silent. In the engine a missing sample gives no voice and no crash. A saved project opened after its sample moved keeps the path and reports it missing.
  - The grid: drop on a row (and the rows below), Ctrl+O, the picker item, and the MISSING label.
- The owner should drop a few WAVs on rows in the app and play them.

## 2026-11-23 · P4-12 Export
- What changed:
  - `app/BeatRender` renders the pattern (1 or more passes) or the song once round, offline and faster than real time. It uses a private AudioEngine of its own:
    - the internal clock at the project's tempo (the master's when following);
    - the same sound commands;
    - every sequencer event at its sample from beat 0, pushed a little ahead of each block;
    - then the same voices, sends, BEATS channel and master path as playback.
  - It has an optional tail for decays and the sends: 2 s for files, 0 for sampler loops.
  - EXPORT (Ctrl+E) in the pattern bar opens a menu:
    - pattern / pattern × 4 / song to a WAV file (24-bit, a save dialog in `Documents\Devil-DJ\Beats\Renders`);
    - pattern to the sampler: an exact-length loop with its BPM, into the bank's first free slot;
    - pattern / song to the library: written to Renders and imported and analyzed like any track.
  - It renders on a worker thread and finishes on the message thread.
- Tests: 2 cases.
  - **Bit-identical:** a deterministic pattern (kick, a late snare, a ratchet, swung hats with a choke, a pluck synth line, reverb and echo sends) is rendered offline and played back through a fresh engine with the producer ticking every 5 blocks. All 192,000 stereo frames are equal, with no late events.
  - Lengths: 4 beats at 128 BPM is 90,000 samples plus the tail, which holds the decays. The song length is correct, and a 4-pass loop at its own 100 BPM with no tail is exactly the loop.
- Notes:
  - Bit-identical holds for the same block size (the export uses the device's) and for events on whole samples. A position falling exactly on half a sample could round differently between the two clock snapshots; no test hit that.
  - The owner should check an export by ear in the app.

## 2026-11-23 · P4-11 Live record
- What changed: you can play hits on the drum tracks and have them recorded.
  - Ways to hit a track: 1–8 while REC is on (otherwise they only select a track), a click on a track's name, or the deck pads in the new BEAT PADS mode (pads 1–8 = drum tracks 1–8, named after them, red while REC is on).
  - Every hit sounds at once. While playing with REC on (Ctrl+R or the REC button), it also turns on the nearest step of the pattern playing. That is overdub: nothing gets turned off. Each recorded hit is one undo step.
  - How it works:
    - `BeatMakerProducer::hit` pushes the hit's event under the same lock as the producer's tick, so the queue keeps a single producer at a time.
    - The event's time is `kNow`, which the engine starts at the next block's first sample instead of dropping it as late.
    - The nearest step is the one playing half a step from now. `beatmaker::recordHit` writes it into the project.
- Tests: 4 cases.
  - Recording: overdub, velocity, bad positions refused, and the recorded step plays on the next pass.
  - A live event plays at once and is never counted late.
  - The producer: the shown pattern's sound when stopped and the playing pattern's when playing; the nearest step at 120 BPM (2.08 → 2, 2.56 → 3, just before the bar → step 0 of the next pass).
  - The grid: REC, 1–8 hitting only while recording, a click on a name, and the pad mode.
- Manual test (owner): Ctrl+Tab, PLAY, Ctrl+R, play 1–8 in time (or the BEAT PADS pads), and check the steps light up and play back on the next pass.

## 2026-11-23 · P4-10 Mixer integration
- What changed: the Beat Maker can be heard.
  - Engine:
    - A new channel, `kBeatMakerChannel` (BEATS). It goes through the same `mixChannel` path as the others: strip, color FX, pad FX, release FX, FX units (new target `FxTarget::BeatMaker`, which the FX panel now cycles to along with the sampler), meter, cue, fader, crossfader.
    - Its parts live on the heap: `Voices`, the producer's `EventQueue`, an `EventBuffer` of what's due, and its own echo (3/4 beat) and reverb for the tracks' sends.
    - New commands: `SetDrumSound` / `SetSynthSound` (sound index = pattern × 16 + track) and `BeatMakerStop`, which drops what's queued and fades the voices.
    - `EngineState` gains `beatLateEvents` and `beatVoices`. `Voices::releaseAll` added.
  - `app/BeatMakerProducer`: its own thread, every 25 ms, with a 100 ms look-ahead.
    - It owns the sequencer and a copy of the project. A switch is queued from the first beat it hasn't sent yet, so nothing already in the engine is contradicted.
    - Its timeline is either the master clock (follow) or its own BPM, anchored where the master was, so the beat carries on across the change.
    - The app gives it the engine's sample clock, beat, tempo and timestamp at 30 Hz; it extrapolates "now" from the wall clock.
  - App:
    - The P4-09 stand-in sequencer is gone; play, stop, queueing, song mode and the PATTERNS pads all go through the producer.
    - Only changed sounds are sent to the engine.
    - `ui/BeatChannelStrip` beside the Beat Maker: level, filter, CUE, A / THRU / B, FOLLOW / OWN and BPM. The tempo is part of the project, and changing it is undoable.
- Tests: 3 cases.
  - **Crossfade:** a deck playing 300 Hz on side A, the Beat Maker holding C7 on side B. Measured levels:

    | Crossfader | Deck | Beats |
    | --- | --- | --- |
    | A side | 0.40 | 0.0004 |
    | Centre | 0.28 | 0.50 |
    | B side | 0.0007 | 0.71 |

  - **Timing:** following the master at 120 BPM, every pushed 16th is a multiple of 6,000 samples from the first, which falls on a bar. At its own 100 BPM the 16ths are 7,200 samples apart, and the beat is continuous at the change.
  - **Stop:** nothing more is sent and the voices go silent. No late events anywhere.
  - Sound commands reach the voices.
- The owner should listen in the app: Ctrl+Tab, PLAY, then crossfade the BEATS channel (set to B) against a deck.
- Not yet: user samples on drum tracks (P4-13). The sends' echo and reverb use their default settings.

## 2026-11-23 · P4-09 Song mode + live switching
- What changed:
  - `beatmaker::Sequencer` now keeps a plan of placements (a pattern or the song, from a beat on).
    - `queuePattern` / `queueSong` switch at a given beat: `nextBar`, or `patternEnd` (the end of the pattern loop, or of the song pattern playing).
    - The plan before that beat stays as it was, and `emit` splits each window at the switch.
    - Also `position` (what plays at a beat), `queuedAfter` and `prune`.
  - Step grid pattern bar:
    - ON BAR / AT END (E) chooses when a switch happens.
    - SONG (B) turns song mode on; + / − (Shift+B / Alt+B) edit the song list, shown as text. Song edits are undoable.
    - The pattern buttons show the playing pattern (green) and the queued one (amber).
  - A new pad mode, PATTERNS (from the pad mode menu): pads A–H pick a pattern. While playing it is queued; stopped, it starts on the next bar. The pads show the playing and queued patterns.
  - In the app, choosing a pattern while playing queues it. PLAY starts on the next bar with the pattern shown, or with the song.
- Tests: 3 cases.
  - At 120 and 174 BPM, pattern B queued at beat 5.3 by a simulated producer (25 ms ticks, 100 ms look-ahead): its step 0 is exactly the beat-8 sample, nothing of A plays after it, A's last 16th is at 7.75, and no 16th is missing or doubled.
  - Switching at the pattern's end, the song order round twice, position, queued, replacing a queue, prune.
  - The grid's song and switch keys and buttons, and the pad mode.
- Not yet: the events still have nothing to play them, and the switch beat comes from the master clock as the UI sees it. P4-10 hands the sequencer to the Beat Maker's producer, which uses the window cursor, as in the test.

## 2026-11-23 · P4-08 Undo / redo
- Undo itself arrived in P4-07, as project snapshots in a juce::UndoManager. This task made it solid:
  - The snapshots of a drag coalesce into one, holding the first "before" and the last "after".
  - Every mouse press starts its own step. Before this, two drags in a row with no key between them merged into one step; the 100-step test found it.
  - A history size: at least 100 steps are always kept, and older ones go once the history passes 64 MB (sized from each snapshot's steps and notes). Before this nothing was ever trimmed.
  - The 8 rows a pattern gets when first shown are part of the state, not an undo step of their own.
- Tests: 3 cases.
  - 100 random edits across the grid and the roll (toggles, velocity, probability, micro-timing, ratchet, mute, sound, swing, length, notes, arp, and 7-cell drags, each drag checked to be one coalesced action), undone one at a time through every saved state back to the start, then redone through every state. The keys give the same result.
  - 150 edits are all kept, and a loaded project clears the history.
  - A new pattern's rows are not an undo step.

## 2026-11-23 · P4-07 Piano roll UI
- What changed:
  - `ui/PianoRoll`, one synth track at a time:
    - Tracks 1–4 (created when first used), sound (all 30 factory presets), snap (1/4 … 1/32 plus triplets), scale root and scale (in-scale rows lit), snap to scale, chord stamp, QUANTIZE, and the arpeggiator (on, rate, mode, octaves).
    - Draw / drag-longer, move, resize from the right edge, right-click delete, a velocity lane, wheel scrolling, and a keyboard cursor with every edit on a key.
  - `beatmaker/NoteEdit`: 9 scales, 8 chords, snap and quantize (notes that land together merge), plus note lookup and sorting.
  - `ui/BeatMakerPanel`: DRUMS and SYNTH views (Tab switches) and the edit history. It is the bottom panel now (Ctrl+Tab).
- Undo, done here because this task needs it: every edit stores a snapshot of the project in a juce::UndoManager (up to 200 steps). One key press or click is one step, and a whole drag is one step. Ctrl+Z / Ctrl+Y work across the grid and the roll, and a new edit drops the redo. P4-08 adds its 100-step test.
- Tests: 4 cases.
  - The note logic.
  - Mouse: draw, draw longer, move, resize, chord, scale snap, delete, lane, scroll.
  - Keyboard: every action, copy / paste between tracks, view switching.
  - Undo: steps, drag as one step, redo, redo dropped after a new edit.
  - Key coverage now includes the 14 new actions.
- Manual test (owner, not done yet): Ctrl+Tab → SYNTH, draw a few notes and chords, Ctrl+Z / Ctrl+Y. Nothing sounds until P4-10.

## 2026-11-23 · P4-06 Step grid UI
- What changed: `ui/StepGrid`.
  - Pattern bar: PLAY, A–H, length 16 / 32 / 64, page, and a swing knob.
  - Eight track headers: number and name, a sound picker listing every drum preset, M and S buttons.
  - The grid: 16 steps per page, bar and beat shading, the cursor, and the playing step. Small marks show probability below 100 %, ratchets and micro-timing.
  - The cursor track's velocity lane.
  - Mouse: click toggles a step, a drag along the row paints, Alt-drag sets velocity, dragging in the lane sets velocities, and a right-click opens a call-out with probability, micro-timing and ratchet.
  - New patterns get pattern A's sounds with empty steps.
- Keyboard: 15 new Beat Maker actions and keys (see KEYMAP.md). MainComponent now uses the Beat Maker key context while the grid has focus, so Space, the arrows and 1–8 belong to the grid there. Ctrl+Tab (SwitchPanel) swaps the browser and the Beat Maker in the bottom area.
- The project lives in `Documents\Devil-DJ\Beats\Current.ddjbeat`. It is saved 1 s after each edit and loaded at start; a new one gets the Club kit on pattern A.
- Until P4-10 adds the Beat Maker's channel, PLAY only moves the grid's playhead on the master clock from the next bar. Nothing sounds yet.
- Tests: 3 cases.
  - Keyboard: every edit, plus cursor wrap-around, copy / paste / clear, and a new pattern taking pattern A's sounds.
  - Mouse: click, paint on and off, staying on its row, Alt velocity, the lane, the headers, the pattern bar, the knob, the editor, and paint on page 2.
  - Every Beat Maker action except undo / redo (P4-08) has a key, with no conflicts.
- The owner should try the grid in the app: Ctrl+Tab, then click or use the keys.

## 2026-11-23 · P4-05 Synths
- What changed: `dsp/Synth` has three engines:
  - **Subtractive:** two PolyBLEP oscillators (saw / square / triangle / sine, detune, octave), a sub oscillator (−1 octave square or sine) and noise, into a TPT SVF (LP / BP / HP, 12 or 24 dB, resonance, envelope amount, key tracking, cutoff updated every 16 samples). It has separate amp and filter ADSRs, glide, and unison of up to 8 detuned copies.
  - **FM:** 2 operators, ratio, index with its own envelope, feedback.
  - **Sub-bass:** a sine plus an optional 2nd harmonic, drive, a 3 ms click, and glide.
- Presets: `beatmaker/SynthPresets` has 10 factory presets per engine, including Supersaw, Acid Bass, Reese, Bell, E-Piano, 808 Glide and Distorted 808. It maps the model's 36 named parameters to the engine, and saves and loads user presets as JSON (folder `Documents\Devil-DJ\Beats\Presets`).
- Voices: `setSynthSound` per sound. The event's duration is the note-off; the synth's own envelopes shape the note; it glides from the previous note of the same source and sound. A sound that was never set still plays the plain sine.
- Tests: 5 cases, 5,683 assertions.
  - All 30 presets, every parameter at its ends and 15 random mixes, each at notes 24 / 60 / 96: finite, peaks ≤ 2.0, every note ends after its release, every preset audible.
  - Pitch checks: A4 = 440 Hz, the sub's A1 = 55 Hz. Also covered: glide, the low-pass and 24 dB slope, unison loudness, the FM index, repeatability, model ↔ engine and JSON round trips, and the gate in the voices.
  - CPU, 32 voices: a plain saw takes 4.8 % of real time and the 8-copy supersaw 14.4 %.
- Listening note: 30 phrase renders are in `build/listen/synths/` (from `[.listen][synth]`). They are waiting for the owner's ears.

## 2026-11-23 · P4-04 Drum synths
- What changed:
  - `dsp/DrumSynth`: one `DrumVoice` covering the 11 sounds from BEATMAKER_SPEC §4.
    - Kick: a sine with a 4–8× pitch drop over 20–80 ms, a 0.1–1.5 s decay, and a high-passed noise click.
    - Snare: two triangle bodies and band-passed noise, with tone setting the mix and snap the noise decay.
    - Clap: 4 bursts 8–12 ms apart, then a tail.
    - Hats: six inharmonic squares, band-pass then high-pass at 7 kHz.
    - Toms (low / mid / high), rim, cowbell (a two-stage decay) and shaker (a 10 ms attack).
    - Every voice ends in a tanh soft clipper (drive). Parameters run 0..1. The noise is seeded per hit, so renders are repeatable.
  - `engine::Voices` now has 16 drum-synth voices per source: one-shots that ignore the step gate, choked or stolen like the others, with sounds set by `setDrumSound`.
  - `beatmaker/DrumKits`: 3–5 presets per sound (Tight, Boomy, Distorted, 808, …) and the kits Club, Minimal, Breaks, Trap and Lo-fi. It also maps the model's named parameters to the engine's drum sound.
- Tests:
  - Each sound with every parameter at 0 / 0.25 / 0.5 / 0.75 / 1, the extremes, out-of-range values and 20 random settings: all finite, all audible, all finish by themselves, peaks 0.13–1.16 (limit 2.0, i.e. +6 dBFS).
  - Also covered: repeatable per seed, velocity scales the level, the kick's pitch falls, every kit's presets exist, the 16-voice pools per source, and the hats choking.
- Listening note: the hidden test `[.listen]` with `DEVILDJ_RENDER_DIR` set writes every preset to WAV; 37 files are in `build/listen/drums/`. This needs the owner's ears; nothing has been judged by listening yet.

## 2026-11-23 · P4-03 Voices
- What changed: `engine/Voices` holds fixed pools of 64 sample voices and 32 synth voices.
  - `start(event, offset)` begins a voice at an exact sample offset in the next block and returns its id.
  - Each voice has an ADSR (every ramp at least 0.5 ms, so nothing clicks), its own low-pass and high-pass state-variable filters, gain × velocity, equal-power pan, and delay and reverb sends to the module's buses.
  - Samples are resampled linearly by speed × pitch × the sample's rate.
  - Stealing takes the oldest releasing voice first, else the oldest playing one. The stolen voice fades out over 2 ms in a spare tail slot.
  - Choke groups work per source: a new hit fades the others in its group over 5 ms, starting at its own sample.
  - No allocation and no locks.
- Tests: 5 cases.
  - Covered: offset, ramp-in, pan, pitch, sends, stealing order (releasing first, then oldest; the fades without clicks), the 32-voice synth pool, the open hat choked by the closed hat (other groups and sources untouched), the gate and release, and the low-pass and high-pass filters.
  - 64 sample voices plus 32 synth voices, all filtered and with sends, take 6.0–6.3 % of real time in Release (budget I set: 15 %).
- Not yet:
  - Synth voices play a sine until P4-05 brings the synth engines.
  - Drum-synth events are counted as unhandled until P4-04.
  - The engine doesn't run Voices or the EventBuffer yet; that comes with the Beat Maker channel (P4-10).

## 2026-11-23 · P4-02 Beat Maker event source
- What changed:
  - `engine/ScheduledEvent.h` follows ARCHITECTURE §3.7.
  - `engine/Scheduler.h` holds three things:
    - `ScheduleCursor`: exact Fraction windows from the cursor to the look-ahead point; it re-anchors when the clock jumps.
    - `EventBuffer`: fixed capacity, sorted inserts, and `takeDue` per block, which drops and counts late events.
    - `EventQueue`: an SPSC queue for each producer.
  - `beatmaker/Sequencer`: `playPattern` / `playSong` and `emit(project, begin, end)`. Steps get swing, then micro-timing, then probability (`hash(seed, pattern, track, step, loop)`), then ratchets (10 % quieter per hit). Solo and mute apply. Synth notes play as written, or through the arpeggiator: up, down, up-down, random or as-played, 1–4 octaves, 1/8 to 1/32. `toScheduled` converts beats to samples with a ClockSnapshot.
- Decision: an event belongs to the window that its shifted time falls in. The spec said its nominal step time, but that way any window size gives each event exactly once, and a negative micro-timing can never push an event into the past.
- Tests:
  - At 90 / 120 / 128 / 174 BPM, swing 0 and 0.5, with and without micro-timing of ±50 %: a simulated producer (25 ms ticks, 100 ms look-ahead) puts every hit over 32 beats on its exact sample, with none missing or doubled.
  - Random window sizes give the same events. Probability is the same for a given seed (0 % and 100 % exact). Also covered: ratchet times and velocities, solo and mute, notes, the arp modes, song order, the cursor and the event buffer.
- Not yet: nothing plays the events. The engine's EventBuffer drain and the voices come with P4-03, and the Beat Maker channel with P4-10.

## 2026-11-23 · P4-01 Beat Maker model + serialization
- Started Phase 4 at the owner's request, before they had run the Phase 3 MVP gate. The gate stays open in PLAN.md; the owner will run it later.
- What changed: a new module, `src/beatmaker/`. It is an INTERFACE library like engine, because it uses juce_core for JSON.
  - `Model.h`: Step, SoundRef, DrumTrack, Note, SynthPreset, ArpSettings, SynthTrack, Pattern and Project, following BEATMAKER_SPEC §1. Also `defaultProject()` (patterns A–H; A gets an 8-track kit with the hats in one choke group, plus a sub bass), `setPatternLength` and `normalize`, which brings every value back into range.
  - `ProjectFile`: the .ddjbeat format is JSON with a schema version and a `samples` list. Steps are stored as [on, vel, prob, micro, ratchet] and notes as [start, length, pitch, vel].
  - Unknown fields are kept per object (project, pattern, track, sound, preset, arp) and written back on save.
  - A file from a newer version loads with a warning. Values out of range are fixed, with a warning.
  - Samples inside the project folder are stored relative to it, with forward slashes, and made absolute again on load. Saving goes through a temporary file.
- Tests: 7 cases, 180 assertions.
  - Random full projects round-trip exactly, and serializing again gives the same text.
  - Unknown fields survive load and save at each level.
  - Bad JSON is refused; values out of range are fixed.
  - On disk: relative sample paths, a second save matches, and a missing file gives an error.

## 2026-11-23 · P3-25 Automix smart mode
- What changed: Automix option SMART (the AUTOMIX tab, remembered). At each track start the next one is the best-scoring remaining queue item against the one playing: the matcher's score with the Next Track panel's intent, preset and key policy, items passing the matcher's filters first. The scope is the queue. Automix keeps the order played, and the app writes each start to the log ("Automix smart #3: queue item 7 (...)"), so a smart run can be compared with plain order.
- Fixed in passing: with REPEAT on, plain Automix went back to the first item after every track once the first round ended; it now goes round the whole queue again (a regression test covers plain and smart).
- Tests: a 10-track smart run, unattended through the engine. A tempo-nearest picker gives the expected order 0 2 4 6 7 3 1 5 9 8, with 9 transitions and 9 picks. Repeat rounds hold every item once.
- Notes: the owner should listen to a smart run on real tracks and compare the logged order with plain order.

## 2026-11-23 · P3-24 Next Track panel
- What changed: `ui/NextTrackPanel` beside the browser (Layout > Next Track panel, remembered; hidden when the window is too narrow): scope / preset / key policy boxes, the four intent buttons, the top-10 list with score bars and up to 4 reason chips (green / amber / red by the feature's value), the full per-feature breakdown as the row's tooltip, the energy line (last 5 master tracks + the highlighted one) and a Camelot wheel (A's key, the highlighted key). Suggestions now carry chips and a breakdown. Click highlights, double-click loads. The matcher is asked at once on a load and on every setting change; the trigger timer runs at 10 Hz.
- Keys: N load, Shift+N next, Ctrl+N held previews the highlighted track in the headphones on the idle deck (fader down, from a third in; restored on release), Ctrl+Shift+N intent, new Alt+N preset, Alt+Shift+N key policy, Ctrl+Alt+N scope. No conflicts in the default keymap.
- Tests: panel state / callbacks / painting, every key, the layout slot; request -> result on 5,000 tracks, worst of four intents 29 ms (target 100 ms).
- Notes: the owner should check the preview (Ctrl+N) by ear and that the panel fits their screen.

## 2026-11-23 · P3-23 Layouts
- What changed: Options > Layout: waveforms across (the default - one above the other between the panel and the top row), waveforms upright (two tall columns beside the mixer, time running down, so their rows go to the browser - or on small screens to a taller top row), and the enlarged browser (Ctrl+B, as before; either layout without the waveforms and the panel). The choice and the enlarged browser are remembered. An upright waveform is the same view turned a quarter (a component transform), so its drawing, its scratch / scrub drag and the wheel follow the column for mouse and touch. The window's layout is a pure function now (`app/MainLayout`), which MainComponent applies.
- Tests (Done-when: switch layouts while playing without glitches - also the owner's to see): at 1440 x 900, 1280 x 720 and 1920 x 1080 every layout fits the window without two parts overlapping; across: the waveforms wider than tall and one above the other above the browser; upright: taller than wide and between the decks and the mixer, the browser at least as tall; enlarged: no waveforms or panel, the biggest browser; an upright view's column top / bottom map to its time axis' start / end; six switches between upright and across, drawn each time, with the audio running in between: the deck plays on, no xrun. The layout never reaches the audio thread.

## 2026-11-23 · P3-22 Dual-device cueing
- What changed: nothing new in the app - the second output device for the headphones was built ahead of time in P2-25 (Audio settings > Separate headphones: the master on one device, the cue on another, through the drift-compensating `dsp::DriftBuffer`, a P controller on its smoothed fill steering a cubic resampler within +-0.5 %). This task adds its hour-long test.
- Tests (Done-when: 60-minute run with two devices: buffer neither under- nor overflows; drift-corrected; no audible glitches): [.long], simulated clocks (run in Release, 9 s): 60 minutes with the headphone device's clock 200 ppm fast against the master (0.72 s of drift if nothing corrected it), and 60 minutes at 48 kHz / 44.1 kHz with -150 ppm: no underrun or overflow after settling, the fill stays within 35 % of its target, a 1 kHz tone comes out at 1 kHz (within 0.5 Hz), no step larger than the sine's own (no clicks), the channels intact. The run on real hardware (the owner's two devices) is the Phase 3 gate's set.

## 2026-11-23 · P3-21 Touch mode
- What changed: Options > Touch mode (larger controls): the whole interface is drawn 1.25x, so every button, pad, knob and fader is a bigger target for a finger (remembered; on small screens the browser gives up rows first). Multi-touch already works the way JUCE delivers it - each finger is its own input source and goes to the control under it, and every control keeps its own drag - so two faders, two pads or both decks' waveforms can be worked at once; dragging a waveform with a finger scratches / scrubs exactly as the mouse does (P1-14).
- Tests (Done-when: manual test on a Windows touchscreen - the owner's, if one is at hand - or simulated pointer events): two faders dragged in interleaved moves (two fingers) each move only by their own drag, in opposite directions; two pads held at once and let go one by one give down A, down B, up A, up B; both decks' waveforms grabbed and dragged opposite ways alternately - deck A scrubbed forward, deck B held at its start, neither left playing; the touch-mode scale set and back.

## 2026-11-22 · P3-20 Full default keymap
- What changed: a keymap editor (Options > Edit keymap..., its own window): every action in a filterable list with its keys; pick one, SET KEY, press the key - with Shift / Ctrl / Alt - and it's bound (the editor takes that one key from the app's keyboard handling while it waits, so even F-keys or Esc can be set); if another action had the key it loses it and the editor says which; CLEAR, DEFAULT (that action's default keys), a preset - Default or Laptop compact (the F-key actions on Alt + the number row, for keyboards where F-keys need Fn) - IMPORT / EXPORT a keymap JSON file, SAVE (the map becomes keymap.json in Documents\Devil-DJ\Keymaps, as a full map with "replace": true, and works at once). keymap.json override files from P1-16 still load on top of the default map. The actions without a default key (release FX, capture, the deck C / D ones) are all bindable here. `ui/Keymaps` holds the presets, the full-map JSON and the editor's edits.
- Tests (Done-when: every action in Actions.h is bindable; export/import round-trip test): every one of the 371 actions (71 per deck x 4 decks + 87 global) bound to a spare chord fires from it with no clash and has a stable file name; Default and Laptop compact out to JSON and back are the same bindings, and an edited map (a key moved, one cleared) too; an old override file still applies on the default map; Laptop compact has no F1-F10, puts e.g. pad mode Hot Cue on Alt+1, record on Alt+9, Key Shift mode on Alt+Shift+1, and nothing clashes; the editor: the filter, set a key that another action had (it moves, the message says from where), DEFAULT, CLEAR, a preset, SAVE hands the map over.

## 2026-11-22 · P3-19 Track Matcher v1 core
- What changed: `src/matcher/` (a library of its own, pure C++ over the library database), MATCHER_SPEC layer 1. `Camelot`: the wheel (from util/MusicalKey) and the relationship table (same 1.0, adjacent 0.9, relative 0.85, diagonal 0.6, energy boost 0.55, semitone up 0.5, two down 0.45, semitone down 0.4, other 0.1), replaceable from JSON (`HarmonicTable::load`). `Features`: f_tempo (best of 1/2, 1, 2; exp(-(s/0.03)^2); "BPM +2.4 %"), f_key (with key lock off B's key moves with its stretch; Key Shift tries -1 / +1 at 0.1 cost; "8A -> 9A (shift +1)"), f_energy (intent targets -0.1 / 0 / +0.1, switch tolerance 0.25; "Energy 6 -> 7 up"), f_sound (cosine of library-normalized sound vectors, calibrated between the library's 10th / 90th pairwise percentiles, inverted for switch), f_groove, f_tags (Jaccard of genre + tags), f_hist (the history's A -> B and artist -> artist counts), f_rating, f_fresh - each a value or "missing" plus its reason; vocal and mixability are Phase 6. `Scorer`: the hard filters (tempo reachable within 8 %, key policy strict / relaxed / off, not A or a duplicate of it, played this session: exclude / penalize / ignore, rating), the weighted score renormalized over the features that have data, the penalties (same artist as the last 3: -0.15; played tonight: -0.30), the six presets of §5 with JSON load / save, MMR over the top 50 (lambda 0.8, sound cosine, never a near-duplicate - cosine > 0.98 - while there is a choice) and the wildcard in slot 10 (the best of the quarter least like A). `CandidateQuery`: one SQL prefilter (present, analyzed, in scope - a playlist or the library - rated enough) with features, tags and plays in the last 30 days, and A's history counts. `MatcherService`: a worker thread with its own reader connection that runs the latest request and hands the result back, plus `MatcherTriggers` (§2: the master deck changes, a track loads, A enters its last 25 %, settings change, an analysis pass finishes). In the app the service runs on those triggers (4 Hz check) and keeps the latest 10 suggestions; N loads the highlighted one into the idle deck and Shift+N moves the highlight - the Next Track panel that shows them and their reasons is P3-24.
- Tests (Done-when: all MATCHER_SPEC §13 tests for layer 1 pass; 5,000 candidates scored in <= 30 ms Release): Camelot - the spec's keys (C 8B, Am 8A, G 9B, Em 9A, F 7B, Dm 7A), 24 distinct codes, a fifth = +1 and relatives share the number for every key, every relation on its example, symmetry (same / adjacent / relative / diagonal symmetric; energy boost <-> two down, semitone up <-> down), the table from JSON; each feature's boundaries, missing data and reason strings (tempo incl. x2, key incl. the stretch's semitone and the shift, energy by intent, sound calibrated / inverted, groove, tags, history, rating, freshness); scorer - the renormalized score computed by hand when sound / groove / tags are missing, both penalties, every filter, the presets (6, JSON round trip, a bad file -> defaults); MMR - 15 near-copies among 45 candidates: no two of the top 10 with sound cosine > 0.98, the wildcard last; the library - 5,003 tracks: the prefilter drops A, the unanalyzed and the missing, the sound / groove blobs come back, the history counts; 5,000 candidates scored and re-ranked in 22 ms (Release; the whole request with SQL 24 ms); the service on its own thread returns 10; the triggers. (Ranker, Smart Sort and Bridge tests are layers 2-3.)

## 2026-11-22 · P3-18 Automix
- What changed: an AUTOMIX tab (beside FX / SAMPLER / REC): QUEUE takes the browser's selected tracks (in the order shown) as the queue, AUTOMIX (F10) starts / stops it, REPEAT (round again), RANDOM (a shuffled order, each once), the transitions' length (8 / 16 / 32 beats) and style (blend, filter sweep out, echo out), and a line with what plays now and next. Automix (`app/Automix`, plain logic driven by the app's 10 Hz timer) plays the first track on deck A from its first downbeat and keeps the other deck loaded with the next one, cued at its first downbeat (its mix-in); 8 beats before the playing track's mix-out - the bar 32 beats before its end - it hands the engine an auto-transition (P3-17) starting exactly there, the incoming deck synced, and when that has finished the freed deck takes the next track. Stopping it leaves what plays playing (and cancels a transition that hasn't finished). Options remembered.
- Tests (Done-when: 10-track automix plays unattended, all transitions on beat): ten generated tracks at 118-127 BPM (80 beats each, grids starting at different offsets, clicks on the beats) run through a real engine unattended: 9 transitions, each starting on a whole master-clock beat, the incoming deck playing and synced, its phase error 2 beats in at most 6e-9 ms, the tracks loaded in queue order; the mix-in is the first downbeat; random picks from the queue.

## 2026-11-22 · P3-17 Auto-transition
- What changed: T mixes from the playing deck (the master, else the one playing) to the other: on the master clock's next 16-beat boundary (no phrase detection yet) the other deck starts from where it is cued, synced; over the length (8 / 16 / 32 beats, Mixer > Auto-transition, 16 to start) the crossfader moves from where it is to the incoming deck's side (with no opposite A / B sides, the outgoing deck's fader comes down instead), the low EQs swap at the middle (the incoming deck's lows are out until then), and with the style chosen the outgoing deck sweeps into a high-pass or ends on an echo out from three quarters in; at the end the outgoing deck stops and its EQ / filter / fader are back to normal. T again (or Shift+T) cancels: everything stays where it is, the EQs come back, a deck that hadn't started yet doesn't. All of it runs on the audio thread, once a block from the master clock, so it is on the beat whatever the UI does. Settings remembered.
- Tests (Done-when: engine test renders a transition offline and checks crossfader/EQ positions per beat; manual listening test - the owner's): two decks at 120 BPM, T at beat 3.2 -> planned for beat 16, the incoming deck's lows killed and it not playing; then beat by beat from 15 to 33: not yet at 15; from 16 the incoming deck playing and synced, the crossfader at (beat - 16) / 16 within 0.002 each beat, the lows A on / B off before beat 24 and A off / B on after; at the end the crossfader at 1, A stopped, both lows back, the transition over. The filter-sweep style: A's filter past 0.7 half way and back to 0.5 after, A stopped; echo out: A ends on its release-FX echo and pauses; cancelling mid-way leaves the crossfader where it was, brings the EQs back and stops nothing; cancelled before its start beat: the incoming deck never starts.

## 2026-11-22 · P3-16 Mix recording
- What changed: a REC tab beside FX / SAMPLER: REC / STOP (also F9), the time and file, a level meter of what is recorded, WAV / FLAC (24-bit), MASTER / PHONES (the headphones' mix), AUTO START (after REC it waits; the file begins on the first sound), AUTO SPLIT (20 s of silence ends a file, the next sound begins a new one), FOLDER. Files go to Documents\Devil-DJ\Recordings as "Devil-DJ YYYY-MM-DD HHMMSS.wav/.flac"; next to each a `.txt` tracklist ("01. 00:00  Artist - Title") and a `.cue` sheet (INDEX 01 at each track's time into the file) from the session's history - the track playing when it began counts from 0:00. The audio thread copies what goes out (after the limiters) into a lock-free 2 s ring (`engine::RecordTap`); the recorder's own writer thread (`engine::Recorder`) writes it, so nothing waits on the disk; frames the writer can't take in time would be dropped and counted, never blocking. Options remembered.
- Tests (Done-when: 60-min recording has no gaps (compare sample count with wall clock); file opens in other software): the 60-minute test ([.long], run in Release: 60 minutes of audio fed at full speed, recorded as FLAC in 13 s) - 0 frames dropped, the file is 172,800,000 frames = 60 minutes at 48 kHz to the sample. The tap: frames in = out, a full ring drops and counts; WAV (2 min) and FLAC (30 s): every frame, 24-bit samples within half a step, readable by JUCE's readers (the wall-clock comparison and opening in other software are the owner's checks); auto start begins on the first sound sample; auto split at 20 s of silence (to the sample, within 1 ms of quiet sine ends) gives two files; the tracklist and cue texts (offsets, the track already playing at 0, quotes); the engine's tap = the master output exactly; the panel's options and status.

## 2026-11-22 · P3-15 Sequencer
- What changed: the sampler records its pads. In the SAMPLER panel (left of the slots): REC (record pad presses - and gate releases - into the sequence; it plays while recording, so you overdub; again: stop recording, it plays on), SEQ (play / stop), the length (1 / 2 / 4 bars, a click cycles), ERASE (everything), METRO (a click in the headphones on each beat while recording, accented downbeats) and SEQ n (which of the bank's 8 sequences this is). Right-click a slot: mute it in the sequence ([M] on its tile) or erase it from the sequence. Presses go in on the 1/16 grid at the beat they are heard (with quantize on, the quantized beat); the sequence is pinned to the master clock's bars, so it stays in time with the decks and plays back the same however it is started. A new pad mode, Sequence Call (from the mode menu): pad 1-8 plays the sampler bank's sequence 1-8 (the playing one again stops it). Sequences are saved to the settings as soon as they change (not while recording) and come back after a restart.
- Tests (Done-when: recorded sequence replays identically after restart): events at beats 0, 1.5 and 2.75 of a 1-bar loop sound at samples 1, 36001, 66001 and again 96000 later (each its sample + the voice's 1-sample fade-in start); a press at 0.97 goes in at 1.0, twice at the same 1/16 once, 7.99 of an 8-beat loop at 0 (the next pass); mute, erase a slot, a shorter length drops what doesn't fit, erase; a press recorded live at 1.98 (in at 2.0, just ahead) isn't doubled in that pass, only from the next; the restart test: one engine records 4 presses (quantized to 1/16) in its first pass, the sequence goes through the settings' JSON into a fresh engine, and the fresh engine's third pass is bit-for-bit the first engine's third pass (memcmp of 96,000 samples, not silent); rubbish JSON = empty sequences; the panel's buttons and the Sequence Call pads (name, lit while playing).

## 2026-11-22 · P3-14 Capture
- What changed: a deck's playing loop - or its slicer range (the 8 / 16 / 32 beats on screen) - goes into a sampler slot: the loop row's menu (...) "Capture the loop to the sampler", the pad mode menu "Capture the slicer range to the sampler", or the `CaptureToSampler` action (no default key). It takes the shown bank's first empty slot (else any empty one, else the bank's first), named "Loop 128.0 <title>" with the track's BPM there, so SYNC works at once; the copy is the deck's own frames (`app::copyRange`), and it is saved off the message thread as a 32-bit float WAV in Documents\Devil-DJ\Samples (`writeLoopWav` gained the bit depth), so the file is the same audio, bit for bit.
- Tests (Done-when: captured loop plays back sample-identical): a loop of beats 8-12 on a 128 BPM grid off the block boundaries, from a non-periodic stereo signal: the captured buffer is the deck's frames bit for bit; the sampler plays it back identical to the track (memcmp, after its 2 ms fade-in) and nothing after it; the 32-bit float WAV reads back identical; a captured 4-beat loop looped and synced at its own tempo is not stretched - each time round is the deck's loop exactly; an empty range gives nothing.
- Note (P3-13 ctest): one Release run had the 50,000-row scrolling test at 9.6 ms a frame (limit 8.35; 6.1-6.7 in P2-04) and the search test slow too; the P3-12 build measured the same 9.6 ms then (the PC was clocked down at 1.8 of 3.3 GHz), and the next Release run passed 442/442.

## 2026-11-22 · P3-13 Sampler deck
- What changed: a sampler: 4 banks x 8 slots, up to 8 playing at once. A SAMPLER tab next to FX (the FX / SAMPLER buttons left of that panel) shows the bank's 8 slots - name and BPM, PLAY, ONE / LOOP / GATE, SYNC, gain - with bank buttons 1-4 and the sampler's own channel: LEVEL, its FILTER (color FX) knob, CUE and its crossfader side (A / THRU / B). Right-click a slot: load a file, load the browser's selected track (its library BPM comes along), or empty it. One-shot plays to the end (a press again restarts), loop starts / stops on a press, gate plays while held. With quantize on a start waits for the master clock's next beat. SYNC time-stretches the sample to the master tempo (its BPM from the library, or for a file its length taken as a power-of-two number of beats), started on the beat it stays on it. The deck pads play the bank in Sampler pad mode (Shift+F4; Shift + pad 1-4 = bank). The sampler is the mixer's fifth channel (after the decks) with everything a deck channel has: EQ / filter strip, color FX, pad / release FX, the FX units (their SAMPLER target now works), meters, cue, fader, crossfader. Loading from loop capture and the Beat Maker come with P3-14 / Phase 4; the slots aren't remembered between sessions yet.
- Tests (Done-when: 8 simultaneous looped slots, synced, no xruns): eight loops of 1, 2 and 4 beats at 120 BPM synced to 126 (stretched x1.05) for 20 s: each one's place in its loop matches the master's beats to 1e-6 of a loop, all finite, in 14 % of real time (Release; the check is < 50 %); one-shot (the sample exactly, to its end), loop round and round and stopped by a press, gate, a quantized start silent until its sample, gain; nine at once steals the oldest voice; a new sample stops the old and gives its id back; in the engine: load / play through the sampler channel (its meter, its fader to silence), the settings, stop all, a quantized press begins after the master clock's next beat (within one beat), the replaced buffer comes back for releasing; the panel: banks, mode, sync, play, cue, crossfader side.

## 2026-11-22 · P3-12 Pad FX
- What changed: the Pad FX pad mode (Shift+F3, or the deck's mode button) plays effect presets from the pads: 2 banks x 8 pads, each an effect (any of the 14 beat FX or the 4 release FX) with its beat length, wet and knobs. To start: bank 1 Echo 1/2, Echo 1, Reverb, Flanger 4, Filter LFO 2, Roll 1/4, Trans 1/2, Echo Out; bank 2 Ping Pong 3/4, Spiral 1, Phaser 4, Noise 4, Pitch +7, Freeze 1/2, Brake 2, Spin Back 1. Momentary (on while held, the default) or latched (press on, press off); release presets are held and end the track when let go (P3-11). Each pad has its own effect slot on the deck (after the color FX), so pads don't touch the FX units' settings and come in at once (the bank's effects are made ready behind both decks' pads). Right-click a pad to edit its preset: the effect or release effect, beats, wet, each knob (in quarters), latched, a snapshot of FX1 / FX2 slot 1 as it is now (effect, beats, wet, knobs), or back to the default; Shift + pad 1 / 2 (or the menu) switches the bank, shown on the mode button ("PAD FX 2"). Pads are purple (beat FX) or orange (release FX), full colour while their effect sounds. Presets are saved in the settings (JSON) and come back next time.
- Tests (Done-when: presets persist; keyboard mode triggers them): the defaults and their names; every field of edited presets survives the JSON round trip (as through the settings file); rubbish, missing pads or unknown effects fall back to the defaults and out-of-range values are clamped; a press: momentary on / off, latched toggles from the deck's state and ignores the release, a release preset holds and lets go the release FX; the deck rows' keys are pads 1-8 and Shift+F3 selects Pad FX (both the keys and the mouse go through `app::padFxCommands`); in the engine a pad's effect installed but off leaves the output identical to an engine without it, on changes it and shows in the deck state, off again is identical after its 20 ms fade; the deck view shows the presets' names, the bank on the mode button, the sounding pad lit.

## 2026-11-22 · P3-11 Release FX
- What changed: four hold-to-apply effects that end a track (`dsp/fx/ReleaseFx`, one per channel after the color FX): Echo Out (held: an echo of the beat length on the music; let go: the music is cut in 10 ms and the echo rings out until it has died away), Brake and Spin Back (let go: the sound slows to a stop / spins backwards at 3x and slows to a stop, over the beat length), Filter Sweep (held: a high-pass rising 20 Hz -> 1.5 kHz over the beat length; let go: on up to 15 kHz while it fades out). When it has ended the deck pauses and the channel is normal again for the next play. On screen: ECHO OUT, BRAKE, SPIN, SWEEP in each FX unit's top row - hold them; they act on the unit's deck with the unit's beat length, lit while held / ending. Keyboard: actions `ReleaseEchoOut`, `ReleaseBrake`, `ReleaseSpinBack`, `ReleaseSweep` per deck with no default keys (the keymap had no room left on the deck rows; bind them in keymap.json); Pad FX (P3-12) will trigger them from pads.
- Tests (Done-when: manual test - the owner's; works with Pad FX - with P3-12): idle bit-exact; a second press while held ignored; echo out: the echo still heard after the cut, then silence and finished; brake: the music as it is while held, after the release the 220 Hz sine's zero crossings thin out to under 40 % by 3/4 of the beat, silent after the beat; spin back: faster than the music (3x), finished after the beat; sweep: a 100 Hz tone cut by the rising high-pass by the end of the held beat, finished after the release; in the engine: held -> released -> the deck pauses -> the channel is back to normal and plays at full level again.

## 2026-11-22 · P3-10 Color FX (one knob per channel)
- What changed: the mixer's FILTER knobs can be another effect: a COLOR button in the middle of the mixer (under MASTER) chooses for both channels - Filter (the filter as before, the default), Space (reverb send: left dark, right airy; it rings out when the knob is back at the centre), Dub Echo (a 3/4-beat echo with long feedback: left dark, right bright; rings out too), Noise (rising noise; left closes a low-pass on the music, right opens a high-pass), Crush (left fewer bits, right a lower sample rate) and Pitch (left down, right up, up to an octave, continuous). The knob's label shows the choice and dragging it shows what it does ("airy 40 %", "-3.5 st"). Centre (+-2 %) = off and the signal untouched. The amount follows the knob over 20 ms; a change of character fades the old one out first, and the knobs keep their positions (they take up their new job). Built from the P3-09 effects (`dsp/fx/ColorFx`, in each channel after the strip's filter, before the FX units). Remembered between sessions.
- Tests (Done-when: manual listening test - the owner's; parameter smoothing verified): every character bit-exact at the centre and inside the dead zone; smoothing: a knob jump from the centre to full right takes the amount ~27 % of the way in 5.3 ms and all of it at 20 ms, a jump from full right to full left 20 ms as well, through the centre; a low sine through Crush with the knob moved never steps more than the sine itself; the whole knob swept on 0 dBFS sines (60 Hz, 3 kHz): finite, peaks Space +2.9, Dub Echo +3.5, Noise +3.7, Crush +0.3, Pitch +3.9 dBFS (each output has a safety bend above 0 dBFS that never reaches +6; before it Noise was +6.5 and Pitch +7.3); Space rings out after the centre and is then off; a character change carries the knob over; in the engine the knob keeps its value across a change; the mixer's button and knob labels follow; the knob texts.

## 2026-11-22 · P3-09 Beat FX set
- What changed: 14 effects of our own (`dsp/fx/BeatFx`): Echo and Ping Pong (tempo-synced delay, feedback up to 0.9, a low-pass "tone" in the feedback), Reverb (an 8-line feedback delay network with a Householder matrix; decay, damping, size), Flanger, Phaser (6 all-pass stages), Filter LFO (resonant low-pass), each swept once per beat length from the master clock's beat; Roll (from the next beat-length boundary, that slice repeated), Trans (gate, duty), Spiral (an echo whose time keeps shortening, so its repeats rise), Bit Crush (bits, downsample), Noise (white noise through a band-pass rising over the beat length), Pitch (-12 ... +12 semitones through the key-lock stretcher - it lags the dry sound by the stretcher's latency, ~0.1 s), Vinyl Brake (the sound slowing to a stop over the beat length) and Freeze (the first beat length after switch-on held). Echo, Ping Pong, Reverb and Spiral ring out when switched off (P3-08's tails). Every feedback path has a soft clipper. An FX panel between the waveforms and the browser: per unit its target (deck A / deck B / master), MULTI / SINGLE, the beat length 1/16 ... 16 (arrows; click the number for 1), TAP (tap the effects' tempo instead of the master clock - the engine's new `FxOp::TapBpm`; right-click TAP: back to the clock), and per slot the effect (click to choose), ON (half lit while it rings out) and WET and the effect's first knob (single mode: all its knobs). Keys F5 / F7 (unit on / off), F6 / F8 (slot 1's next effect), Shift+F5 / Shift+F7 (target). To start: FX1 = Echo, Reverb, Flanger on deck A; FX2 = Roll, Trans, Filter LFO on deck B, wet 50 %. Not remembered between sessions yet.
- Tests (Done-when: each effect has a parameter-sweep test - no NaN/Inf, no output > +6 dBFS on 0 dBFS input - and a manual listening note): all 14 swept (all knobs at 0, at 1, the defaults, each knob alone at 0 and 1; at 60 BPM / 1/16 beat, 128 / 1, 200 / 16) on 0 dBFS sines at 60 Hz and 5 kHz, full-scale noise and a full-scale square: all finite; peaks Echo +2.9, Ping Pong +2.3, Reverb +1.8 (it was +6.5 before its output got a clipper), Flanger +1.5, Phaser +5.0, Filter LFO +3.5, Spiral +2.9, Noise +4.1, Pitch +2.9, Roll / Trans / Bit Crush / Vinyl Brake / Freeze 0 dBFS. Behaviour: the echo's first repeat lands exactly one beat later and the next is quieter; roll repeats its quarter beat sample-exact; trans is on for the first half of each beat and silent in the second; the brake is silent after its beat; freeze keeps sounding after its input stops; bit crush at 2 bits gives only the 2-bit levels; the four delays / reverb have tails, the others not. The panel: choosing, ON, F5, F6, beats up / down, tap at 120 BPM, the target cycle.
- Listening note: owner to fill in (each effect on a 128 BPM track at 1 beat, wet 50 %, then knobs and beat lengths).

## 2026-11-22 · P3-08 FX framework
- What changed (no effects yet - those are P3-09 - so nothing to see or hear in the app): the beat-FX plumbing. `dsp/fx/Effect` is the interface every effect will implement: prepare (allocation), reset, process the wet signal in place with the master clock's tempo and beat, a tail flag, a beat length (1/16 ... 16) and normalised parameters (the first is the knob in multi mode). `dsp/fx/FxSlot` puts one in the signal: dry / wet, on / off with a 20 ms send ramp, and the tail - an echo or reverb switched off stops receiving but keeps sounding until it has died away (50 ms under -100 dBFS, at most 30 s); one without a tail fades out in 20 ms; switched on again while ringing it carries on. Off means not a sample touched. `dsp/fx/FxUnit`: three slots in series (multi) or one effect with all its parameters (single). The engine has two units, each inserted on its target: deck 1-4 (in the channel strip after the filter, before the fader, so the meters and the headphone cue include it), the sampler or code deck (accepted; nothing to process until P3-13 / Phase 5), or the master (before master gain and the limiter). Commands `FxSetEffect` (the effect by pointer) and `FxCommand` (on, wet, beats, parameter, target, mode); `AudioEngine::installEffect` prepares and owns effects on the message thread and `collectEffects` deletes the ones the audio thread has let go of - the same hand-back pattern as track buffers, no locks. The engine state shows each unit's target, mode and slots (effect, on, stage, wet, beats). ARCHITECTURE's `FxCommand` gained the slot and parameter index.
- Tests (Done-when: unit tests for tail handling and bypass, bit-exact when off): bypass bit-exact for an empty slot, an effect that is off, the same slot after it was on and has finished, a unit of off slots, and a whole engine with an effect installed but off (two engines side by side, every output sample identical; also with the unit on a target that has nothing to process); tails: a test echo switched off keeps ringing with the dry back at full, carries on when switched on again, goes Off within 3 s and is bit-exact after; a never-ending one is cut after 30 s; an effect without a tail fades in and out in 20 ms without a step; single mode turns slots 2-3 off; on a deck and on the master the effect is heard; replaced and removed effects come back to the message thread and are deleted.

## 2026-11-22 · P3-07 Slicer
- What changed: the Slicer pad mode works. Turning it on (F4, or the deck's mode button) lays a domain over the next 8 beats from the bar the track is in, cut into 8 slices; as the track plays past its end the domain moves on to the next 8 beats (domain shift). Holding a pad rolls that slice - it starts on the next slice boundary, so it is always on the grid, and loops while held; pressing another pad switches the roll, letting it go goes back to the one still held; when the last pad is up the deck is exactly where the track would have been (a slip hold, with or without SLIP on). Domain 8 / 16 / 32 beats from the mode menu or Shift + pad 1 / 2 / 3. The pads light the slice the track is in, or the one rolling; the zoomed waveform marks the domain's 8 slices along the top (numbered, the rolling one brighter). While a slice rolls the master clock follows the track's timeline, so a synced deck stays on the beat.
- Tests (Done-when: manual test on a 128 BPM track sounds on-grid - the owner's; these check the grid side on a 128 BPM grid): the domain starts on the bar (beat 10.3 -> 8..16), shifts to 16..24 as the track passes 16, 16-beat domain, off; a pad pressed in slice 2 waits for the next boundary (beat 10), then rolls beats 13..14 - inside them, in phase with the track to 1e-6 of a beat - and letting go lands exactly where the track would be, with slip off and on; two pads: the last pressed rolls, up again the other one, both up returns; the pads' lights; Shift + pad 2 = 16 beats; a paused deck's pads do nothing.

## 2026-11-22 · P3-06 Pad engine + pad grid UI
- What changed: each deck's pads are a 2 x 4 grid laid out like their keys (Q W E R / A S D F, U I O P / J K L ;), with a mode button beside it (its menu picks that deck's mode); F1-F4 and Shift+F1-F4 set both decks' mode (F1 again in Hot Cue switches A-H / I-P). The modes (`ui/PadModes`, one place for the keyboard and the mouse): Hot Cue (P3-01); Beat Loop - 1/4, 1/2, 1, 2 / 4, 8, 16, 32 beats, the same pad again exits, another size resizes from the loop's start (engine `LoopOp::Beat`); Beat Jump - back / forward 1, 2 / 4, 8 beats; Key Shift - 0, +1, +2, +3 / -4, -3, -2, -1 semitones with key lock (Shift + pad: 0); Keyboard - hot cue A played at those pitches (from pause it plays while held, like a held hot cue; an empty A is set by the first press). Slicer, Pad FX and Sampler can be picked but their pads stay off until P3-07, P3-12 and P3-13 (the plan's order). Colours: each mode its own (loop green, jump blue, key purple, keyboard orange), dimmed, full when it is what plays (the loop size, the key) or the pad is held - by a finger, the mouse or its key. Decks 26 px taller.
- Tests (Done-when: each mode works from keyboard and mouse; pad colours reflect state): the layouts; F1-F4 / Shift+F1-F4 bound, no key conflicts; on the engine: beat loop start / resize from its start / exit, beat jump +4 / -1 beats, key shift with key lock and Shift = 0, keyboard sets A, plays it at +2 from pause while held and returns on release, hot cue set / delete; the deck view: the playing loop size's pad full green and the others dim, back to dim after the exit; a held key lights a beat-jump pad; mouse press / release reach the app for any mode; not-yet modes' pads disabled; the mode button opens the menu; the hot cue page in the button. The keys and the mouse both go through `ui::padCommands`.

## 2026-11-22 · P3-05 Reverse and brake
- What changed: REV on each deck plays backwards (toggle); Shift+X / Shift+, reverse while held (reserved since P1-16). Reverse keeps the tempo, bypasses key lock (crossfaded), wraps loops from their start back to their end and stops at the top of the track; with SLIP on it returns to where the track would be when it ends (a "censor"). Vinyl brake (the rate falls to 0) and spin-back (spun backwards at 3x, slowing to a stop) end paused, as actions (Ctrl+Shift+D / F, Ctrl+Shift+L / ;) and, if chosen, as what PAUSE does: Decks > Pause / stop (pause instantly / brake / spin-back; brake and spin-back times 0.25 ... 4 s, 1 s to start; remembered). Play during a stop takes the deck back to its normal rate - with slip on, to where the track would be (the stop counts as a slip pause). The master clock follows a slipping deck's shadow, and doesn't follow a deck that is reversed or braking without slip (it runs on at its tempo); sync's phase correction waits meanwhile. The status overlay (F12) shows REVERSE / BRAKE / SPIN-BACK.
- Tests (Done-when: manual test - the owner's; these cover the engine): reverse runs back at exactly the rate (also key lock at +5 %) and forward again; stops at the start; in a 1-beat loop it stays inside it, wrapping back to its end; with slip, reverse off lands on the shadow exactly. Brake 0.5 s: half speed at 0.25 s, paused after, a quarter second of track travelled (the ramp's area); spin-back: below -2x after the push, paused after, about a second back; play during a brake: rate 1 again; with slip, play during a spin-back lands on the shadow; PAUSE with the brake style brakes; a paused deck isn't braked. A 200 Hz sine through reverse on / off and a brake: largest sample step 0.71 x the sine's own; with a spin-back (3x as fast) 2.1 x - no clicks.

## 2026-11-22 · P3-04 Slip mode
- What changed: SLIP on a deck (button next to KEY LOCK; Ctrl+Q / Ctrl+U, reserved since P1-16). With it on, looping, holding a hot cue, scratching and pausing (from play) run a shadow playhead at the normal rate (tempo, bend, sync's correction); ending them - loop exit, pad released, hand off the jog, play - jumps to the shadow with the 2 ms crossfade, as if the track had played on. Several at once (a loop and a scratch in it) return when the last one ends. A seek, back cue or slip off while slipping keeps you where you went. A hot cue held with quantize on and let go before its beat doesn't jump at all; a quantized hot loop starts slipping when its jump lands. On screen: SLIP lit (amber while slipping), an amber ghost playhead on the zoomed waveform and the overview. Reverse joins in with P3-05.
- Tests (Done-when: engine test: slip loop of 1 beat for 4 beats returns to exactly +4 beats): a 1-beat auto loop from beat 10 for 96000 samples - the playhead stayed in the loop, the shadow was exactly beat 14 and after the exit the playhead is beat 14 + the block, exactly. The shadow keeps the tempo (+3.7 %, and -2.5 % with key lock). A held hot cue returns on release; quantized and released before its beat: no jump; scratching backwards returns on release; slip pause returns on play, a seek while slip-paused plays from the seek; slip off: a loop exit plays on from the loop; slip off mid-loop; a seek out of a slip loop; a quantized hot loop slips and returns.

## 2026-11-22 · P3-03 Loops
- What changed: one loop per deck in the engine: while it is on and the deck plays forward, the block is split at the exact sample the playhead reaches the loop's end and the playhead goes back to the start plus the overshoot (2 ms crossfade, also with key lock); a seek outside it ends it. `Loop{op}`: auto loop on / off (its size in grid beats, 1/64 ... 512, 4 to start; with quantize on from the grid point at or before the playhead), manual in / out (quantize: in on the beat before, out on the nearest), halve / double (no loop playing: the auto-loop size), reloop (the last loop again from its start) / exit, set (a stored loop). Beat jump while looping moves the loop and the playhead with it (P2-21's open item). Hot loops (P3-01) and memory loops (P3-02) now loop when called - a quantized hot loop starts looping when its jump lands; pressing an empty hot pad, or the memory key, while a loop plays stores that loop. Loop export: the loop as a 24-bit WAV (`app/LoopExport`; the sampler target comes with the sampler). On screen: a loop row on each deck - IN, OUT, LOOP n (lit while looping, the size shown), half, x2, RELOOP / EXIT, and a menu (auto-loop sizes, save as memory loop, export WAV, exit); the loop's span shaded green on the overview and the zoomed waveform. Decks got 50 px taller (the pad and loop rows). Keys (KEYMAP.md): V / / auto loop, 3 / 4 and 9 / 0 halve / double, Shift+V / Shift+/ reloop / exit (all reserved since P1-16), loop in / out Ctrl+X / Ctrl+C and Ctrl+, / Ctrl+. (new).
- Tests (Done-when: engine tests for loop wrap accuracy; no clicks on a sine test): a loop from sample 1000.3 to 25000.7, 600 blocks, the playhead against an exact model of the wrap: worst error 0 samples at rate 1, 1e-11 at +3.7 %, 2e-11 with key lock at -2.5 %, 6 wraps each. A 375 Hz sine: a loop of whole periods - the largest sample step 0.98 x the sine's own (seamless); a loop of 12345.6 samples - 0.71 x (the crossfade, no jump). Auto loop on the beat with quantize, halve / double, beat jump moving it, auto again = exit, the auto-loop size down to 1/64, reloop, exit plays on, manual in / out, a seek out ends it, no grid = no auto loop. A pad stores the playing loop as a hot loop; pressed later with quantize it loops from the next beat. WAV export: 2 s of the track, 24-bit stereo at 48 kHz, the samples match; an empty loop is refused.
- Note: P3-02 and P3-03 went into one commit - both change the engine's command list and the deck, and P3-02 was still being tested when the loop work started.

## 2026-11-22 · P3-02 Memory cues and loops
- What changed: `app/MemoryCues` - up to 10 memory cues and 10 memory loops per track in the library's `cues` (kinds MemoryCue / MemoryLoop, no pad), at the deck's rate: add (not two of a kind within 10 ms; the 11th is refused), rename, recolour, delete, the list by position, the next / previous from the playhead (one at the playhead counts as passed; "previous" also skips one within 0.3 s behind, so pressing it twice goes further back). A call makes it the deck's CUE point (new engine command `SetCuePoint`) and moves the playhead there (with quantize on and playing: on the next grid point, like any jump). Memory loops are called like cues for now; looping them comes with loops (P3-03), and storing a loop from the deck with them. On screen: a MEM button on each deck opens the list (time, CUE / LOOP, name, colour; tap a row to call it; Add here, Rename, Delete), memory cues as small triangles along the top of the overview and the zoomed waveform. Keys (KEYMAP.md): store Ctrl+Z / Ctrl+M (at the playhead; quantize: the nearest grid point), call previous / next Ctrl+3 / Ctrl+4 and Ctrl+9 / Ctrl+0. Tracks outside the library have none.
- Tests (Done-when: CRUD + call tested): add out of order -> listed by position at the deck's rate (44.1 kHz file, 48 kHz deck), the same spot refused, a loop where a cue is allowed, a loop without length and a track outside the library refused; rename, recolour, delete; hot cues not in the list; the 10-cue limit with loops counted apart; across a reopen of the library. Next / previous from the playhead (at a cue, before it, past the last, before the first). The call in the engine: CUE point and playhead there, back cue returns there, clamped to the track. The keys (and no keymap conflicts) and the list panel (rows, Add, a row click calls it).

## 2026-11-22 · P3-01 Hot cues
- What changed: 16 hot cues per track on two pages of 8 pads (A-H, I-P; F1 switches, for both decks). Engine (`SetHotCues`, `HotCue{press / release / delete}`): an empty pad sets a cue at the playhead (quantize: the nearest beat at the resolution); a set pad while playing jumps to it (quantize: on the next grid point, landing on the cue + the overshoot, so the beat carries on); while paused it plays from the cue as long as the pad is held, release goes back and pauses, Play while holding keeps playing - like the CUE button, which it leaves alone. `app/HotCueStore`: the track's cues from the library at the deck's rate (a 44.1 kHz file on a 48 kHz deck), the engine's changes back into the library (a new cue gets its pad's colour: the track colour palette), colour and name edits, "sort by time" (the cues in time order from pad A, colours and names with them). Hot loops are stored and jumped to; looping them comes with loops (P3-03). On screen: a row of 8 pads on each deck (letter, name, colour; press / hold with mouse or finger; right-click: colour, name, delete, sort, page), markers with letters on the overview and the zoomed waveform. Keys (KEYMAP.md, reserved since P1-16): Q W E R A S D F and U I O P J K L ; press / hold, Shift + pad deletes. Also fixed: a quantized jump queued behind another one for the same beat landed far past its target (it now runs at once, without overshoot).
- Tests (Done-when: persist across restarts; keyboard pads trigger them): engine - set at the playhead and snapped with quantize (pad P too), delete; playing, an immediate jump and a quantized one on the next beat within 1 sample of cue + overshoot; two quantized jumps for the same beat; paused, the hold plays from the cue, release returns and pauses, Play while holding keeps playing, the main cue point unchanged; a new track clears them. Library - two cues set by the engine at 48 kHz, a colour and a name, the library closed and opened: the same cues at 48 kHz (within a file sample), colour, name; the engine's delete removes it; sort by time moves the cue with its name; three cues sort. Keys - the pad keys of both decks and Shift, page 1 / 2 slots, release, delete.

## 2026-11-22 · Phase 2 gate, and the mixer remembers itself
- Phase 2 gate (owner, on the laptop): music imported and analyzed, master in the speakers and the next track in the headphones (separate headphone device), two tracks synced, beat jump with quantize - works. What tripped it up: the headphone mix started at "cue + master", so deck A was in the headphones too; the owner turned it to cue only.
- What changed: the mixer's state is saved when the app closes (read from the engine, so the knobs and the menus both count) and restored at start: headphone mix (settings `headphoneMix`; first start: cue only - the headphones prepare the next track), headphone level, crossfader curve, each deck's crossfader side; the Mixer menu ticks follow. Not saved when the engine never ran (no sound card).
- Tests: the settings' defaults (cue only, A / B sides). ctest 398 / 392.

## 2026-11-21 · P2-25 Separate headphone device (added by the owner)
- Why: a DJ needs the master on the speakers and the next track in the headphones at the same time; the owner's laptop lists its speakers and its headphone jack ("Realtek HD Audio 2nd output") as two devices, and Devil-DJ only played to one. (Also found: Windows' "Mono audio" was on - it mixes left and right, so the split-cable layout couldn't work; the owner switches it off in Settings > Accessibility > Audio.)
- What changed: `dsp/DriftBuffer` - a lock-free stereo buffer between two audio threads on their own clocks: the reader resamples (4-point cubic) at writer rate / reader rate, nudged at most +-0.5 % by the fill error smoothed over ~2 s so the fill stays near its target (~20 ms); silent until primed with fresh audio, primes again after running dry; the writer drops what doesn't fit. Output layout `SeparateCueDevice`: the master on the main device's 1/2, the engine writes the cue bus into the buffer. `engine/CueDevice`: opens a second output device of the same driver (at the master's rate and buffer when it can) and plays the buffer from its own callback - a second audio thread with the same rules (RealtimeGuard on it too). Audio settings: a fourth headphone card, "Separate headphones", with the device list (the driver's other outputs) and its state (cue +N ms, or a warning); setting `cueDevice` (empty = the first other device); the device follows when the master device changes. ARCHITECTURE: the new thread, §3.5b.
- Tests (Done-when: unit tests with drifting clocks; two fake sound cards play master and cue at once; the owner hears it): the buffer between clocks 300 ppm fast, 300 ppm slow and equal (48 kHz, 512 / 480 blocks), 48 -> 44.1 kHz and 44.1 -> 48 kHz with drift, 5 minutes each (Release; 1 minute in Debug): no dropouts or overflows after settling, the fill within 35 % of its target, a 1 kHz tone comes out at 1 kHz +-0.5 Hz with no clicks, the channels kept apart; priming, the delay, a stalled reader and a restart. The engine: with the new layout a cue tone reaches the buffer and not the device, a master tone the device. Two fake sound cards on their own threads: the headphone device lists the driver's other devices (not the master's), refuses the master's own and unknown ones, plays the cue tone (peak > 0.1), delay under 60 ms, no dropouts; switching to another device and closing. The settings card: list, enabled with its layout, choosing a device opens it, it paints. The owner's check on the laptop: master in the speakers (Speakers, Realtek) and the cue in the headphones (Realtek HD Audio 2nd output) at the same time - works.

## 2026-11-20 · P2-24 Matcher features v1
- What changed: `analysis/TrackFeatures` - our own DSP, one pass over the mono 22.05 kHz signal (1024-point FFT every 256 samples): per 16-bar window of the grid (30 s windows without one; a short last piece joins the window before) the loudness (dB), onset rate (onsets per second: flux peaks 3x their local median, over a floor), low-band ratio (< 150 Hz) and spectral centroid; the 32-d sound vector (MFCC 1-13 mean and standard deviation over 26 mel bands 20 Hz - 8 kHz, mean centroid, roll-off and flatness, onset rate, low and high ratios); the 48-d groove (average accent on each of the 16 sixteenths of a bar, from the grid's downbeats, in three bands - kick < 150 Hz, snare 150 Hz - 2.5 kHz, hats > 5 kHz - each band centred and scaled, the whole unit length). `featureAnalyzer` runs after the beat analyzer (the groove uses its grid) and stores them raw. Schema v2 migration: `track_features` (with `energy_features`: the raw window inputs, so the energy can be recomputed), `track_embeddings`, `choice_log`, `matcher_models`, `track_neighbors` (MATCHER_SPEC §11), `feature_stats`, and an index on the history's transitions. `analysis/FeatureNormalizer`: z-scores the four energy inputs over every window of the library, weights them 0.35 / 0.25 / 0.20 / 0.20, maps each window to its percentile among all windows (0..1), and writes each track's energy (mean), intro (first window), outro (last) and curve (float16), plus the library statistics (energy z, sound vector mean / sd). The analysis service runs it whenever its queue empties after writing features, so it is recomputed after every import. Statements can bind / read blobs. Analysis version 6.
- Tests (Done-when: unit tests on generated signals - denser clicks -> higher energy; four-on-the-floor vs broken-beat clicks give clearly different groove vectors -; library-percentile normalization recomputed after imports): 16-bar windows (70 s at 128 BPM: 30 / 30 / 9.8 s; 63 s: the short end joined), onset rates of 1 and 4 clicks per beat, louder and denser clicks score higher (raw); 30 s windows without a grid; silence. Groove: four-on-the-floor at 124 vs 128 BPM cosine 0.995, vs broken beat 0.33; unit length, kick accents on the beats. Sound vector: noise flatter and brighter than a tone, drums have onsets and low end, a held tone none; repeatable. Storage helpers (float32, windows, float16). A library of two click tracks normalized (denser = higher energy), two louder ones added and normalized again: the first two move down; curve, intro, outro and statistics written; the schema v2 tables exist. The 100-track analysis-while-playing test (Debug) 25 s with the new analyzer.
- Notes: the energy is relative to the owner's library by design (0.5 = typical for it), so it means little until a real library is analyzed; the matcher (Phase 3) z-normalizes the sound vectors with `feature_stats` and uses the groove cosine directly.

## 2026-11-20 · P2-23 History
- What changed: `library/HistoryRepository` - each app run's history is a session: a History playlist named by its date and time ("2026-11-20 21:13", created with the first play, so a run with nothing played leaves none), shown under History in the browser. A play appends the track to it and writes a `history` row with the deck, the time and the track played just before it in the session (the transition, `previous_track_id`; the first of a session has none). Queries for the Track Matcher: every transition (oldest first), how often A -> B was played, what followed A (with counts). The browser's menu on a history session: "Export tracklist (text)..." - "01. 21:14  Artist - Title" per line (UTF-8; untagged tracks by file name). `app/PlayTracker`: a library track counts once it has been playing 60 s in all since it was loaded (pauses don't count, once per load; files outside the library don't count); the app checks the decks 4 times a second and writes each play through the library's writer thread.
- Tests (Done-when: history survives restart; transitions queryable): two sessions with plays written, the library closed and opened again: sessions newest first, every play in order with deck, time and previous track; the session's playlist holds the tracks in play order and is named "YYYY-MM-DD HH:MM"; transitions A->B, B->C, C->B and A->B again, counts (A->B twice), what followed A; recording into a plain playlist or a missing session fails; the tracklist lines and the exported file (BOM, name, numbered lines); exporting a plain playlist or a missing session fails. The play tracker: 59 s no, 60 s yes, once; pauses don't count; a reload counts again; decks separately; non-library files never.

## 2026-11-20 · P2-22 Key Sync and Key Shift
- What changed: `util/MusicalKey.h` gains transposing, Camelot numbers, harmonic compatibility (the same Camelot number, or one step round the wheel in the same mode), the key a deck is heard in (Key Shift with key lock; without it the tempo's pitch change, rounded to semitones: +6 % = +1) and `keySyncShift`: the smallest move (-6..+6, a tie goes down) that puts a deck on the master's Camelot number (its key or the relative), or - with Options > "Key Sync: compatible keys too" (setting `keySyncCompatible`) - on any key compatible with it. Key Sync (Shift+C / Shift+., reserved since P1-16) transposes the deck once to match the deck leading the clock (else the other deck) as that one is heard; key shift -1 / +1 semitone (Ctrl+1 / Ctrl+2, Ctrl+7 / Ctrl+8, next to pitch bend; KEYMAP.md). Both turn key lock on (a shift is only heard with it; the engine's Key Shift exists since P1-08). The deck header shows the key as heard, with the move: "Eb (+2)", "8B (-1)", "D (+1)" for +6 % without key lock. `DeckState` gains keyShift.
- Tests (Done-when: transposed key shows in the deck header; test with generated chords): the generated C major and A minor chord loops played through a deck with key lock and a shift (+3, -2, +5; A minor -1), rendered offline and run through the P2-15 key detection: Eb, Bb, F, G# minor as expected; key lock at +6 % keeps C; +12.25 % without key lock comes out as D. Key Sync for every pair of the 24 keys lands on the master's Camelot number within +-6 semitones; examples (C vs F#m: -3 to A major; G vs C: +5, with compatible keys 0); compatibility; tempo to semitones. The header text through key lock, shifts both ways, Camelot and the tempo without key lock.
- Note: Key Sync is a one-time transposition (pressed again it matches again); following the master when its key changes later can come with the master / sync work if wanted.

## 2026-11-20 · P2-21 Beat Jump
- What changed: engine `BeatJump{deck, beats}` jumps exactly that many grid beats (variable-tempo grids count their own beats), so the phase is kept; with quantize on and the deck playing it waits for the next grid point (the P2-20 queue) and lands there + the beats, and a jump pressed while one waits adds to it (4 + 4 = 8); clamped to the track; no beatgrid = no jump. `JumpBy{deck, seconds}`: the fine 5 ms jump, at once. Each deck has a jump size (1/8, 1/4, 1/2, 1, 2, 4, 8, 16, 32, 64, 128 beats; 4 to start). Keys (KEYMAP.md): jump back / forward 5 / 6 and - / = (already reserved); fine 5 ms back / forward Ctrl+5 / Ctrl+6 and Ctrl+- / Ctrl+= (held: repeats); size larger / smaller Shift+6 / Ctrl+Shift+6 and Shift+= / Ctrl+Shift+= (Ctrl+Shift+5 is the 5-star rating, so the size went on 6 / =). The deck has jump buttons (back, the size - tap for the list of sizes - and forward) for mouse and touch. Moving a loop with the jump waits for loops (P3-03).
- Tests (Done-when: unit tests; keyboard bindings in KEYMAP): every size back and forward from inside a beat: exactly that many beats (to 1e-6 samples); across a tempo change in the grid; playing with quantize: on the next beat, two presses added up, +8 beats + the overshoot within 1 sample, the beat fraction kept; quantize off: at once; the track's start and end; no grid; the 5 ms jump (240 samples at 48 kHz, twice back). The default keys for all of it, and the keymap still has no conflicts.

## 2026-11-20 · P2-20 Quantize
- What changed: global quantize on / off (the ` key, Options > Quantize, settings `quantize` and `quantizeEighths`) and its resolution (1/8, 1/4, 1/2, 1 beat); the decks show Q (or Q 1/4 ...) while it is on. Engine (`SetQuantize`; `Play` / `Seek` can also be quantized one at a time): each deck has a queue of up to 16 actions that wait for their grid point, and the deck's render is split at the exact sample one falls due. Play from pause starts on the master clock's next grid point (when another deck leads; with nothing playing it starts at once); a cue set while paused snaps the cue and the playhead to the nearest grid point; a jump (seek) while playing happens as the playhead crosses its next grid point and lands on a grid point plus the overshoot, so the phase carries on to the sub-sample (a seek while paused just snaps). Pause (or play / pause again) calls a waiting play off; a new track clears the queue. Hot cues, loop in and beat jump don't exist yet: they use this queue in P2-21 and Phase 3.
- Tests (Done-when: engine test: triggered actions land on beat +-1 sample): quantized play at 1, 1/2, 1/4 and 1/8 beat, pressed at three places in a beat: the deck starts within 1 sample of the master's next grid point, never before it; while waiting it shows one queued action. A jump at rate 1 and at +3.7 % (crossings between samples), at 1 and 1/4 beat: it happens in the block that reaches the grid point, never before, lands within 1 sample of beat 40 + the overshoot, and the beat fraction is the one it would have had without the jump (within 1 sample). Cue snap (1.234 s -> beat 2 at 1/4 beat; off: exact), a quantized seek while paused, play immediate with quantize off or nothing leading, pause / toggle calling a waiting play off, the resolution snapping.

## 2026-11-20 · P2-19 Beat Sync
- What changed: SYNC on each deck (button, C / "." keys - already in KEYMAP.md; command `SetSync`). Each block, right after the master clock advances and before the decks render, every synced deck that doesn't lead: matches the master's tempo as heard, half / double aware (a 64 BPM track follows 128 at its own tempo, on every second beat; the fader range widens if the match needs it, e.g. 100 -> 128 BPM = +28 % on the 50 % range); and its phase: when sync starts (SYNC pressed, or play on a synced deck) and it is more than 2 ms off, one jump into phase (with the deck's 2 ms fade); after that a proportional rate nudge, at most +-0.5 %, aiming to close the error in 50 ms (`Deck::setRateCorrection`). Sync lock: a synced follower's tempo fader (and nudge / reset) sets the leader's tempo so the follower gets what was asked for - all synced decks move together; the leader's fader moves the followers. The clock's Auto mode now prefers a playing synced deck as the leader, else any playing deck with a grid (a synced deck needs someone to follow). The deck shows MASTER on the leader; the status overlay shows SYNC and the phase error in ms.
- About "converges < 1 beat" (PLAN): at the +-0.5 % limit only errors up to ~2 ms can close within a beat, so anything larger is snapped when sync starts; the nudge then only handles small errors and drift: 1.5 ms -> under 0.05 ms within one beat at 128 BPM.
- Tests (Done-when: two click tracks at 124 and 128 BPM, synced, stay within 1 ms for 10 minutes, offline render): deck A (128) on the master, deck B (124) alone on the headphones, B started mid-beat with SYNC: over 10 minutes all 1,279 beats within 0.021 ms (one sample at 48 kHz, the detector's resolution), B at exactly +3.226 %; Debug renders 2 minutes (ctest's limit). Also: 64 BPM under a 128 BPM master (within 1 ms, tempo unchanged); 1.5 ms off -> nudged under 0.05 ms in one beat; 30 ms off at sync -> one jump, then under 0.05 ms; sync lock both ways (follower +5 % -> the master at 124 x 1.05; master -2 % -> follower follows; still within 1 ms); sync off keeps the tempo and stops correcting; the range widening.
- Notes: with key lock the stretcher delays the audio a little against the playhead (P2-14 note); both decks with key lock on stay aligned with each other, one with and one without may be a few ms apart - not measured yet.

## 2026-11-20 · P2-18 MasterClock
- What changed: `engine/MasterClock` - the master BPM and beat (double beats), advanced once per render chunk on the audio thread before the decks render; real-time safe. Source: Auto (the deck that leads while it plays, else the first playing synced deck with a grid), one chosen deck, or the internal tempo. A deck that takes over gives the clock its phase and keeps the clock's bar count (its grid beat plus the nearest whole bars); with no deck leading the clock runs on from where it was at the internal tempo, which takes over the last leading deck's tempo - so the beat never jumps. `beatAt(sample)` / `sampleAt(beat)` on the engine's new absolute sample clock, for the scheduler. Engine: commands `SetClockSource` (mode, deck) and `SetInternalTempo` (20-300 BPM), each deck's beat and heard BPM (grid BPM x tempo) passed in at the block start; `EngineState` gains sampleClock, masterBpm, masterBeat, masterSource, clockMode, internalBpm; `engine.masterClock()` for audio-thread code. The status overlay (F12) shows the clock: BPM, who leads, bar and beat. Until the sync buttons (P2-19) every deck counts as synced.
- Tests (Done-when: unit tests for phase continuity across tempo changes): 10 minutes of random block sizes (1-2,048 samples) with 100+ random internal tempo changes (60-200 BPM): every block starts exactly where the last ended (largest jump 0), the beat equals the integral of the tempo to 1e-7 beats after ~1,000 beats, the sample clock exact. A leading deck: the clock takes its phase and the nearest whole bars (within 2 beats of where it was), follows its beat exactly through a +6 % tempo change with no jump between blocks; the deck stops -> the clock runs on from the same beat at the deck's tempo; it starts again -> leads again, bars kept. Who leads: Auto stays with the leading deck, then the first other one; no grid, not synced or a nonsense tempo can't lead; a chosen deck only while it plays; Internal. In the engine: a playing deck with a 124 BPM grid leads (tempo, phase), +6 % follows, the source commands, the sample clock.

## 2026-11-20 · P2-17 Analysis cache
- What changed: `analysis/WaveformCache` - the `<content hash>.wfm` file of ARCHITECTURE §8 in %LOCALAPPDATA%\Devil-DJ\cache: the 3-band detail (150 points per second) and the overview as 8-bit sqrt-scaled levels (~0.9 KB per second of audio, a 5-minute track ~270 KB), written through a temporary file and a rename; version, size and header checked on read. The analysis service writes one for every track it analyzes (from the full-rate audio it decodes anyway; only for plain hash names). The track loader hashes the file first, reads its cache and hands the waveform to the decks at once (`onWaveformPreview`) - the zoomed waveform and the overview show it from the start, with the title "(loading)", until the decoded track is on the deck; the loaded track then uses the cached waveform instead of building it (re-labelled for the deck's rate: 44.1 and 48 kHz both give exactly 150 points per second). With no cache, or one that doesn't fit the decoded length, the loader builds the waveform and writes the cache.
- Tests (Done-when: loading an analyzed track shows its waveform in < 100 ms): second load of the 10-minute MP3 (Release): its waveform after 3.5 ms, the audio decoded after 845 ms; Debug (a 5 s MP3, ctest's limit): 3 ms; the delivered track's waveform is the cached one; the first load (no cache) shows no preview and writes the cache. Cache file: round trip within the 8-bit step, exact size, a 10-minute file read in 7 ms (Release) / 11 ms (Debug); wrong magic, other version, cut short, empty, missing -> nothing. Re-labelling 44.1 -> 48 / 22.05 / 88.2 / 96 / 192 kHz, refused for 44 kHz. The analysis service writes a cache per track at the file's rate (and none for odd hash names). The views draw the preview and drop it when the track reaches the deck.

## 2026-11-20 · P2-16 Loudness
- What changed: `analysis/Loudness` - our own ITU-R BS.1770-4 integrated loudness: K-weighting (the stage-1 high shelf and stage-2 high pass, worked out for any sample rate from the analog design; at 48 kHz they equal the coefficients printed in the standard), mean squares per 100 ms, 400 ms blocks with 75 % overlap, absolute gate -70 LUFS, relative gate -10 LU; left / right weight 1. `AnalysisService::loudnessAnalyzer` measures the full-rate stereo (not the 22.05 kHz mono the other analyzers use; a mono file counts as it plays, on both channels) and writes tracks.loudness_lufs; analysis version 5. Auto Gain: when a library track loads, its deck's trim is set to target - loudness (within the trim's +-12 dB); a track loaded before it was analyzed gets its trim when the result comes in, but only while the deck is stopped and nobody has moved the trim. Options > Auto Gain: on / off and the target (-8, -10, -12, -14 LUFS; settings `autoGain`, `autoGainTarget`). The trim is worked out at load from the stored loudness, so changing the target needs no new analysis (auto_gain_db stays empty).
- Tests (Done-when: test vectors - generated sine at known level - within 0.1 LU): the generated 1 kHz stereo sines at -20 and -6 dBFS; sines made in the test at 44.1 / 48 / 96 kHz and -10 / -23 / -33 dBFS, stereo and mono (3 dB less), all within 0.1 LU; the K-weighting coefficients at 48 kHz equal the standard's to 1e-9; the gates (-36 / -23 / -36 dBFS -> -23: the quiet parts gated out; -26 / -20 halves average; silence and -75 dBFS left out; silence, only under -70 and under 400 ms give no loudness); bass counts less and the top more than 1 kHz; Auto Gain arithmetic and clamping; the analyzer.
- Open: the default target (-10 LUFS for now) is meant to be chosen by listening (PLAN). Loud modern club tracks (around -7 to -9 LUFS) come down 1-3 dB; older or quieter ones go up, up to the trim's +12 dB, which can push their peaks into the master limiter.

## 2026-11-20 · P2-13 follow-up: beat tracker v2 (live recordings, octave case)
- Why: the owner's eval set (34 tracks with a BPM tag in the music folder; the other ~1,700 have none or a "0") gave 23 of 34 within +-0.5 BPM (67.6 %, target 90 %), weakest on loose live recordings, plus one half-tempo result.
- What changed (`analysis/BeatTracker`): on live tracks the constant fit kept only a cluster of the beats (e.g. 41 of ~380), because it judged every beat against one straight line while the band drifts by whole beats over a song. Now: the constant fit's outlier gate tightens pass by pass; the beats are split into straight pieces; a track where most beats sit in pieces at one exact tempo is steady (the odd pieces are slips of the beat chain), and its constant grid is refitted on the beats in phase with them (e.g. a 128 BPM track that came out 127.55 is now exactly 128.00); a track that isn't steady and whose constant grid misses most beats is followed again with a looser beat chain and gets a tempo-following grid (up to 16 anchors, one per tempo change) when that keeps clearly more beats on the grid; its BPM is the average. The tempogram also counts half the beat lag when choosing its peak (a steady drum loop with eighth-note hi-hats read as 2/3 of its tempo). Range 70-200 BPM (was 180). Analysis version 4, so every track is analyzed again once (locked grids stay). The eval report gained diagnostics columns (beats used, drift, constant-grid hits, following-grid hits, steady share, anchors) and counts the files it skipped.
- Results on the eval set: 25 of 34 within +-0.5 BPM (73.5 %, was 67.6 %). Beats within 25 ms of the grid on the live recordings, before -> after: 9 % -> 69 %, 25 % -> 64 %, 9 % -> 60 %, 15 % -> 76 %, 12 % -> 43 %, 14 % -> 49 %; steady tracks unchanged or better. Of the 9 still outside +-0.5: 4 come out at an exact whole tempo 1-2 BPM from the tag (132.00 / 130, 128.00 / 130, 138.00 / 137, 85.00 / 84) - most likely rounded or guessed tags, to check by ear with the metronome; 3 are loose live recordings (off by 1-6 BPM against the tag, which is itself only an average for such a track); 1 is 0.65 off; 1 is the half-tempo track.
- The half-tempo track (tag 179, found 90): left alone on purpose. Two ways of doubling slow tempos were tried (doubling when the music hits as hard halfway between the beats; choosing among the tempogram's peaks by how well their beats sit on the onsets): neither tells a 90 BPM ballad from a 180 BPM song, and the second turned a correct 117 into 78. Such a track is one click to fix: GRID > BPM x2.
- Tests: a 2-minute synthetic live band (kick / snare / eighth hi-hats, the tempo wandering about +-3 % over tens of seconds, hits off by a human 6 ms): variable grid, 11 anchors, 100 % of the beats within 25 ms (a constant grid at the same average: 12 %), average BPM within 0.5; steady programmed drums at 124: one constant grid, BPM within 0.02, 99 % of the beats within 5 ms; the multi-anchor JSON. All P2-13 click-track tests unchanged (BPM error < 0.002, first beat < 0.2 ms); the 10-minute metronome test still 0.125 ms.

## 2026-11-20 · P2-15 Key detection (our own)
- What changed: `analysis/KeyDetector` - our own chromagram key finder: 8192-point FFT every 2048 samples (22.05 kHz mono, Hann), spectral peaks from C2 to C7 refined with a parabola through the log magnitudes; tuning estimated as the weighted circular mean of the peaks' deviation from equal temperament (A = 440) and taken out; peaks into 36 bins per octave folded to 12 pitch classes; each frame's chroma normalized and weighted by its loudness (silent frames skipped); Pearson correlation with the Krumhansl-Kessler major / minor profiles at all 12 roots; key + confidence (fit x lead over the runner-up) + tuning. `AnalysisService::keyAnalyzer` writes musical_key / key_confidence; analysis version 3, so every track is analyzed again once (a track with no key found keeps its tag key). `util/MusicalKey.h`: musical names, Camelot codes, relative / fifth relations. Display setting: Options > Show keys as > Musical / Camelot (setting `keyNotation`): the library's Key column (sorting by key follows the Camelot wheel when Camelot is on: 1A, 1B, 2A ...), the decks (the loaded track's key next to the BPM, updated when analysis finishes); the key filter and the smart-playlist key list show both ("F#m  11A").
- Tests (Done-when: all 24 generated chord loops detected correctly; eval-set accuracy reported): all 24 `keys/` loops exact (lowest confidence 0.67, smallest lead over the runner-up 0.115, tuning within 3 cents); A major and F# minor progressions in other voicings at 0, +35 and -40 cents: key exact, tuning within 5 cents; silence / too short: no key; white noise less confident than a chord loop; the analyzer sets key and confidence and leaves silence alone; names and Camelot for all 24 keys parse back through the tag parser, relative / fifth helpers; the table's Key column in both notations and the Camelot sort order; the deck shows its key; setting default. ctest 356/356 Debug, 350/350 Release, 0 warnings. Release app starts and closes cleanly. P2-14 CI passed.
- Eval set: the hidden test `DevilDJTests.exe "Key detection: the owner*"` with `DEVILDJ_EVAL_DIR` set reads known keys from `key.csv` ("file name,key" per line, "Am" / "8A" / ...) or the files' key tags, writes `eval-key-report.txt` (exact, relative / fifth, confidence, tuning per file) and checks >= 75 % exact and >= 90 % with relative / fifth. Not run yet: it needs the owner's tracks (the result goes here when it is).

## 2026-11-20 · P2-14 Beatgrid model + editing
- What changed: `util/Beatgrid` - up to 16 anchors (beat index, sample, BPM until the next anchor, which beat of the bar it is), a plain fixed-size value the audio thread can hold; mapping both ways (before the first / after the last anchor at their tempo), bar position (4/4), nearest beat; edits: shift by samples / ms, downbeat one beat earlier / later (the bar phase turns, the beats stay), set downbeat here (the nearest beat moves exactly to the position and becomes beat 1), BPM x2 / /2 (the first beat stays), rescale to another sample rate; `anchors_json` read / write (the analysis' and the importers' format); `TapTempo` (least squares over the last 16 taps, a 2 s pause starts over). Engine: `SetBeatgrid` / `SetMetronome` commands; each deck holds its grid (cleared when a new track comes, until the app sends that track's grid); after each chunk the deck's beats crossed between the playhead's old and new position start a 15 ms click on the cue bus at the exact sample (2 kHz and louder on downbeats, 1 kHz otherwise), so it follows tempo changes and only clicks while playing forward; the deck state reports grid, lock, beat, bar beat, grid BPM, metronome. The engine's command queue moved to the heap (a command is ~0.5 KB with a grid in it: 1,024 of them overflowed a test's stack). `library/BeatgridRepository` (get with the track's sample rate, set also writes tracks.bpm and bpm_locked so analysis leaves a locked grid alone). App: when a deck loads a library track, its grid is read at the file's rate and scaled to the deck buffer's rate; analysis results for a loaded track arrive on the deck too. Tools (each deck's GRID menu, TAP button, and Ctrl+Shift keys - KEYMAP.md: set downbeat Z/M, 1 ms earlier / later A,S / J,K (held: repeat), downbeat one beat earlier / later Q,W / U,I, BPM x2 / /2 E,R / O,P, tap X / ",", metronome C / ".", lock V / "/"): edits go to the deck at once and are saved at the file's rate; an edited (or tapped) grid is locked. Tap tempo takes the tempo fader out (the taps are in the playing track) and puts a beat at the playhead. The deck shows the grid's BPM (x tempo), BEAT n while playing, MET and GRID LOCK; the waveforms draw a line on every beat, red on downbeats (instead of second ticks).
- Tests (Done-when: grid edits persist; the metronome stays on the grid for 10 minutes on a 128 BPM click track): a 10-minute 128 BPM click track gridded by the beat tracker, played through the engine with the metronome on the headphone outputs: all 1,279 clicks within 0.125 ms of the track's own clicks, first and last the same (no drift) - Release; Debug plays 2 minutes (ctest's limit). At +6 % tempo 0.02 ms; downbeats louder; off = silence; a new track clears the grid. Edits persist: read at 44.1 kHz, scaled to 48 kHz, x2, /2, +10 ms, downbeat moved, locked, saved, library reopened -> the same grid (within the JSON's whole samples), locked, BPM and bpm_locked in the track. The model: constant and multi-anchor mapping, bar positions, every edit, rescaling, JSON round trip and 7 bad inputs, tap tempo (4 taps, fit, restart after a pause). Waveform: red line on the downbeats, grey on other beats, none without a grid. ctest 350/350 Debug, 344/344 Release, 0 warnings. Release app starts and closes cleanly.
- Notes: with key lock on, the stretcher delays the audio a little against the playhead, so the metronome may click slightly ahead of the beat (not measured yet; Sync / Quantize in P2-19 / P2-20 will need the same correction).

## 2026-11-20 · P2-13 Beat tracker v1
- What changed: `analysis/BeatTracker` (own code, from the plan's description) - onset envelope: 1024-point FFT (`analysis/Fft.h`, own radix-2) every 128 samples at 22.05 kHz (172 frames per second), spectral flux of log-compressed magnitudes (all bands, and < 200 Hz separately), local mean removed, unit variance; tempo: autocorrelation of the envelope, comb filter over the beat lag and its 2nd to 4th multiples, searched 70-180 BPM in 0.02 BPM steps, a flat prior inside 85-175 BPM falling off outside, then octave rules (the faster of two tempos that both fit 85-175 when its comb score is at least 90 %; a tempo outside the range halves / doubles into it); beats by dynamic programming (onset + best previous beat 0.5-2 periods back, penalty 400 x log(gap / period)^2), sub-frame positions by parabolic interpolation, leading / trailing beats in silence dropped; a constant-tempo grid by least squares on the beat times with outliers (> 15 % of a period) dropped over 3 passes - the BPM is the fit's period, so it is far finer than the tempogram step; downbeat: the bar phase of 4 whose beats have the strongest onsets (low band x2); drift: 16-beat windows refitted, variable tempo when one is > 1 % off. The flux marks an onset ~15.5 ms before the sound starts (a sound entering the edge of the centred window already raises the log flux): measured on all five click tracks and corrected. `beatgridJson`: one anchor at the first beat. Plugged into the analysis service as `beatAnalyzer`; `kAnalysisVersion` is now 2, so libraries analyzed by P2-12 get BPMs and grids at the next start (locked BPMs / grids stay).
- Tests (Done-when, generated click tracks: BPM error < 0.02 and first beat < 5 ms): 90 / 120 / 128 / 140 / 174 BPM and the padded 128 - BPM errors 0.0001-0.0017, first beat errors 0.05-0.13 ms, accented downbeat found, no drift. Also: an accent on the 3rd click -> first beat is beat 3 of the bar; 120 -> 126 BPM drift flagged variable; +-2 ms jitter at 128 not flagged, BPM within 0.05; 87 and 174 keep their tempo, 60 doubles to 120; silence, noise and 3 s of clicks give no grid; the JSON. Analysis with beats: 20 ten-minute MP3s analyzed in 19.8 s while two decks played with key lock, 0 xruns, peak callback load 9 %. ctest 341/341 Debug, 335/335 Release, 0 warnings. Release app: the version bump re-analyzed the 44 test tracks in ~4 s; the click tracks show 90.00 / 120.00 / 128.00 / 140.00 / 174.00.
- Owner check still to do (Done-when, eval set): put >= 50 tracks with known BPM in a folder, with a `bpm.csv` ("file name,bpm" per line) or correct BPM tags, then run `$env:DEVILDJ_EVAL_DIR = "D:\path\to\folder"; .\build\windows-x64\tests\DevilDJTests_artefacts\Release\DevilDJTests.exe "[.eval]"`. It writes `eval-bpm-report.txt` in that folder (per track: known, found, error, octave errors) and passes when >= 90 % are within +-0.5 BPM. The 15.5 ms onset correction is from clicks; real music's attacks may shift it a little - the report's first-beat column will show it.

## 2026-11-20 · P2-12 Analysis service
- What changed: `analysis/AnalysisService` - a queue of track ids (no repeats; `prioritize` puts one at the front, for a track just loaded on a deck), cores - 1 workers (at most 4) at the lowest thread priority (`util::lowestThreadPriority`; the decoder's and resampler's helper threads inherit it), per-track progress and overall counts (`status()`), pause, `waitUntilIdle`. Per track: the path from the library, the app's decoder (`engine::decodeTrack` behind a `Decoder` function - analysis stays free of the engine and JUCE), the mono 22.05 kHz signal (sinc resampler, a shorter kernel than playback), the analyzers, results written in batches (one transaction per up to 25 tracks or ~1 s) with `analysis_version` = `kAnalysisVersion` (1: exact duration and sample rate - BPM / grid / key / loudness analyzers plug in with P2-13..16); a failed decode stores `-version` so it isn't retried until the version changes; locked BPM / beatgrids are left alone; stopping drops the track in progress (it stays not analyzed and is picked up at the next start). In the app: the service starts with the library, queues every present track with an older version, imports (folders, playlists, other software's libraries) queue their new tracks, and the browser shows "Analyzing 12 of 500" while it works. The browser now refreshes at most ~2.5 times a second while changes stream in (one refresh of 50k ids takes ~30 ms).
- Tests (Done-when: 500 tracks analyze in the background while two decks play with no xruns): Release - 500 MP3s imported and analyzed (Media Foundation decode, resample) in ~2.5 s while two decks played with key lock on a fake sound card at 48 kHz / 256: 0 engine and 0 device xruns, no audio-thread allocation, peak callback load 10-12 %, the decks still playing (measured with the CPU at 2.0 GHz). Hidden `[.perf]` test: 20 ten-minute MP3s (200 minutes of audio, ~230 MB decoded per worker) in 5.6 s, 0 xruns, peak 23 %. Debug runs 100 tracks without key lock (Debug can't run two key-locked decks in real time even without analysis). Also: queue / repeats / failed track / version per result / exact duration / mono at 22.05 kHz / workers at the lowest priority / batched writes; locked BPM and grid kept while other results land; prioritize goes first; stopping mid-way keeps what finished and the next start does the rest. ctest 338/338 Debug, 332/332 Release, 0 warnings. Release app: at start "44 tracks to analyze", done 1.4 s later (the 3 missing files skipped), clean shutdown.

## 2026-11-20 · P2-11 Library backup
- What changed: `app/LibraryBackup` - a backup is a zip with `library.db` (a consistent copy made with SQLite `VACUUM INTO` as a job on the database's writer thread, so no write is half in it), `settings.xml` and `manifest.txt` (time, library version); written as `.partial` and renamed when complete. Automatic: at every start, if the newest automatic backup is older than 20 hours, `auto-YYYYMMDD-HHMMSS.zip` in `%APPDATA%\Devil-DJ\backups` on a low-priority thread, then only the newest 7 automatic ones are kept (hand-made ones are never deleted). Options menu: Back up library now... (choose where; default `backup-<time>.zip` in the backups folder), Restore library from a backup..., Open backups folder. Restore is two steps because the library is open: the zip is checked (it has a library, it opens, `PRAGMA integrity_check` is ok, its version isn't newer than this app's) and unpacked next to the live files as `*.restore`; Devil-DJ offers to quit; at the next start, before the settings or the library are read, the current files are kept as `*.before-restore`, the old WAL / SHM are deleted (they would corrupt the restored file) and the backup goes in; a message says it was restored. `Settings::defaultFile()` for that.
- Tests (Done-when: restore test): a library with 3 tracks, a playlist and a cue plus a setting; backed up (the zip's entries and manifest checked, no .partial left); then a track deleted, one added, the playlist renamed and the setting changed; restore staged, a stale WAL put next to the live file, the restore applied: the tracks, the playlist name and order, the cue and the setting are back, the stale WAL is gone, the previous files are kept. Refused without staging anything: not a zip, a zip without a library, a broken database, a library from a newer version. Automatic: due when none / older than 20 hours, not 11 hours after; pruning keeps the newest 7 automatic, never a hand-made one; runAutomatic makes `auto-20261120-120000.zip` with a library in it, and nothing an hour later. ctest 334/334 Debug, 328/328 Release, 0 warnings. Release app: the first start made `auto-20261120-022919.zip` in the backups folder, clean shutdown.

## 2026-11-20 · P2-10 Missing files
- What changed: `library/MissingFiles` - `scanForMissingFiles` checks every track's file and keeps `tracks.missing` up to date both ways (runs in the background at every start, quietly, and from Decks > Check for missing files); `relocateMissingFiles(folder)` indexes a folder and its subfolders by file name (ignoring case), takes the file with the same size, and when several match the one with the same content hash; a file that is already another library track isn't taken; the paths change in one transaction, the track ids don't, so cues, playlists, tags and ratings stay linked. Importing a folder that holds a missing track's file (same content) now relocates that track instead of calling the file a duplicate (`ImportResult::relocated`; "2 moved files found again"). In the browser: "Missing files" in the tree lists them (right-click: Check for missing files now, Relocate missing files (search a folder)...); missing tracks are drawn in red in every list; right-click a missing track -> Relocate (search a folder for it)...; loading one says "File not found ... (right-click > Relocate to find it)" and marks it missing. Decks menu: Check for missing files, Relocate missing files (search a folder)... Both run on the library worker thread (`LibraryTask`), the result in the status line ("Found 12 of 14 missing files").
- Tests (Done-when: moving a folder and relocating restores all links): 4 tracks in nested folders (one Korean) with a playlist order, a hot cue, a memory loop, a tag and a rating; the folder renamed / moved; the check finds 4 missing; relocate finds 4 of 4; same ids, new paths, not missing, playlist order, cues, tag and rating all intact; checking again changes nothing. Relocate rules: a renamed-in-case file, two same-name same-size look-alikes (the content decides), a same-name file of another size left alone, limiting to chosen tracks; importing the missing track's file relocates it, a real copy stays a duplicate; a file that came back is cleared by the next check. Browser: the Missing files view, rows marked, the load message, both menus. Older tests updated for the new tree row (and one now waits for the write its load triggers). ctest 331/331 Debug, 325/325 Release, 0 warnings. Release app: the start-up check ran (47 checked, 3 missing - test tracks whose temp files are gone), clean shutdown.

## 2026-11-20 · P2-09 Importers from other software
- What changed: Decks > Import library from other software (XML)..., or drop the .xml on the browser, or `--import=`. Two formats, read with our own code from their public structure: "DJ library XML" (the DJ_PLAYLISTS format other DJ software exports - the owner chose a neutral name over the brand name, see CLAUDE.md) and the iTunes / Apple Music "Library.xml" property list; the format is picked from the root element. `library/XmlReader`: a small XML reader (elements, attributes, text, named and numeric entities, comments, CDATA, declaration, DOCTYPE skipped; no external entities, no DTD processing, depth limit). `library/ForeignLibrary`: both files become one neutral description (tracks with title / artist / album / genre / comment / BPM / key / rating / colour / play count / date added / sample rate, cues and loops with pad, label and colour, tempo markers, a playlist tree), then `importForeignLibrary` imports the files that exist (the normal importer: tags, cover art, analysis queue), finds our track for each (by path, else the same content elsewhere), copies rating (0-255 or 0-100 scales -> stars; an iTunes "computed" album rating is ignored), colour, BPM (unless locked), key, play count (the higher), comment (only into an empty one) and the date added; adds the cues (hot cue / memory cue, hot / memory loop with its length, fade-in / out -> mix in / out; positions in samples at the file's sample rate) and a beatgrid from the tempo markers (`beatgrids.anchors_json`, beats counted between markers) only to tracks that have none, so importing again adds nothing; rebuilds the playlists (folders, order, a track listed twice, entries by id or by location) inside a new folder "Imported <format> <date>". iTunes: the library itself and the built-in Music / Movies / ... lists are skipped, folders are linked by their persistent ids, streams skipped. Missing files are skipped and listed in the log; the status line sums it up.
- Tests (Done-when: hand-written fixtures in `tests/data/fixtures/` import cues and playlists correctly): the XML reader (entities, CDATA, comments, DOCTYPE, BOM, 9 kinds of broken XML); file locations (localhost, ///, %-escapes, raw UTF-8, UNC); the DJ fixture parsed field by field (4 tracks, 6 position marks of 5 kinds, 2 tempo markers, the tree); imported into a real database with generated audio (3 tracks, 1 missing): metadata, all 6 cues with kind / pad / sample position / loop length / label / colour, the beatgrid JSON, the playlist tree in its folder with order and the missing track left out; importing again adds no tracks, cues or grids; the iTunes fixture parsed and imported (ratings, computed rating ignored, BPM, play count, comment entity, date, folder before / after its playlist). ctest 328/328 Debug, 322/322 Release, 0 warnings. Ran the Release app with `--import=` on the filled-in DJ fixture: 3 of 4 tracks, 6 cues, 1 beatgrid, 3 playlists, the missing file logged, clean shutdown.
- Notes: the beatgrid is stored for P2-14 (beatgrid model); nothing reads it yet. A second import of the same file makes a second playlist folder (the tracks, cues and grids aren't duplicated).

## 2026-11-20 · P2-08 Tags, ratings, colours
- What changed: on the selected track(s) in the browser - rating: Ctrl+Shift+1..5 / Ctrl+Shift+0 (the keymap had them since P1-16, now they do something), a click on a star in the Rating column (drawn as five fixed slots; the same star again clears), right-click -> Rating; colour: Devil-DJ's own palette of eight (`ui/TrackColours.h`: red, orange, yellow, green, aqua, blue, purple, pink + no colour; colours other programs wrote are kept as they are), a click on the colour cell or right-click -> Colour; tags: right-click -> Tags - each category as a submenu with its tags (ticked when every selected track has it; a click toggles), uncategorised tags, New tag... / New tag in <category>... (also tags the selection), New category..., Rename / delete. New Tags column (names, sorted, sortable). `TrackRepository::setRating` / `setColour` change one field (and notify). Writes go through the database writer in one transaction per edit; the table, the filter choices (colours by palette name) and smart playlists follow. Fixed on the way: a refresh after an edit kept only one of several selected tracks selected, so the next edit missed the others - it now keeps them all.
- Tests (Done-when: persisted and filterable): the repository setters (validation, change notes, other fields untouched); ratings on several tracks, the table shows them, the star a click hits, a simulated click on the third star rates 3 and again clears, the menu ticks the current rating, the rating filter finds them, and after closing and reopening the library they are still there and still filter; colours on several tracks, the palette menu with ticks, the colour filter, No colour, after a reopen; tags - a category, a tag made in it from the menu tagging the selection, ticks only when all selected have it, toggling on / off, the Tags column and sorting by it, rename tag / category (the filter list follows), the tag filter with one and two tags (all of them), after a reopen, deleting a tag and a category. ctest 322/322 Debug, 316/316 Release, 0 warnings. Release app starts and closes cleanly. Screenshots regenerated (stars, Tags column).

## 2026-11-20 · P2-07 Smart playlists
- What changed: `library/SmartRules` - rules of field (title, artist, album, genre, comment, tag, BPM, key, rating, colour, year, length, date added, last played, play count), operator (contains / doesn't / is / is not / starts with / more / less / between / in the last N days / not in the last / empty / not empty; each field offers only the ones that fit) and value(s), combined with all (AND) or any (OR). `toSql(rules, now)` gives an SQL condition on `tracks t` with its parameters in order: LIKE with % / _ / \ escaped, text equality ignoring case, NULL-safe "is not" / "doesn't contain" (an unknown key counts as "not Am", never played as "not in the last 7 days"), lengths in seconds -> the column's ms, whole numbers for keys / ratings / colours, days relative to now, tags by name through track_tags, no rules = the whole collection; an operator that doesn't fit its field is refused. Rules are stored as JSON in `playlists.rule_json` (own small reader for this format; unknown fields / operators fail instead of being dropped). In the browser: right-click Smart playlists -> New smart playlist... (starts with a BPM 120-128 rule), a smart playlist -> Edit rules..., Delete...; the editor dialog has the name, match all / any, rule rows (field, operator, one or two values, a key list for Key, "days" / "stars" / m:ss / #RRGGBB hints), + Add rule, - per row, and a live "37 tracks match" count; Save waits until every row is filled in. Showing a smart playlist runs its rules each time, so it follows new imports, edited tracks, tags and edited rules; the search box and filters work on top; no reordering or removing (its order isn't stored). Broken rule JSON shows an empty list with the reason.
- Tests: Done-when - rule -> SQL for every kind of field and operator (exact SQL and parameters), escaping, reversed ranges, all / any, no rules, refused combinations, and every operator the editor offers producing SQL; the SQL run against a real database (17 rule sets, including %-in-text, case, NULLs, ratings 0 = unrated, days, tags); JSON round trip (quotes, backslashes, Korean) and 8 kinds of bad JSON. Editor: values as typed (5:30, #E03030, 127,5) and back; rows / rules / count / Save; every field / operator pair set up and read back. Browser: created, listed under Smart playlists, shows its matches, a new matching track appears and an edited one leaves, edited rules apply at once, search on top ("0 of 1 tracks"), the editor's count, broken stored rules. A smart playlist without rules now shows the whole collection (the P2-04 tree test expected an empty one). ctest 318/318 Debug, 312/312 Release on mains power. Release app starts and closes cleanly. Screenshot `docs/images/p2-07-smart.png`.
- Notes: during this task the laptop ran on battery and also slept mid-run (one ctest run showed a 9,044 s "timeout" on the scroll test); on battery the P2-04 scroll test and a Debug sort check missed their bounds again. The Debug sort check now has a sanity bound (2 s) like the other Debug timings; the Release numbers are what count, measured on mains.

## 2026-11-19 · P2-06 Playlists
- What changed: in the browser, right-click the tree: Playlists / a folder -> New playlist, New folder, Import M3U / M3U8 playlist...; a folder -> Rename..., Delete... (with everything inside); a playlist -> Rename..., Export as M3U8..., Delete... (asks first; the tracks stay in the collection). New names default to a free "New playlist" / "New playlist 2". A new playlist is shown once it exists. Tracks: Ctrl / Shift + click selects several; drag them onto a playlist in the tree, or right-click -> Add to playlist (folders as submenus, or a new playlist with them); drag rows inside a playlist to reorder (a red line shows where; only in playlist order without a filter, where rows are positions); Delete (new action "Browser: remove from playlist") or right-click -> Remove from playlist (works sorted too: one occurrence per selected track); right-click also has Load to deck A / B and Show in Explorer. Decks still load the first dragged track (the drag now carries {path, trackIds}). `library/PlaylistFiles`: `writeM3u8` (UTF-8 without BOM, #EXTM3U, `#EXTINF:<seconds>,<Artist - Title>`, absolute paths, CRLF), `readM3u` (comments / blank lines skipped, #EXTINF kept, paths relative to the playlist, root-relative `\Music\...` on the playlist's drive, `file:///` URLs with %-escapes, BOM, LF or CRLF, old .m3u in the Windows code page), `exportPlaylist`, `importPlaylist` (named after the file, into a folder or the top level; files not in the library are imported first; a copy elsewhere maps to the library track by content; missing files reported). Playlist files come in through Decks > Import playlist (M3U / M3U8)..., the tree menu, dropping them on the browser, or `--import=`, on the import thread.
- Tests: Done-when round trip - a library playlist (4 entries, one track twice, a Korean folder and title, a comma in a file name) exported, the file checked (no BOM, CRLF, `Artist - Title`), read back (same files, order, titles), imported into an empty library (3 tracks added, the same playlist) and back into the first (nothing new, same playlist), exported again (same files). Reading other software's files (relative, root-relative, URL, BOM, LF, no last line end, ANSI code page); missing files and copies; import into a folder. Browser: create / folders / unique names / rename (trimmed) / delete (shown playlist -> collection, folder with contents); add several and twice; reorder to the top, the end and the middle with the moved rows still selected (a bug the test found: the selection was set before the new order was read and landed one row off); no reorder when sorted by another column; remove by position and by track while sorted; drag description, drop on a playlist item, headings refuse, a deck loads the first track; menus per item kind; export from the browser. ctest 310/310 Debug, 304/304 Release. Ran the Debug app with `--import="Test set.m3u8"` (two real files, one missing): playlist "Test set" with both tracks in order, the missing one logged, clean shutdown.
- Also fixed: the P2-01 test "readers on several threads during a stream of writes" failed once in Release (`reads > 0`): the 50 writes could finish before any reader thread had opened its connection (a bit slower since P2-05's reader settings). The test now waits until the readers are reading before it writes; 100 repeats pass.
- Notes: this PC was on battery during the last runs (CPU at 1.9 of 3.3 GHz): the P2-04 scroll test then averages 13 ms per frame with a 95th percentile of ~20 ms (over the 16.7 ms frame; 6 / 8 ms on mains), and the one-letter search over 50k tracks takes ~47 ms (34 ms on mains). On a throttled laptop the browser may drop frames while scrolling a huge list - worth checking on the owner's laptop on battery; if it does, the table's painting can be made cheaper.

## 2026-11-19 · P2-05 Search and filter
- What changed: the browser toolbar has a search box (Ctrl+F; typing filters at once; Enter or Esc gives the keys back to the decks) and FILTER, which shows a row above the table: BPM from / to, key, minimum rating, colour (the colours in use, named), genre (the genres in use), tag ("Category: tag"), CLEAR. The count reads "6 of 10 tracks" while filtering; the selected track stays selected when it is still in the list; the filters work on the collection and inside playlists, with the column sort on top. `ui::TrackFilter` + `TrackTableModel::setFilter`: one SQL query - search words become an FTS5 query of quoted prefixes (`"mid"* "dri"*`, every word required; quotes and FTS syntax can't break it), joined on `tracks_fts` (an `id IN (SELECT ...)` subquery first copied the matches into a temporary index: 61 ms for a combined filter, 14 ms as a join); BPM range, any of the keys / colours, rating at least, genre ignoring case, all of the tags. Reader connections now use memory-mapped reads, a 32 MB cache and in-memory sorting (a BPM range on 50k tracks went from 31 to 6 ms).
- Tests: FTS query building; each filter and all together on a small library (title / artist / album / comment, word starts only, every word, case, Korean, punctuation-only text = no filter, BPM inclusive and tracks without BPM excluded, keys, rating, colour, genre ignoring case, tags all-of, inside a playlist in playlist order, sorting kept, "of N" count); the browser's controls (choices from the library, filter row above the table, combos apply at once, CLEAR, setFilter sets the controls, selection kept, hidden in Folders). Done-when, 50,000 tracks sorted by title, Release, worst of 3: one title 1.8 ms, two words 6 ms, a comment 2.5 ms, no match 0.2 ms, BPM 120-130 (6,875 tracks) 6 ms, search + BPM + key + rating + genre 8 ms, a one-letter search matching all 50,000: 34 ms - that is the cost of sorting the whole collection by title (39 ms with no search at all). Debug is ~5x slower and only has a sanity bound. ctest 303/303 Debug, 297/297 Release, 0 warnings. Release app starts and closes cleanly. Screenshot `docs/images/p2-05-search.png`.
- Notes: the slowest case left is sorting everything by a text column (~35-40 ms for 50k here); an index on the sort columns (schema v2) would remove it if the laptop turns out slower - check on the owner's library at the Phase 2 gate.

## 2026-11-19 · P2-04 Browser UI
- What changed: `ui/LibraryBrowser` replaces the file browser as the bottom panel. Left: a tree - Collection, Playlists (folders and playlists, nested), Smart playlists, History (both empty until P2-07 / P2-23), Folders (the P1-18 file browser, for files outside the library) - and the selected track's cover art. Right: the tracks in a virtualized `juce::TableListBox` with columns #, colour, title, artist, album (hidden by default), BPM, key, time, rating, genre, date added, comment: click a header to sort (empty values last, ties in import / playlist order), drag to reorder, drag edges to resize, right-click to show / hide. `ui/TrackTableModel`: on a sort or source change it reads only the ordered list of track ids; rows are read a page of 200 at a time when first painted, the 32 most recent pages kept. The layout string (order, widths, hidden columns, sort) is saved in the `libraryColumns` setting and restored at start. Loading: Tab / Enter, LOAD A / LOAD B, double-click (deck A), or drag a row onto a deck (decks are now also drag targets for library rows; the main window is the drag container). Keys: Up / Down / Page Up / Page Down move, Left goes to the tree (Up / Down then switch views), Right back to the table. The library opens at start (`%APPDATA%\Devil-DJ\library.db`; if it can't, only Folders works and the status says why). Adding music: IMPORT, Decks > Add music folder to the library..., dropping folders / files from Explorer on the browser, or `--import="folder"` on the command line; it runs `library::importTracks` on a low-priority thread with progress and the result ("Added 44 tracks, 1 unreadable (0.1 s)") in the status line, cover art cached in `%LOCALAPPDATA%\Devil-DJ\cache\artwork`. The browser follows the database's change notifications (new tracks, deletions, new playlists) and keeps the selected track selected. Not in the plan but needed on laptop screens: the browser had room for only ~3 rows below the waveforms at 1400 x 900 with 125 % scaling, so BIGGER / SMALLER (new action "Browser: bigger / smaller", Ctrl+B, KEYMAP.md) gives it the waveforms' room while picking tracks.
- Tests: key names / times; sorting by title (ignoring case) and BPM both ways with empty values last; playlist order with a track twice; pages read on demand (one page for rows 0-199, the cache keeps 32); sorting 50,000 by title 37 ms Release; tree sections and nesting; keyboard moves through table and tree (folders skipped), Tab / Enter load, missing file reported; every view paints; refresh after writes (selection kept), new playlist in the tree, deleted track gone; column layout through a real settings file (order, width, hidden / shown, sort - and the rows sorted by it after restoring); a library row dropped on a deck loads; no database -> Folders only; regression: a long list started one row down (the table scrolled "row 1 into view" before it had a height). Scrolling 50,000 rows (400 frames of wheel scrolling + 200 frames flinging the scroll bar across the whole list + end / start), browser at 1416 x 420: Release mean 6.1-6.7 ms, 95th percentile 7.8-10.4 ms per frame (60 fps = 16.7 ms), 204 pages read. Debug draws ~25x slower, so the Debug run draws a tenth of the frames and only checks they all drew. ctest 298/298 Debug, 292/292 Release, 0 warnings. Ran the Debug app: imported the generated test signals with `--import` (44 tracks, the corrupt file reported), library kept after a restart. Screenshot `docs/images/p2-04-library.png` (made-up tracks).
- Notes: in the test screenshot the tree's deeper names are cut short (its layout runs on the message loop); check in the app once playlists can be made (P2-06).

## 2026-11-19 · P2-03 Repositories
- What changed: `TrackRepository` (add / get / findByPath / list / count / update / remove; every column of `tracks` as a typed `Track`; validates rating 0..5, key 0..23, colour; removing a track takes its cues, beatgrid, tags and playlist entries and keeps its history rows with the track cleared), `PlaylistRepository` (folders, playlists, smart and history kinds; create / get / children / all / update / remove with everything inside a folder; only folders can hold playlists and a folder can't move inside itself; track lists: set / add at a position / remove positions / move, the same track may appear twice, folders and smart playlists hold no tracks), `CueRepository` (hot cues, memory cues and loops, hot loops, mix in / out; a hot cue or hot loop replaces whatever is on its pad 0..15; loops need a length; `forTrack` gives pads first), `TagRepository` (categories and tags with unique names ignoring case, assign / unassign, tags for a track, tracks with a tag; removing a category removes its tags). Change notifications: writes note `Change{table, id, removed}` on the connection; `Database` calls its listeners after each write job (before `writeAndWait` returns), drops changes from rolled-back transactions; `Connection::savepoint` for nested multi-statement writes. Connections refuse to run on the audio thread (Debug). The importer now adds tracks through `TrackRepository`, so imports notify too. ARCHITECTURE §6 describes it.
- Tests: CRUD per repository with the validation and error cases above, a full track round-trip of every column, NULL for empty values, cascades on track / playlist / category / tag deletion, pads replaced, playlist order operations and foreign-key refusals leaving lists unchanged, notifications (one per job with all its changes, delivered before writeAndWait returns, async writes, none for rolled-back or read-only jobs, removed listener), audio-thread refusal. ctest 288/288 Debug, 282/282 Release, 0 warnings.

## 2026-11-19 · P2-02 Track import
- What changed: `library/Importer` - `importTracks(db, filesOrFolders, options)` finds audio files (folders recursively, by the decoder's extensions, absolute paths, no repeats), skips paths already in the library (compared case-insensitively), hashes the rest (`library/ContentHash`: XXH3-64 of size + first 1 MB + last 1 MB, at most 2 MB read per file) and skips content already in the library or earlier in the same import (copies, moved / renamed files), reads tags on up to 4 reader threads (which inherit the caller's priority), and writes the new tracks in batches of 100 per transaction through the database writer, with analysis_version 0 and `queueAnalysis(trackId)` called for each (the hook the P2-12 analysis service will use). Cover art goes to `<cache>\<content_hash>.jpg/.png...` with an `analysis_artifacts` row of kind 'artwork' (no schema change). Progress callback per batch, cancel between batches; a result with found / added / already in library / duplicates / failed and the first 50 errors. `library/TagReader` gained `readTrackTags` (title, artist, album, genre, year, comment, BPM, key tag, duration, sample rate, bitrate, front cover) and `parseKeyTag` (note names incl. ♯ / ♭ and major / minor spellings, Camelot 8A / 8B, Open Key 1m / 1d -> key 0..23). Not in the UI yet (P2-04 browser).
- Tests: key tags (all 24 Camelot codes distinct, Camelot and Open Key agree, bad values rejected); artwork extension; hash reads size + first / last MB, not the middle; full tag set read back from a tagged MP3 with a Korean file name and a PNG cover; a text file named .mp3 isn't readable (TagLib opens anything by its extension - a file now counts only if TagLib finds a sample rate); folder scan (recursive, extension case, repeats, missing path reported); importer extensions = decoder extensions; import of a folder (5 added, 1 copy = duplicate, 1 broken = failed with its error, tags / key / BPM in the rows, cover file + artifact row, analysis queued for exactly the added ids); re-import, also with a path in other letter case, adds nothing; a renamed copy elsewhere is a duplicate; cancel after the first batch, then a second run adds the rest. ctest 280/280 Debug, 274/274 Release, 0 warnings.
- Done-when: 2,000 files (small 35 KB MP3s, in the normal test) import in 1.05 s Debug, re-import 0.18 s and adds nothing. Hidden test `[.perf]` with 2,000 full-size MP3s (4.1 MB each, 8.4 GB): 5.5 s Release, re-import 0.04 s. Both warm-cache (the files were just written); a cold first import of a real folder will be slower, bounded by reading ~2 MB per file from disk, still well under 60 s on an SSD. Check on the owner's music folder at the Phase 2 gate.
- Notes: TagLib prints "Could not find an MPEG frame" to stderr for broken files; harmless, silenced later if it shows up in the app log.

## 2026-11-19 · P2-01 Database layer
- What changed: `library/Connection` (one SQLite connection per thread; UTF-8 file names so non-ASCII user folders work; busy timeout; `prepare()` returns a cached prepared statement, reset and ready to bind; `Statement` bind / step / run / typed getters with NULL as `std::optional`; `transaction()` = BEGIN IMMEDIATE ... COMMIT, rolls back when the body fails; errors are returned, never thrown). `library/Migrations`: ordered SQL scripts, each applied in its own transaction together with `PRAGMA user_version`; schema v1 = ARCHITECTURE §7 plus the three triggers that keep `tracks_fts` in sync (§6); a file from a newer Devil-DJ is refused and left untouched. `library/Database`: opens / creates the file, WAL + synchronous NORMAL + foreign keys on, migrates, then runs every write as a job on its one writer thread in queue order (`write` returns at once, `writeAndWait` for workers / tests, `flush`); `openReader()` gives each reading thread its own read-only connection. Not wired into the app yet (P2-02 / P2-03 use it).
- Tests: empty file -> v1 with every table and trigger, WAL on; reopening and re-migrating change nothing; newer schema refused; FTS follows insert / update / delete; deleting a track cascades to cues, beatgrid and playlist entries, a cue for a missing track is rejected; statement cache reuses one statement for 50 inserts, UNIQUE and SQL errors reported; rollback; 100 writes run in order on one thread that isn't the caller's, nested `writeAndWait` doesn't deadlock, queued writes still run on close; a reader reads the last committed state in well under 500 ms while the writer holds a 1000-row transaction open, then sees all rows after commit, and can't write; 3 reader threads during 50 write transactions: no errors, counts never go backwards. The temp folders have Korean in their names. ctest 271/271 Debug, 265/265 Release, 0 warnings; the [db] tests 5/5 repeated.
- Notes: Phase 1 gate passed (owner, keyboard only) together with the owner's 60-minute soak (PASS).
- CI fix: the first CI run of P2-01 failed on a P1-20 test, not on the database: "Soak test: per-minute stats" ran the full engine with key lock for 161 simulated seconds and took 109 s in Debug here, over ctest's 120 s limit on the slower CI machine. The tests that only check stats, timing and the report now run one block per 0.1 s tick instead of real-time audio, and the key-lock test uses 40 s tracks: 109 / 74 / 51 s -> 6 / 35 / 3 s. Slowest Debug test is now 35 s.

## 2026-11-19 · P1-20 Soak test
- What changed: `app/SoakTest` (Options > Soak test: 60 min / 5 min / stop; needs tracks on decks A and B): key lock on both decks, tempo +3 % / -2 %, both playing; each deck jumps back before its end so it never stops (no loops until Phase 2); EQ low / mid / high (-12...+3 dB), filter and crossfader keep moving on slow sines at different speeds. Every minute it records engine xruns (blocks over budget), driver xruns, audio CPU mean / peak and process memory; at the end it resets the decks and mixer, writes `Documents\Devil-DJ\Soak\soak-<date>.txt` (verdict, device and buffer, CPU, memory, per-minute table; after a failure it suggests the next bigger buffer) and shows the summary. Silent mode mutes the master (everything still processed). Unattended runs from the command line: `--soak=MIN --soak-silent --soak-quit --soak-driver=NAME --soak-buffer=N --soak-tracks="a.mp3|b.mp3"`. F12 overlay: process memory (private / in RAM), block CPU now / peak next to the engine and device xrun counters, and the soak progress line (`util/ProcessStats`).
- Tests: needs both decks loaded; plays both with key lock and the tempos; silent mutes the master; EQ and filter move; 90 s tracks keep playing for 100 s (they jump back, never reach the end); per-minute stats including injected engine / driver xruns; finishes by itself, reports FAIL with the glitch count and a bigger-buffer suggestion, resets decks / tempo / EQ / master; a clean run passes and stopping early still reports; buffer suggestions; process memory. The engine's own block-time xruns are ignored in these tests (the engine runs flat out there; in Debug that produced false xruns in two cases when ctest ran them alone). ctest 262/262 Debug, 256/256 Release, 0 warnings; the soak tests 3/3 repeated.
- Runs on the dev PC (not the target laptop), real app, silent, both decks the 10-minute test MP3, 10 minutes each: Windows Audio / Realtek speakers, 48 kHz, 512 samples (10.7 ms, 21.3 ms hands-to-ears): PASS, 0 engine / 0 driver xruns, audio CPU mean 4.7 %, worst peak 14 % of the block time, memory 533 MB flat. Asking for 256 samples: the device refuses in shared Windows Audio and in Windows Audio (Low Latency Mode) ("Buffer size 256 isn't supported"); both runs again PASS at 512 (peak 20 %), memory flat (533 / 538 MB). So on this PC the smallest buffer available without Exclusive Mode / ASIO is 512, and it is safe; 256 would need Exclusive Mode (takes the sound card from other apps) or an ASIO driver, not tried without asking.
- Owner's 60-minute run (`soak-20261119-054629.txt`, started 04:46): Windows Audio (Low Latency Mode) / Realtek speakers, 48 kHz, 512 samples (10.7 ms, 21.3 ms output latency): PASS, 60.0 of 60 minutes, 0 engine / 0 driver xruns in every minute, audio CPU mean 4.8 %, worst peak 15 % of the block time, memory 245 MB after minute 1 and 246 MB at the end (flat). Same sound card and buffer as the dev-PC runs; the laptop itself is still unconfirmed (D4).

## 2026-11-19 · P1-19 Audio settings page
- What changed: Options > Audio settings is now a Devil-DJ page in three numbered steps instead of JUCE's generic device selector. (1) Sound card: driver (with a tooltip on Windows Audio vs Exclusive / Low Latency / ASIO), output device, sample rate, buffer size shown with its delay ("256 samples (5.3 ms)") and a hint ("Start with 256. Crackles? Pick a bigger buffer."). (2) Headphones: the three output layouts as cards (Speakers only / 4-channel interface / Split cable) with a one-line explanation and where each sound goes (1/2: master, 3/4: cue, L: master, R: cue); a warning if the 4-channel layout is chosen on a device with fewer outputs. (3) Check: tone in speakers / tone in headphones / stop, the delay hands-to-ears in big type with a rating (Great <= 12 ms: fine for scratching, Good <= 25 ms: fine for mixing, High: try a smaller buffer) and its parts (buffer + driver), a glitch (dropout) counter with Reset, audio CPU, the current format and output count. Changes apply immediately; the page notices changes made elsewhere (device unplugged) and re-reads; closing it stops a running tone. The page moved into `app_core` so it can be tested.
- Screenshot (rendered by the `[.screenshot]` test against a fake sound card): ![Audio settings](images/p1-19-audio-settings.png)
- Tests (fake two-driver, two-device sound card): helpers (buffer text, latency ratings); the page shows the open driver / device / rate / buffer and the current layout; choosing a buffer, a rate, another device and another driver really changes the device (lists refresh for the new driver); the layout cards set the layout and highlight; tones go to the cue and the master bus, stop, and stop when the page closes; glitch counter and reset; paints. ctest 257/257 Debug, 251/251 Release, 0 warnings. App smoke run OK.
- Manual test (owner; this is the Done-when): with your laptop and headphones, open Options > Audio settings without help from this note: pick the sound card, a 256 buffer, the headphone layout that matches your cable (laptop jack + splitter or headphones only: Split cable; audio interface with 4 outputs: 4-channel), press "Tone in speakers" and "Tone in headphones" and check each comes out where it should, then play a track for a few minutes and check Glitches stays at 0. Tell me anything that wasn't obvious.

## 2026-11-19 · P1-18 Simple file loading
- What changed: `ui/FileBrowserPanel` at the bottom of the window (temporary, until the Phase 2 library): places (Music, Downloads, Desktop, Documents, Home, every drive), a folder tree, and the selected folder's audio files (the decoder's supported extensions; other files hidden), LOAD A / LOAD B buttons, double-click = deck A; the last folder is remembered (`browserFolder` setting). Keys (through the P1-16 actions): Tab / Enter load the selected file to deck A / B (no selection: the file chooser as before), Up / Down / Page Up / Page Down move the selection, Left goes to the parent folder. Drag and drop from Windows Explorer: `ui/TrackDropTarget` (a `juce::FileDragAndDropTarget`) on each deck panel and its zoomed waveform; it accepts the first supported audio file of a drop, shows a "Drop to load deck A/B" highlight while hovering, and Explorer shows "no entry" for non-audio drags. All three paths end in `MainComponent::loadFile`. Layout: the window now opens at up to 1440 x 900 (never bigger than the screen; a saved size wins) and adapts to short windows: the mixer's knob rows shrink (42 -> 30 px, `MixerView::kMinimumHeight` 330) before the waveforms and browser are squeezed. Checked in the real app on this PC (about 1105 x 680 logical at 125 % scaling): before the change each waveform was 22 px tall, now ~67, browser 4 rows, faders ~70 px.
- Screenshot (off-screen render of the panel with a test folder; the app shows the same with a live folder tree): ![Browser](images/p1-18-browser.png)
- Tests (Done-when: drag-and-drop and keyboard loading both work): the panel lists only the folder's audio files (.wav, .mp3 incl. a Korean file name; not .txt, not folders) and reports the folder for the setting; keyboard: nothing selected -> loadSelected false (the app opens the chooser), Down / Down selects, Tab -> deck A, Enter -> deck B, moves clamp at both ends, Left goes to the parent; drag and drop: interested only in drags containing audio, hover highlight on / off (also on drag-exit, which loads nothing), a drop of [notes.txt, track.mp3] loads the mp3, onto the deck panel and onto the waveform. ctest 252/252 Debug, 246/246 Release, 0 warnings. App run: browser fills from the Music folder with its folder tree.
- Manual test note (owner): (1) In the browser at the bottom, pick a folder in the tree, click a track (or Down), press Tab: it loads on deck A; Enter loads deck B. (2) Drag a music file from Windows Explorer onto deck B's panel or its waveform: the area lights up red, let go and it loads. (3) The browser remembers the folder next time.
- Notes / follow-ups: replaced by the library browser in Phase 2 (P2-xx). Dragging from the browser list onto a deck isn't supported (Tab / Enter / the buttons do that).

## 2026-11-19 · Fix: CI Debug "10-minute MP3 doesn't glitch" (one xrun on GitHub's runner)
- Found with the new CI failure annotations (`tools/ci_annotate_failures.py`): on the 2-4 core CI runner one audio block ran over budget while a 10-minute MP3 loaded. Cause: the loader runs at low priority, but its helper threads (SincResampler workers, the decoder's second-channel std::async) started at normal priority (Windows doesn't inherit thread priority), so they competed with everything; and the test's fake audio device ran its callback at normal priority, unlike real drivers.
- Fix: `util/ThreadPriority` (current / set / background / audio priority); the resampler workers and the decoder helper copy their caller's priority (the loader's: low), so loading never competes with audio or the UI; the fake test device runs its callback at audio (time-critical) priority like a real driver. Test: priority set / read back, a new thread does not inherit it, a copied one does. Pinned to 2 cores, the Debug glitch test passed 4/4 (callback load 7-13 %). ctest 249/249 Debug, 243/243 Release.

## 2026-11-19 · P1-17 Keymap overlay
- What changed: `ui/KeymapOverlay`: hold Ctrl+/ for a translucent US keyboard (function row, main block, navigation keys) drawn from the KeyboardController's live bindings: each key shows its action alone (white), with Shift (amber) and with Ctrl (blue; Ctrl+Shift goes there with a "+" if free); deck A keys tinted red, deck B blue; short keycap names (`commandShortName`). User rebinding (needed for the Done-when, before the keymap editor exists): `Documents\Devil-DJ\Keymaps\keymap.json` overrides on top of the KEYMAP.md defaults (`applyKeymapOverrides`: an entry moves its action, takes the chord from whatever had it, `""` unbinds; unknown actions / keys / contexts and bad JSON are reported and skipped, logged as warnings), loaded at start and with Options > Reload keymap; Options > Open keymap folder creates the folder and a `keymap.example.json`. Key names parse back from the overlay / KEYMAP names (`parseChord`: "Ctrl+Shift+N", "Shift+,", "PageUp"). KeyboardController gets `setBindings` / `currentBindings`. KEYMAP.md documents the file.
- Screenshot (off-screen render of the default map): ![Keymap](images/p1-17-keymap.png)
- Tests: every default chord round-trips through its name; chord parsing (case, punctuation, errors); overrides move, take over, unbind and report three kinds of bad entry; the result has no conflicts; bad JSON is reported; the example file we write is valid; labels (Z = Cue / Shift Start / deck A, A = Pad 5 / Ctrl Kill LO, G global, Space alone unbound with Ctrl+Space preview); every bound key is on the drawn keyboard; Done-when: after a keymap.json moves deck A's cue to C, the overlay shows Cue on C and nothing on plain Z. ctest 248/248 Debug, 242/242 Release, 0 warnings. App smoke run OK.
- Manual test note (owner): hold Ctrl and / together: the keyboard map appears and goes away when you let go. To try a rebinding: Options > Open keymap folder, copy keymap.example.json to keymap.json, change "Z" to "C" in the first entry, save, Options > Reload keymap, hold Ctrl+/ again: Cue is now on C (and C cues deck A).
- Notes / follow-ups: the keymap editor (click a key, press the new one) comes with the settings UI; it will write the same keymap.json.

## 2026-11-18 · P1-16 Action system + keyboard controller v1
- What changed: `ui/Actions.h`: every bindable action from KEYMAP.md as a `CommandId` (deck actions x 4 decks + global / browser / Beat Maker / Code Beat actions; names, stable file keys, repeat flag) and `ActionDispatcher::perform(CommandId, ActionPhase)` with Press / Release / Repeat. `ui/KeyboardController`: PC scan codes (US names) + Shift / Ctrl / Alt -> action, per focus context (Main = performance view + browser; Beat Maker and Code Beat keys win while their panel has focus; a text field takes every key); press / release / hold semantics where a release always ends what its press started (even if Shift changed meanwhile), auto-repeat ignored except for repeating actions (tempo steps, list moves), `releaseAll()` when the main window loses focus. Default map = KEYMAP.md (all sections). `ui::PhysicalKeyHook`: a `WH_KEYBOARD` hook on the UI thread reads the hardware scan code before the IME / JUCE (the Korean IME turns the virtual key into VK_PROCESSKEY but leaves the scan code), and swallows keys it used; JUCE additionally detaches the IME while no text field has focus. MainComponent: the temporary key code is gone; handlers registered for cue, play, bend, tempo, filter sweep / reset, jump to start, EQ kills, key lock, headphone cue, load (Tab / Enter -> file chooser for A / B), crossfader glide / snap / centre, F11 full screen, F12 overlay, Esc panic. Docs: KEYMAP (what's implemented), ARCHITECTURE 9.
- Tests: the required conflict test (no two actions share key + modifiers in one context; the checker catches an injected duplicate and allows the same chord in another context); core default keys match KEYMAP.md (Space unbound); command names / unique file keys / deck mapping / repeat flags; press-release and swallowed repeats; repeating tempo; releases after Shift changes (both ways); modifier keys alone, unbound keys, text-field focus, focus loss releases all and ignores the late key-up; panel context priority (Beat Maker 1 = track 1, Z still cues); hook decoding of an IME-style message (VK_PROCESSKEY with Z's scan code -> Z), repeats, key-up, extended keys, no-scan-code messages; hook install / uninstall. Windows only calls keyboard hooks for real input, so key presses can't be simulated without typing into the foreground window; that part is the manual test below. ctest 243/243 Debug, 237/237 Release, 0 warnings. App smoke run: hook installed (no warning in the log).
- Manual test note (owner): (1) the usual keys still work: Z / X cue / play deck A, M / , deck B, 1 / 2 bend, Shift+1 / 2 tempo, G / H crossfader, Ctrl+A kill, F12 overlay, Tab / Enter load A / B, F11 full screen, Esc panic. (2) Switch Windows to Korean input (Win+Space or the 한/영 key) and try the same keys: they must behave exactly the same, with no Korean letters appearing anywhere. (3) Hold Shift+1 for a second: the tempo keeps stepping; hold 1: the bend holds and stops when you let go, even if you press or release Shift in between.
- Notes / follow-ups: keymap editor / JSON export and the "laptop compact" preset come with settings (Phase 3+); MIDI Learn will call the same dispatcher. Menu items still call MainComponent directly; they can move to CommandIds when the menu is rebuilt.

## 2026-11-18 · P1-15 Mixer view
- What changed: `ui/MixerView` between the two decks: per channel (A, B) TRIM, HI / MID / LOW, FILTER, CUE, channel fader with a pre-fader stereo meter, and an EQ / ISO header; centre: MASTER level with the master meter, CUE/MST (headphone mix), PHONES level and a "phones not routed" note when the output layout has no headphones; crossfader along the bottom. `ui/MixerControls`: `ValueControl` (knob, vertical fader, horizontal fader) with one set of gestures: drag (knobs vertical, 180 px for the whole range; faders follow the finger along their travel), Alt + drag = 1/10 speed, wheel 2 % per notch (Alt 0.2 %), double-click / double-tap resets; `LevelMeterView` (-48 ... +6 dB, green / amber / red, 0 dB line). Knob mappings: TRIM -12 ... +12 dB; EQ centre 0 dB, right +6, left -26 dB in EQ mode or a fade to a full kill in isolator mode; MASTER / PHONES centre 0 dB, right +6, left fades to silence; FILTER 0..1 (centre off). Every control shows the engine's value each frame (except while being moved), so keyboard kills / filter / crossfader and the Mixer menu stay in sync; the keyboard shortcuts now start from the engine's value too. Window layout: deck A | mixer | deck B on top, the two zoomed waveforms below.
- Screenshot (off-screen render by the `[.screenshot]` test; deck A HI +3 dB, deck B LOW -14 dB, filter right, fader 70 %, CUE on, crossfader towards A): ![Mixer](images/p1-15-mixer.png)
- Tests: mappings at the ends / centre and round trips (EQ, isolator, trim, level; a kill shows fully left); control gestures (quarter-range drag = +0.25, Alt drag a tenth, wheel and Alt wheel, double-click reset, clamping, engine updates don't echo back; fader and crossfader follow their travel); every mixer control reaches the engine (trim, three EQ bands, filter, fader, CUE, crossfader, master, headphone mix and level; isolator kill); changes made elsewhere show on the controls. Touch: JUCE delivers touches as mouse events to the same handlers (each finger is its own input source, so two faders move at once). ctest 233/233 Debug, 227/227 Release, 0 warnings. App smoke run OK.
- Manual test note (owner): with a track on each deck, drag the knobs up / down (hold Alt for fine moves), use the mouse wheel on them, double-click to reset; drag the channel faders and the crossfader; click CUE. On the touchscreen, the same with fingers (two faders at once should work).
- Notes / follow-ups: the space under the deck panels is where the performance pads go (Phase 2/3). The EQ mode is still switched from the Mixer menu (the header shows EQ / ISO).

## 2026-11-18 · P1-14 Waveform data + zoomed view
- What changed: `analysis/WaveformBuilder` (run on the loader thread): 150 points/s (samplesPerPoint = round(rate / 150), 320 at 48 kHz) of peak + RMS for low (< 250 Hz), mid, high (> 2.5 kHz) on the mono sum, split with LR4 crossovers; 1,024-point overview per band plus full band. Replaces P1-13's simple overview (`WaveformOverview` removed); the deck panels' overviews now use the 3-band colours. `ui/WaveformView`: one zoomed view per deck under the deck panels, centred on the playhead, Devil-DJ colours (low deep red, mid amber, high pale ice; tallest band drawn first in each column so none hides another), played part dimmed, second ticks (no beat grid until Phase 2), cue marker, zoom 2 / 4 / 6 / 8 / 12 / 16 / 32 s with Ctrl + wheel (default 6 s). Repaints via VBlankAttachment; playhead extrapolated from the state's timestamp and rate (capped at 100 ms if the engine stalls) and moved back by the output latency (device buffer + driver latency, read once a second, plus the 1.5 ms limiter look-ahead) so the line is where the sound is heard. The P1-09 jog gestures moved here: drag = scratch / scrub with grab-and-move (1 px = the view's samples per pixel, so the waveform follows the hand), wheel = 5 ms nudge; the temporary jog strips are gone. Paint time and frame interval are measured per view and shown in the F12 overlay.
- Screenshot (off-screen render by the `[.screenshot]` test; deck A a generated 128 BPM track at +2 %, deck B a 120 BPM click track): ![Waveforms](images/p1-14-waveforms.png)
- Tests / measurements: 60 Hz -> low band (0.8, mids < 0.05), 800 Hz -> mid, 8 kHz -> high (RMS 0.566, low < 0.001); 150 points/s, 1,024 overview points; click bursts land on their own point (within one point = 6.7 ms); a 10-minute track builds in 0.29 s (Release). View: extrapolation (+10 ms = +480 samples, x rate, minus latency, none while paused, capped when stalled, clamped to the track); zoom steps and clamping; drag 100 px left while paused scrubs exactly 100 px of track and stays paused; two wheel notches = +10 ms; paints with and without a track (playhead column white). Frame time, 2 decks, 1240 x 130 each, software renderer, Release on the dev PC: 2.0 ms per frame average, 3.5 ms worst after warm-up (60 fps budget 16.7 ms). ctest 229/229 Debug, 223/223 Release, 0 warnings. App smoke run OK.
- Owner checks still to do (Done-when): (1) alignment: load `tests\data\generated\clicks\click_120bpm.wav`, play it, and check each click sounds when its line crosses the white playhead (if they're consistently early or late, tell me roughly how much); (2) 60 fps on the laptop (D4): press F12 while both decks play; the "frame" lines should say ~60 fps with paint well under 16 ms.
- Notes / follow-ups: beat grid lines replace the second ticks in Phase 2. If the laptop struggles, the next step is caching the waveform strip as an image per zoom level and blitting it.

## 2026-11-18 · P1-13 Deck view
- What changed: `ui/DeckView` for decks A and B at the top of the main window: deck letter (lit while playing), title / artist (file name if there are no tags), elapsed / remaining time (monospaced; remaining turns red in the last 30 s while playing), BPM from the file's BPM tag times the tempo (`--.--` without a tag; analysed BPM comes in Phase 2) with tempo % and range, KEY LOCK indicator and toggle button, CUE (hold: press / release follow the button, so a finger works like a mouse), PLAY / PAUSE, SYNC (disabled with a tooltip until P2-19), vertical tempo slider (CDJ direction: down = faster; double-click resets; follows tempo changes from the keys), and the whole-track overview (peak + RMS per pixel, played part dimmed, cue marker, playhead; click or drag to seek). Repaints from VBlankAttachment and reads EngineState; controls send engine commands and don't take keyboard focus (deck keys keep working). New modules: `library/TagReader` (TagLib: title, artist, BPM tag; Unicode paths; never throws) and `analysis/WaveformOverview` (1,024 points of peak + RMS). The loader thread reads tags and builds the overview; TrackBuffer carries title, artist, tagBpm, overviewPeak / overviewRms.
- Screenshot (rendered off-screen by the `[.screenshot]` test from a generated 128 BPM test track: deck A playing at +2 % with key lock, deck B empty): ![Deck view](images/p1-13-deck-view.png)
- Tests: time / BPM / title formatting; overview x -> position (clamped when dragged off the ends); seek via the overview lands within one pixel; PLAY / PAUSE toggles and the label follows; CUE held while paused previews and returns to the cue point on release; key lock toggle; tempo slider sets +3 % when moved down, double-click value resets, external tempo changes move the slider; empty deck disables the transport and paints. TagReader: BPM parsing, untagged file, tagged copy with Korean / em-dash text and a Korean file name, missing file. Overview: values, every sample in exactly one point, short / empty input. ctest 223/223 Debug, 217/217 Release, 0 warnings. App smoke run OK.
- Manual test note (owner): Decks > Load track to deck A. The top-left panel shows the title and artist (or the file name), the times count while it plays, BPM shows if the file has a BPM tag. Click PLAY, hold CUE, click anywhere on the waveform strip to jump there, drag the tempo slider down to speed up (double-click it to reset), KEY LOCK toggles. On a touchscreen the same works with a finger.
- Notes / follow-ups: the overview is a simple peak/RMS strip; P1-14 adds the 3-band colours and the zoomed waveform (which takes over the jog strips). Track title also wants album art later (Phase 2 library).

## 2026-11-18 · P1-12 Headphone cue
- What changed: per-channel CUE (`ChannelParam::Cue`): the channel's pre-fader, pre-crossfader signal (after trim / EQ / filter) goes into the cue bus with a 20 ms ramp; several channels sum. Headphone mix (`ParamId::CueMix`, 0 = cue only, 0.5 = cue and master both at full level, 1 = master only; each side fades out over its half of the knob) and headphone level (`ParamId::HeadphoneLevel`, dB, max +6). The master taken into the headphones is after master gain and before the master limiter; the headphone signal then goes through its own limiter (same -0.3 dBFS ceiling), so both are delayed by the same 1.5 ms and the headphones can't clip. The cue bus feeds the P1-03 router unchanged: 4-channel = outputs 3/4, split = right ear (mono), stereo = not heard. The test tone is added after the headphone mix (straight onto its bus). Limiter rewritten to O(1) per sample (monotonic-queue running minimum + running sum re-added once per window); same output. EngineState: channel `cue`, `cueMix`, `headphoneLevelDb`, headphone peak L/R. App (temporary, KEYMAP keys): Ctrl+E / Ctrl+O toggle CUE on deck A / B; Mixer menu: headphone mix (5 positions) and level (0 / -6 / -12 / -18 dB); overlay shows CUE per channel, the headphone mix / level / peak, and "not routed" when the output layout has no headphones.
- Tests / measurements (Done-when: cue B while A plays to master, all three layouts; DC tracks A = 0.2, B = 0.1, crossfader full A): 4-channel: outputs 1/2 = 0.2 (A), 3/4 = 0.1 (B); mix centre 0.3, master-only 0.2, 0.75 -> 0.25; headphone -6 dB scales outputs 3/4 only. Split: left 0.2 (A), right 0.1 (B), centre 0.3, master-only 0.2. Stereo: 0.2 on both outputs, cueRouted false, cue on/off doesn't touch the master. Cue is pre-fader (B fader closed still cued) and after the EQ (low kill removes B's DC from the cue); two channels cued sum to 0.3. CUE switching ramps over 20 ms; headphones limited at +18 dB; no audio-thread allocation (Debug). ctest 215/215 Debug (twice), 209/209 Release, 0 warnings. App smoke run OK.
- Fix along the way: after P1-11 the Debug "10-minute MP3 doesn't glitch" test reported one over-budget block in full runs (two limiters scanning 72 samples per sample are slow unoptimised, while the loader's decode threads fill every core). The O(1) limiter fixed it.
- Manual test note (owner): this needs headphones on a separate output: Options > Audio settings > output layout "4-channel" (an audio interface with 4 outputs) or "Split" (one stereo output: master in the left ear, cue in the right). Play deck A to the master (crossfader on A: Shift+G), load deck B, press Ctrl+O: deck B is in the headphones only. Mixer > Headphone mix: "Cue + master" to hear both, "Master only" to hear the room mix. Ctrl+O again turns the cue off. F12 shows CUE and the headphone level.
- Notes / follow-ups: no cue / headphone controls on screen until the mixer view (P1-15). Sampler / Beat Maker / Code Beat channels join the cue bus when those channels exist.

## 2026-11-18 · P1-11 Crossfader and master
- What changed: `engine/Crossfader.h`: curves smooth (constant power, cos/sin, -3 dB each at the centre, default), linear (-6 dB), cut (full until 5 % from the far end, then a straight line to silence); per-channel assign A / THRU / B (defaults: deck A -> A, deck B -> B, C/D THRU); each channel's crossfader gain ramps over 20 ms. `dsp/Limiter`: stereo-linked brick-wall look-ahead limiter (1.5 ms look-ahead, 5 ms release, -0.3 dBFS ceiling): the per-sample gain requirement is min-held over look-ahead + 1 samples, released, then box-averaged over the look-ahead, which guarantees the output never exceeds the ceiling while the gain still moves as a 1.5 ms fade; final clamp for float rounding; latency 72 samples at 48 kHz. `dsp/LevelMeter`: peak per channel falling at 20 dB/s (so a 60 Hz UI sees every peak) and 300 ms RMS. Master section: master gain (dB, max +6, smoothed) -> limiter -> meter; the cue bus is not limited. ChannelStrip split into `processPreFader` / `applyFader`; channel meters are pre-fader (show trim/EQ). New params `Crossfader`, `CrossfaderCurve`, `MasterGain`, per-channel `CrossfaderAssign`. EngineState: channel peakL/R + rms and assign; crossfader, curve, master gain, master peak L/R + rms, limiter gain reduction (largest in the block), masterLatencySamples. App (temporary, KEYMAP keys): hold G / H to glide the crossfader (full travel in 1 s), Shift+G / Shift+H snap to the ends, B centre; Mixer menu: crossfader curve, assign deck A / B; overlay shows channel meters, crossfader and master meter / limiter.
- Note: with the default constant-power curve and the crossfader in the middle, decks A and B are each 3 dB quieter than before this task (that's what a constant-power centre is). Glide to one side (G or H) for full level, or set the curve to Cut.
- Tests / measurements: curve values at 0 / 0.5 / 1 for all three curves and both sides (smooth 0.7071 at the centre, constant power everywhere; linear 0.5; cut 1.0 and 0.5 at 2.5 % from the end), THRU = 1. Limiter on +12 dB signals (100 Hz sine at 3.98, noise with ~+12 dB peaks, isolated +12 dB clicks, a 55 Hz kick burst), in blocks of 256, 37 and 1: output peak 0.966051 = exactly the ceiling, never above. Material under the ceiling comes out bit-identical, 72 samples later. +12 dB sine: 12.3 dB reduction reported. Meter: peaks, RMS, 20 dB/s fall. Engine: crossfader full A / full B / THRU / cut, master -6 dB, pushed +18 dB into the limiter (9.78 dB reduction, output under the ceiling), crossfader slam ramps over 20 ms, no audio-thread allocation (Debug). Two engine tests updated for the -3 dB centre. ctest 209/209 Debug, 203/203 Release, 0 warnings (the Debug "10-minute MP3 doesn't glitch" timing test failed once in a full parallel run and passed 3/3 when repeated; it uses the real audio device, so it is load-sensitive). App smoke run OK.
- Manual test note (owner): play deck A and deck B. Hold H: the crossfader glides to B (A fades out), hold G to come back, B centres it, Shift+G / Shift+H snap. Mixer > Crossfader curve > Cut: both decks at full level until the very ends (scratch style). Mixer > Crossfader assign deck A > THRU: deck A ignores the crossfader. F12 shows the meters and the limiter; it should only show gain reduction when things are very loud.
- Notes / follow-ups: true-peak (4x oversampled) detection for "high quality" isn't done (sample-peak only). The UI's playhead/waveform alignment should add `masterLatencySamples` (1.5 ms) in P1-14. No master gain control in the UI yet (P1-15).

## 2026-11-18 · P1-10 Channel strip DSP
- What changed: `engine/ChannelStrip` (trim -> EQ/isolator -> filter -> fader, stereo, in place) on every deck channel. Trim +-12 dB. EQ mode: RBJ low shelf 70 Hz / peak 1 kHz / high shelf 13 kHz (Q 0.7), -26...+6 dB, coefficients follow the smoothed gains every 16 samples. Isolator: Linkwitz-Riley crossovers at 250 Hz / 2.5 kHz with the low band through the matching all-pass, per band -inf...+6 dB. Mode switch crossfades the two paths over 20 ms. Filter knob 0..1: centre +-2 % off, left = resonant LP 20 kHz -> 60 Hz, right = HP 20 Hz -> 10 kHz (exponential), TPT state-variable filters, separate LP and HP filters so crossing the centre crossfades; resonance 0..1 -> Q 0.71...11.3 (default 0.3, Q 1.6). Fader 0..1 with curves smooth (x^2, default), linear, sharp (1-(1-x)^3). Every parameter moves linearly over 20 ms. New header-only dsp blocks: `Biquad` (RBJ designs, double TDF2), `StateVariableFilter`, `LinearRamp`. Engine: `ParamId` / `ChannelParam` (flat ids per ARCHITECTURE 3.2) and `SetParam`; EngineState `channels` (trim, EQ dB, filter, resonance, fader, mode, curve). The audio callback now sets ScopedNoDenormals. App (temporary, KEYMAP keys): Ctrl+A/S/D and Ctrl+J/K/L toggle low/mid/high kill on A/B; hold Shift+3/4 (A) or Shift+9/0 (B) to sweep the filter to LP/HP, Shift+5 / Shift+- reset; Mixer menu: isolator mode; overlay shows each channel's EQ and filter.
- Deviation from the spec: the isolator crossovers are LR 8th order (48 dB/oct), not 4th. With LR4 a kill only takes 36-44 dB off at the band centre, so the Done-when (> 60 dB) can't be met; LR8 still sums flat. ARCHITECTURE 4 updated.
- Tests / measurements: isolator at 0 dB flat within 0.0005 dB from 20 Hz to 20 kHz (61 points). Kill at band centre: low -87.8 dB @70.7 Hz, mid -74.3 dB @791 Hz, high -76.8 dB @7.07 kHz, other bands untouched (< 0.0001 dB). Isolator +6 dB = +6.0. EQ mode flat exactly at 0 dB; low shelf -26 -> -25.4 dB @20 Hz; peak +6 -> 6.00 dB @1 kHz; kill in EQ mode = -26 dB. Filter: centre exactly transparent, knob 0 -> -61 dB @2 kHz, knob 1 -> -71 dB @200 Hz. Clicks (100 Hz tone, energy above 5 kHz): filter sweeps, resonance change and knob jumps peak at -50 dB re the tone; kills, boosts, trim jumps and mode switches at -46 dB; limit -40 dB, while a hard half-level step reads -15 dB (control test). 20 ms ramp timing checked. Engine SetParam path, state and no audio-thread allocation (Debug). ctest 202/202 Debug, 196/196 Release, 0 warnings. App smoke run OK.
- Manual test note (owner): load and play a track on deck A. Ctrl+A kills the bass (press again to bring it back), Ctrl+S the mids, Ctrl+D the highs - with Mixer > Isolator EQ on, a kill removes the band completely; off, it's a -26 dB cut. Hold Shift+3 to sweep the filter down (darker), Shift+4 up (thinner), Shift+5 resets. Nothing should click. F12 overlay shows the settings.
- Notes / follow-ups: no fader/trim controls in the UI yet (mixer view P1-15); faders default to full so playback level is unchanged. Crossfader, master, limiter, meters: P1-11. Cue bus will take the pre-fader signal (P1-12).

## 2026-11-18 · P1-09 Jog / scratch from mouse
- What changed: Deck jog API `scratchBegin/Move/End` and `nudge`. Each move carries the hand's travel since the previous one plus the UI time it was seen; the deck plays at the hand speed over the last 4 moves (timed on the UI clock, so block-boundary pickup and thread jitter don't matter), aims one move behind the hand and corrects drift over 100 ms, with a 5 ms smoother; rate clamped to +-8x. Hand stops -> settles onto it in ~20 ms. Key lock bypassed while scratching (crossfade out of / back into the stretcher). Playing: release ramps linearly to the tempo rate over 50 ms. Paused: drag scrubs audibly and stays paused on release. Wheel nudge: paused = silent position move; playing = played out as a <= 5 % rate offset. Hand clamped to track start/end. Engine commands `ScratchBegin`, `ScratchMove`, `ScratchEnd`, `Nudge` (times optional, audio clock fallback); DeckState `scratching`, and `rate` now reports the rate actually playing. App: temporary `ui::JogPad` strips at the bottom of the window (left A, right B; 1 px = 5 ms, wheel notch = 5 ms, grab-and-move direction), repainted from VBlankAttachment; overlay shows SCRATCH. KEYMAP note.
- Tests / measurements: 60 Hz moves with a steady hand: rate within 0.5 % (1.0 / -0.7 / 2.5x), steps < 3e-5 per 16 samples (no zipper). Moves picked up 0-5 ms late: rate 0.974-1.027, max step 0.0025. Moves only on 256-sample block boundaries: 0.972-1.021, max step 0.003. Hand stop settles < 10 ms off; release reaches 1.05 (tempo +5 %) within 50 ms with no jumps; scrub audible and silent after release; nudge +10 ms lands exactly with rate <= 1.05; edges clamp; no clicks on hand down / release; key lock returns after release; no audio-thread allocation (Debug). ctest 191/191 Debug, 185/185 Release, 0 warnings. App smoke run OK.
- Manual test note (owner): load a track on deck A (Decks menu), press X to play, then drag on the left strip at the bottom: slow drags slow the track down, fast ones speed it up, dragging right plays backwards; let go and it should glide back to normal speed with no click. Pause (X), drag again: you hear the scrub, and it stays paused. Mouse wheel on the strip nudges the beat slightly ahead/behind. Use the Release build for listening.
- Notes / follow-ups: P1-14 moves these gestures onto the zoomed waveform and can reuse the commands; the strip mapping (5 ms/px) may be tied to the waveform zoom then. No keyboard jog yet (KeyboardController, P1-16).

## 2026-11-18 · P1-08 Key lock (Master Tempo)
- What changed: `dsp/Stretcher` interface (prepare/reset, input/output latency, seek, process, transpose) and `SignalsmithStretcher` (Signalsmith Stretch 1.4.0 + Signalsmith Linear 0.6.6, both MIT, header-only via FetchContent as SYSTEM so their warnings don't hit /WX; default preset 120 ms block / 30 ms interval with split computation for even CPU per block; fixed random seed). Deck key lock: the main read head goes through the stretcher, fed `rate x block` input per block (per-sample rates so pitch-bend slew is followed); primed with `seek()` on play/jump so the next output is the playhead; reported position = input fed - inputLatency - outputLatency x rate, i.e. what's heard. Jump/start/stop/toggle fades unchanged (old position fades out via the resampler). Key Shift +-12 semitones (heard with key lock). Engine commands `SetKeyLock`, `SetKeyShift`; DeckState keyLock, transposeSemis. Deck::prepare takes the max block size (scratch buffers). App: Ctrl+W / Ctrl+I toggle key lock (KEYMAP), Decks menu items, overlay shows KEY LOCK.
- Tests / measurements: Done-when: 440 Hz at +10 % with key lock measures 440 Hz (level kept, playhead still 1.1x); same at -16/-6/+6/+16 %; without key lock 484 Hz. Key Shift +1 -> 466.7 Hz (466.2), -2 -> 392.8 Hz (392.0). Latency compensation: a click is heard when the deck reports it, 0.02 ms off at 0 % and 0.14 ms at +10 %. Toggle on/off while playing: max step 0.092 vs 0.098 limit. Seek with key lock plays the new material. No allocation on the audio thread (Debug, incl. seek, transpose, bend, toggles). CPU, 2 decks key lock +10 %, 256 @ 48 kHz, Release on the dev PC (16 threads): mean 3.1 %, p99 5.9 %, max ~7 % of the block budget (< 15 % target). ctest 180/180 Debug, 174/174 Release, 0 warnings.
- Notes / follow-ups: the plan wants the CPU number on the owner's laptop (D4): run `build\windows-x64\tests\DevilDJTests_artefacts\Release\DevilDJTests.exe "[.perf]"` there. Debug builds are ~65 % mean / >100 % p99 for 2 key-locked decks (unoptimised templates) — listen with Release builds; the CPU sanity test skips in Debug. Signalsmith licence text must go into THIRD_PARTY_NOTICES.txt and the About box (P8). Stretcher latency is ~150 ms of look-ahead, invisible because positions are compensated.

## 2026-11-18 · P1-07 Tempo and pitch
- What changed: `dsp/Resampler` for real-time variable-rate reading: 4-point cubic Hermite (default) and a 16-tap Kaiser-windowed sinc ("high quality"), whose tables are precomputed for rate buckets up to 2x so the low-pass narrows when playing faster; unity DC gain; outside the buffer = silence; no allocation in read(). Deck: rate = (1 + tempo %) x (1 + bend %); tempo fader with ranges +-6/10/16/50 % (default 10, other values snap, narrowing clamps), fine nudge steps, reset; pitch bend up to +-4 % that slews at 40 %/s (0 -> 4 % in 100 ms, back on release); tempo kept when a new track loads; tails of jump fades read at the same rate. Engine commands `SetTempo`, `NudgeTempo`, `SetTempoRange`, `ResetTempo`, `PitchBend`, `SetInterpolationQuality`; DeckState gets tempo, range, bend, rate. App (temporary, KEYMAP keys): 1/2 and 7/8 hold = bend down/up, Shift+1/2 and Shift+7/8 = tempo -/+ 0.1 % repeating; Decks menu: reset tempo A/B, tempo range; Options: high-quality resampling; overlay shows tempo/range/bend/rate.
- Tests / measurements: Done-when: 120 BPM click (44.1 kHz WAV decoded to 48 kHz) at +8 % measures 129.6 BPM (least-squares over 54 click onsets) with both Hermite and sinc, well within +-0.05. Also 128 BPM at -6/0/+3.3/+16 % within 0.05; playhead advances at the rate; range clamping/snapping, nudges, reset; bend ramps (0.43 % after one 512-sample block, 4 % within 0.2 s, back to 0); engine commands and state. Resampler: integer positions exact (Hermite), 1 kHz at 1.08x < 1e-3 error, sinc beats Hermite at 8 kHz, edges silent, unprepared sinc falls back to Hermite. ctest 171/171 Debug, 165/165 Release, 0 warnings.
- Notes / follow-ups: not tried by hand in the app this time (owner may be using the PC); keys are documented in the overlay. Key lock (tempo without pitch change) is P1-08. The tempo range menu sets both decks for now; per-deck ranges come with the deck view (P1-13). BPM display needs analysed BPM (P2-13).

## 2026-11-18 · Note: AppData differs between the owner's runs and Claude Code's
- Devil-DJ started by the owner (Explorer, shortcut) uses the real `%LOCALAPPDATA%\Devil-DJ\logs` and `%APPDATA%\Devil-DJ\settings.xml`. Copies started from Claude Code's tools run inside the packaged Claude app, so Windows redirects their AppData to `%LOCALAPPDATA%\Packages\Claude_pzs8sxrjxfjjc\LocalCache\...` — and that is also all Claude Code can read. This (not a logging bug) is why the owner's copies "didn't log" (P0-06 CI artifact, P1-06 Release). Owner-side logs must be read by the owner (Debug → Open log folder).
- Also: the Decks menu (load/unload deck A/B, status overlay) is now visible in every build; before, loading was only in the Debug menu, which Release hides.

## 2026-11-18 · P1-06 Deck transport
- What changed: `engine/Deck` (audio thread, no allocation): play, pause, toggle, seek (clamped), CDJ cue — paused: cue moves to the playhead and previews while held, release returns and pauses; preview + play keeps playing; playing: back to the cue and pause, release does nothing — end of track stops at the end. Position is a double in samples (linear interpolation, rate 1.0 until P1-07). Declicking: every start, stop and jump uses a 2 ms equal-power fade; a jump keeps the old read head as a fading tail (up to 4, so rapid jumps also fade). Engine: commands `Play`, `Pause`, `TogglePlay`, `CuePress`, `CueRelease`, `Seek` (names per ARCHITECTURE §3.2), `DeckState` in EngineState (loaded, playing, cue preview, at end, position, cue point, length, rate), decks summed to the master bus (mixer comes in P1-10/11). Loading onto a sounding deck now fades it out first and swaps when silent, so the old buffer is only released once nothing reads it; a track superseded while waiting is released unused. App: temporary deck keys from KEYMAP.md — Z cue / X play (deck A), M cue / , play (deck B), Shift+Z / Shift+M = track start — edge-triggered (no key repeat); overlay shows each deck's state, position / length and cue point.
- Tests / measurements: 17 deck tests — cue state machine (set + preview + return; back cue; preview → play; repeated back cue; cue at end), play/pause/toggle, end of track, seek clamping, exact sample read-out, empty deck, reset on load; clicks: opposite-phase seek, play/pause/cue on peaks, 8 jumps inside one fade, 2,000-step random transport fuzz — max sample step ≤ 1.5 × the 1 kHz sine's own slope everywhere; silent within 2 ms of pause. Mutation check: with the fade cut to 1 sample, 4 of the 5 click tests fail. 7 engine transport tests incl. fade-then-swap timing on load, superseded pending load, two decks summing, no allocation while playing/seeking/cueing (Debug). ctest 159/159 Debug, 153/153 Release, 0 warnings.
- Manual: Debug app, 10-min MP3 on deck A, X started playback (overlay PLAY). The rest of the key test was stopped because the owner was using the PC (synthetic keys went to the focused Chrome window) — owner to try Z/X by hand.
- Notes / follow-ups: deck keys use key codes, not scan codes yet (P1-16). The track's own end is not faded (as on CDJs). "positionSamples" isn't latency-compensated yet (needed once waveforms draw in P1-14).

## 2026-11-18 · P1-05 TrackLoader thread
- What changed: `engine/TrackLoader` — 2 low-priority pool threads decode (+ resample to the device rate, + xxHash3 content hash of size + first/last 1 MB), results go to the message thread (`callAsync`, or an injected poster in tests), where `engine/BufferRegistry` takes ownership (`shared_ptr<const TrackBuffer>`) and `LoadTrack{deck, raw pointer, id}` goes to the engine. The engine keeps a slot per deck (4); a replaced/unloaded buffer's id goes back through an SPSC queue (with a 16-entry retry list if it's full) and the 10 Hz housekeeping timer releases it from the registry, so the audio thread never touches a ref count or frees memory. A newer load on the same deck cancels the older one; destroying the loader cancels and waits; results arriving after that are ignored. Progress callbacks (decode 0–80 %, resample to 100 %, throttled to 5 % steps). `TrackBuffer::liveCount()` counter. EngineState gets per-deck slot state. App: Debug → Load track to deck A/B… (file picker) and Unload; the overlay shows deck status, load progress and live/registered buffers with MB. Generator v3 adds a 10-minute MP3.
- Tests / measurements: 7 loader tests (load → engine slot at 48 kHz, progress to 100 %, hash; replace A → old buffer freed after one engine block + housekeeping, counter back to the expected value; deck B independent; unload; supersede (10-min MP3 cancelled by a WAV); missing file error; destroy while loading; hash stable/different/empty). Glitch test: engine on a fake 48 kHz/256 device playing a tone while the 10-min MP3 loads → 0 blocks over budget, 0 RealtimeGuard violations, peak callback load 0.49 %; load took 1.8 s (Release) / 7.4 s (Debug). ctest 135/135 Debug, 129/129 Release, 0 warnings. Manual (Debug app, Realtek 48 kHz/512): loaded the 10-min MP3 into deck A (3.9 s, 220 MB), replaced it with a 5 s WAV → 1 buffer alive, 2 MB; 0 xruns, 0 RealtimeGuard violations.
- Notes / follow-ups: tracks are converted to the device rate at load; if the device rate changes later, loaded tracks need reloading (handle in P1-06/P1-19). Media Foundation MP3 decoding appends sample by sample — fine at 1.8 s for 10 min, could be optimised if P8-03 needs it. Python tool tests now take ~24 s because they generate the 10-min MP3 twice.

## 2026-11-18 · P1-04 Decoder abstraction
- What changed: `engine/TrackDecoder` → `decodeTrack(file, {targetSampleRate, cancel})` returns `util::Result<unique_ptr<TrackBuffer>>` (new `util/Result.h`). WAV/AIFF/FLAC/Ogg via JUCE readers; MP3/M4A (AAC, ALAC)/AAC via Windows Media Foundation `IMFSourceReader` (float PCM). Output float stereo (mono duplicated, > 2 channels → first two), converted to the device rate with the new `dsp/SincResampler` (Kaiser-windowed sinc, 32 zero crossings, β 9, cutoff 0.95 × lower Nyquist; polyphase table with 512 phases; SSE dot products; long signals split across up to 8 threads). Gapless: `engine/Mp3Gapless` reads the Xing/Info + LAME header (frames, encoder delay, padding) and trims MP3s exactly — Windows' MP3 decoder ignores it, which left audio 577 samples late plus 731 samples of tail; M4A is cut to the length the file declares (MF already skips AAC priming). New `dsp` static library (pure C++, no JUCE).
- Tests / measurements: resampler (44.1→48 k sine error < 1e-4, passband ±0.05 dB up to 19 kHz, 30 kHz alias at 96→48 k < −80 dB, DC unity, impulse timing ±1 sample; 60 s mono 44.1→48 k in 0.04 s Release on this 16-thread PC, 0.61 s before optimising). Decoder: WAV/AIFF/FLAC equal the 16-bit reference sample for sample; Ogg/MP3 duration within 1 ms, first/last audible sample on time, pitch and channel order right; ALAC (encoded by Media Foundation inside the test) lossless and AAC on time, both within 1 ms of the declared length; mono → both channels; 44.1→48 k and 48→44.1 k at load; all 43 generated audio files decode with the manifest duration ±1 ms; missing/unsupported/corrupt/empty/fake-MP3 files give errors; cancel works. MP3 header parser: real file, ID3v2 skip, junk, trim with decoders that drop 0/528/529 samples. Generator v2: `formats/` (ref 440 Hz L / 660 Hz R as WAV/AIFF/FLAC/Ogg/MP3, mono, 48 kHz, corrupt), int16 quantised in Python so all lossless formats hold identical samples. MP3/M4A tests skip where Media Foundation isn't installed. ctest 128/128 Debug, 122/122 Release, 0 warnings.
- Notes / follow-ups: the test ALAC/AAC encoder pads the last frame and the MP4 sink declares the padded length, so those files end 15 ms after the audio (silent); real files with exact edit lists should come out exact — check with the owner's eval tracks. MP3s without a LAME/Xing header (some old CBR encoders) aren't trimmed. iTunes `iTunSMPB` gapless tags aren't read yet.

## 2026-11-18 · P1-03 Output routing
- What changed: `engine/OutputRouter` (pure function) with three layouts: Stereo (master on 1/2, no cue), 4-channel (master 1/2, cue 3/4; master only if the device has < 4 outputs), Split (left = master summed to mono, right = cue summed to mono, 0.5·(L+R) so it can't clip); unused outputs cleared; 1-output devices get the master in mono. Engine now renders separate master and cue buses (allocated in `prepare`, processed in chunks if the device block is larger), new `SetOutputLayout` command, test tone has a bus and a constant-power pan; EngineState reports layout, active outputs and whether the cue is audible. `AudioDeviceService::setOutputChannelCount` opens 2 or 4 outputs (persisted with the device XML). Settings: `outputLayout`. Audio settings dialog: Output layout picker with a tooltip describing each layout, Tone: master / Tone: cue / Stop buttons, routing status line (warns when the cue can't be heard).
- Tests / measurements: 8 router tests (each layout, fallbacks, mono device, no clipping, null pointers), engine routing tests (tone panned hard L/R per bus lands only on the expected output with the expected RMS in each layout; cue dropped and reported on a stereo device; chunked blocks; unprepared engine silent), 2 device tests (2/4 outputs opened and restored; engine sees 4 outputs and routes the cue end to end). ctest 106/106 Debug, 100/100 Release, 0 warnings. Manual on Realtek speakers: 4-channel opened outputs 1-4 ("on 4 outputs"), Split back to 2, tooltip shown, cue tone played, Split restored after a restart; owner's settings reset to default afterwards.
- Notes / follow-ups: the first P1-03 commit (55d3362) went out without this entry and the PLAN tick because a formatting check stopped my script part-way; fixed in the follow-up commit. Windows' "main window" of a process is its most recently active top-level window, so test scripts must close the main window explicitly (that explains P1-01's "didn't exit": it closed the dialog). P1-12 adds cue buttons, the cue/master mix and headphone level on top of this.

## 2026-11-18 · P1-02 AudioEngine skeleton
- What changed: `engine/AudioEngine` (juce::AudioIODeviceCallback, `prepare/reset/process`): `send()` pushes `EngineCommand` (std::variant of POD structs, trivially copyable; first command `SetTestTone`) into a 1024-slot SpscQueue, full queue counted; the callback enters `ScopedRealtimeContext`, drains at most 256 commands per block, clears the outputs, renders the test tone (sine, 20 ms gain ramp), measures its own time per block and publishes `EngineState` (block counter, host time, rate/block size, smoothed CPU load + decaying peak, engine xruns = blocks over budget, commands processed, test tone) through a TripleBuffer; `readState()` for the UI. New `ui` module with `DebugOverlay` (F12 or Debug → Debug overlay): CPU bar with peak tick, device rate/buffer/latency, blocks, engine and device xruns, commands, test tone, RealtimeGuard violations (Debug); repaints from VBlankAttachment, reads snapshots via functions (no engine pointer). Debug menu: "Test tone 440 Hz on/off". App wires engine ↔ device service and detaches the callback before destroying the engine.
- Tests / measurements: 8 engine tests: silence by default (device buffer garbage cleared), 440 Hz at −12 dB (RMS within 1e-3, 220 ± 1 zero crossings in 0.5 s), on/off without clicks (max step ≤ the sine's own slope), CPU load published, 256-commands-per-block limit, full queue, no allocation in 100 callbacks incl. commands (Debug), runs as the device callback through AudioDeviceService. ctest 91/91 Debug, 85/85 Release, 0 warnings. Manual (Debug build, Realtek speakers 48 kHz/512): overlay shows 0.0–0.1 % CPU, 0 xruns, RealtimeGuard violations 0 with the tone on and off; tone audible, toggled from the menu.
- Notes / follow-ups: `juce::String(x, 0)` means "as many decimals as needed", not zero — use `roundToInt`. F12 is a temporary key handler until the KeyboardController (P1-16).

## 2026-11-18 · P1-01 Audio device manager
- What changed: `engine/AudioDeviceService` owns `juce::AudioDeviceManager`: lists device types (on this PC: Windows Audio, Windows Audio (Exclusive Mode), Windows Audio (Low Latency Mode), DirectSound), devices, sample rates, buffer sizes; `setDeviceType/OutputDevice/SampleRate/BufferSize` apply live and reject unsupported values; state saved/restored as XML (falls back to the default device if the saved one is gone or the XML is unreadable); `getStatus()` with buffer/driver/total latency in ms, xruns (JUCE: driver count, or callbacks over the buffer time) and audio CPU load; every change logged. `setAudioCallback()` is where the engine plugs in (P1-02). App: always-visible **Options → Audio settings…** opens a temporary dialog (JUCE device selector + live latency/xrun/CPU line; full page in P1-19); the choice is stored in the new `audioDeviceState` setting. Debug menu moved into `AppMenu`.
- Build: engine and app_core are now INTERFACE libraries whose sources compile into each executable (app, tests), because JUCE modules can only be compiled once per executable. Replaces the P0-11 workaround of listing Settings.cpp in the tests.
- Tests / measurements: 8 tests against a fake device type (no hardware needed; CI-safe): default device, live switching while audio flows to the same callback, invalid choices rejected, save/restore, fallback, latency maths, xruns counted when the callback overruns (12 ms in a 5.3 ms buffer), status text keeps non-ASCII names. Repeated 10×. ctest 83/83 Debug, 77/77 Release, 0 warnings. Manual on this PC: dialog shows Realtek speakers, 48 kHz, 512 samples, 21.3 ms total latency, 0 xruns; switched to Low Latency Mode live; restart reopened Low Latency Mode (owner's setting reset to default afterwards).
- Notes / follow-ups: fixed a bug found while testing: `juce::String::formatted("%s", utf8)` garbles text on Windows (it uses wide printf) — don't use `%s` with `formatted`. Realtek's driver offers only 512 samples in Low Latency Mode. With a dropdown open, JUCE treats the window's close button as "dismiss the dropdown" (expected).

## 2026-11-18 · Phase 0 gate passed
- CI green on `main` (run 44159622127). The CI-built Release exe (artifact from 6cb119d) opens its window on the owner's laptop, showing JUCE 8.0.15 | TagLib 2.3.1.
- Next: Phase 1, task P1-01 (audio device manager). Needed soon: D4 laptop specs for the P1-08 / P1-20 measurements.

## 2026-11-18 · P0-06 fix: exe didn't start on the owner's laptop
- Cause: the exe used the dynamic MSVC runtime (MSVCP140.dll, VCRUNTIME140.dll, VCRUNTIME140_1.dll, UCRT). The dev PC has them via Visual Studio; a normal laptop may not, or has an older version than the VS 2026 toolset needs, so Windows refused to load the exe before any code (and logging) ran.
- Fix: static runtime everywhere — `CMAKE_MSVC_RUNTIME_LIBRARY = MultiThreaded$<$<CONFIG:Debug>:Debug>` and vcpkg triplet `x64-windows-static`. Release exe now imports only Windows system DLLs; 5.4 MB (was 4.9 MB). New CI step fails if the exe imports msvcp/vcruntime/concrt/ucrtbase/api-ms-win-crt-*.
- Tests / measurements: fresh configure with warnings as errors; Debug + Release 0 warnings; ctest 75/75 and 69/69; Release exe launches and logs.

## 2026-11-18 · P0-06 CI
- What changed: `.github/workflows/windows.yml` on `windows-latest` for pushes to `main`, PRs and manual runs: Python 3.11 + numpy/soundfile, vcpkg cloned at the manifest's `builtin-baseline` with a cached binary cache, cached FetchContent dir (JUCE), configure with the `windows-x64` preset (generator picked from the installed Visual Studio via vswhere: VS 2026 or 2022) and `DEVILDJ_WARNINGS_AS_ERRORS=ON`, build Debug + Release, ctest both (generates test signals, runs licence check), explicit `tools/check_licenses.py`, upload `Devil-DJ.exe` (Release) as an artifact.
- Tests / measurements: first run on `main` (5066f11, run 44156795064) green in 7 min 36 s including building all vcpkg ports from scratch; artifact `Devil-DJ-<sha>-windows-x64` 2.3 MB zip.
- Notes / follow-ups: repo is `github.com/wacker23/devil-dj` (D3). It is currently **public**; the plan's default was private — owner to confirm. Phase 0 gate: owner still has to launch the CI exe on the laptop.

## 2026-11-18 · P0-13 Test signal generator
- What changed: `tools/gen_test_signals.py` (numpy + soundfile) writes 36 deterministic WAVs (44.1 kHz, 16-bit stereo, ~70 MB, ~2 s to generate) into git-ignored `tests/data/generated/`, plus `manifest.json` with ground truth per file: click tracks at 90/120/128/140/174 BPM (first beat 0.5 s = frame 22050, 2 kHz accented downbeat every 4 beats, 30 s); sines 440 Hz −6 dBFS and 1 kHz −6/−20 dBFS; 20 Hz–20 kHz log sweep; I–IV–V–I loops in all 24 keys (key index 0–23 as in the DB schema, Camelot code, harmonic-minor V); padded click/sine (2 s before, 3 s after) and 5 s silence. Skips when up to date (`--force` to redo). `tests/TestData.h` gives C++ tests the folder and manifest.
- Tests / measurements: 11 Python tests (files/formats, click onsets ±1 frame and spacing, downbeat accents, padding, silence, sine frequency/level, tonic is the strongest pitch class in every key loop, Camelot codes vs MATCHER_SPEC §13, no clipping, byte-identical reruns, up-to-date skip). 2 C++ tests decode every file with JUCE and check sample rate/channels/length and click first-beat frames. ctest runs the generator as fixture `test_signals` before all C++ tests: from an empty folder, 75/75 Debug, 69/69 Release, 0 warnings.
- Notes / follow-ups: "Done when: CI generates the files" is met through ctest (CI will run ctest). numpy/soundfile/clang-format listed in LICENSES.md as dev-only tools.

## 2026-11-18 · P0-12 Fraction type
- What changed: header-only `util/Fraction` (int64 numerator/denominator; always normalised: denominator > 0, reduced, never INT64_MIN). `+ − × ÷`, compound ops, unary minus, `reciprocal`, `<=>`/`==`, `floor`, `ceil`, `fractionalPart`, `isInteger`, `toDouble`, `toString`, `fromDouble(x, maxDen)` (continued fractions + best semiconvergent). Constexpr, noexcept, trivially copyable, no allocation (audio-thread safe). Every multiply/add is overflow-checked with a portable 64×64→128 multiply; multiplication cross-cancels first; comparisons are exact via 128-bit cross products. On overflow the result is the nearest fraction with denominator ≤ 2^30 and `Fraction::overflowCount()` increments. Division by zero asserts and gives 0.
- Tests / measurements: 15 tests incl. 5 property tests × 100k random cases with fixed seeds (normalised results; commutative/associative/distributive, identities and inverses with zero overflows; ordering trichotomy/transitivity/translation and agreement with doubles; floor/ceil/fractional part; fromDouble round-trip). Plus compile-time checks, overflow saturation, exact comparison past 64 bits, INT64_MIN input. Mutation check: breaking `+` fails the constexpr test at compile time; flipping negative comparison fails 4 tests. Property tests take 3.2 s in Debug, 0.6 s in Release. ctest 72/72 Debug, 66/66 Release, 0 warnings.
- Notes / follow-ups: none.

## 2026-11-18 · P0-11 Settings store
- What changed: `app/Settings` wraps `juce::PropertiesFile` at `%APPDATA%\Devil-DJ\settings.xml`. Typed keys `SettingKey<T>{name, default}` (bool/int/double/juce::String) declared in one place, `app/SettingsKeys.h` (`mainWindowState`, `showDebugMenu`). `get`/`set`/`reset`/`isStored`, `Settings::Listener` notified only when a value really changes, autosave 500 ms after a change + on destruction, `save()` for immediate writes. MainWindow and Main use it; the Debug menu can now also be switched on in Release with the `showDebugMenu` setting. Startup logs the settings path.
- Tests / measurements: 7 Settings tests (defaults for test keys and for every app key, survive restart incl. Korean text, immediate save, listeners on real changes only, explicit default is stored, real path is `%APPDATA%\Devil-DJ\settings.xml`). Manual: Release app resized to 1400×900 at (300,200), closed, reopened → same rect. ctest 57/57 Debug, 51/51 Release, 0 warnings.
- Notes / follow-ups: the tests compile `src/app/Settings.cpp` directly because JUCE modules add their sources to every target that links them, so a second static library linking JUCE would duplicate symbols. Before engine/ui code needs JUCE in several targets (P1-02), set up one shared JUCE static library that the app and tests both link.

## 2026-11-18 · P0-10 Logging + crash dumps
- What changed: `util/Log` — async logger (callers format, a writer thread does all file I/O), `logInfo/logWarning/logError/logDebug` with `std::format`, file `<dir>/devil-dj.log`, new file per session (previous → `.1.log`), size rotation (4 MB × 5 files by default), bounded queue (10k lines, overflow counted), messages before `start()` are kept, `flush()`/`stop()` drain everything. In a `ScopedRealtimeContext` messages are dropped before formatting (counted). `util/CrashHandler` — `SetUnhandledExceptionFilter` + `std::set_terminate`: writes `devil-dj-crash-<date>-<time>-<pid>.dmp` (MiniDumpWriteDump, normal + indirect memory + thread info) and a `[FATAL]` line via the lock-free `Log::writeEmergency`; crash path doesn't allocate. App: logs to `%LOCALAPPDATA%\Devil-DJ\logs` from startup to shutdown; temporary **Debug** menu (Open log folder, Crash test on UI / worker thread), shown in Debug builds or with `--debug-menu`.
- Tests / measurements: 8 Log tests (format, pre-start queue, drain on stop, session rotation, size rotation keeps 3 files ≤ limit, 4 threads × 1000 lines no loss, real-time drop, emergency write) + 2 crash tests (in-process `writeMinidump` = valid `MDMP`; test exe re-launches itself into a hidden test that crashes on a worker thread → exit 0xC0000005, dump present, FATAL line names it). Manual: clicked both Debug-menu crash items (Debug build UI thread, Release `--debug-menu` worker thread): ~375 KB dump + FATAL log line each; normal close logs "shut down cleanly". ctest 50/50 Debug, 44/44 Release, 0 warnings.
- Notes / follow-ups: dbghelp is now linked in all configs (system library). With a debugger attached the debugger gets the exception instead. Hide the Debug menu behind a setting before 1.0. Opt-in upload of dumps is P8-10.

## 2026-11-18 · P0-09 RealtimeGuard
- What changed: `util/RealtimeGuard.{h,cpp}`. In Debug (`DEVILDJ_REALTIME_GUARD=1`, set by CMake for the Debug config only) all 16 replaceable global `operator new/delete` forms (plain, array, nothrow, aligned, sized) check a `thread_local` depth counter; `ScopedRealtimeContext` increments it (nestable). A violation is counted, then the handler runs with the guard off: default handler logs one stack trace per process (CaptureStackBackTrace + DbgHelp symbols, to stderr and OutputDebugString) and `__debugbreak()`s if a debugger is attached (our own jassertfalse equivalent, so util doesn't depend on JUCE). `setRealtimeViolationHandler()` lets tests count instead. `devildj_util` is now a static library (linked before the CRT, so its operator new wins). Release: empty inline stubs, `kRealtimeGuardEnabled == false`.
- Tests / measurements: 7 Debug tests (new/delete, vector growth, aligned/nothrow, outside scope ignored, nesting, per-thread, handler may allocate) + 1 Release test (compiled out, no counting). Hidden demo `DevilDJTests.exe "[.realtime-demo]"` prints the trace; frame #00 is the offending caller. ctest 40/40 Debug, 34/34 Release, 0 warnings.
- Notes / follow-ups: the Release `ScopedRealtimeContext` has a user-provided ctor so `ScopedRealtimeContext guard;` doesn't raise C4101. The app links util once the engine exists (P1-02); the trace goes to util/Log after P0-10.

## 2026-11-18 · P0-08 Lock-free primitives
- What changed: header-only `devildj::util` target with `SpscQueue<T, Capacity>` (power-of-two ring, monotonic acquire/release indices, cached opposite index, cache-line separated; `tryPush` copy/move, `tryPop(T&)` / `tryPop()` → optional), `TripleBuffer<T>` (3 slots, atomic middle index + fresh bit; `write`, `writeBuffer`+`publish`, `read`, `hasNewData`), `GarbageQueue<Capacity>` (audio thread queues `{deleter, ptr}` pairs via `tryRelease`/`tryReleaseWith`; housekeeping calls `collect()`; full queue → false + `failedReleases()` counter; destructor collects the rest). Removed the P0-01 `StyleExample.h`.
- Tests / measurements: 16 new tests. SpscQueue stress 10M items over 2 threads, no loss/reorder: 0.02–0.04 s Release, 0.24 s Debug. TripleBuffer 2M publishes, no torn reads or going backwards. GarbageQueue 200k objects released/collected across threads, none leaked. Stress tests repeated 20× in Release: all pass. ctest 33/33 in Debug and Release, 0 warnings.
- Notes / follow-ups: MSVC C4324 (padding from `alignas`) is disabled locally in SpscQueue.h because the padding is the point. Housekeeping timer that calls `collect()` comes with the engine (P1-02).

## 2026-11-18 · P0-07 License checker
- What changed: `tools/check_licenses.py` (stdlib only) collects FetchContent names from `cmake/Dependencies.cmake`, `vcpkg.json` dependencies, and every port installed in the build's vcpkg tree (catches transitive zlib/utfcpp), then checks each against a new machine-readable "Manifest packages" table in `docs/LICENSES.md`. Fails on unlisted packages, forbidden families (GPL/AGPL/LGPL/NC/SSPL/...) or licences outside the allowed set. Registered in ctest as `tools.check_licenses` and `tools.check_licenses.unittests`.
- Tests / measurements: 11 Python unit tests (incl. fake GPL row, unlisted vcpkg/FetchContent/transitive package, commented-out declaration). Manual: appending `fake-gpl-lib` to vcpkg.json makes `ctest` fail; restoring it passes. ctest 17/17 in Debug and Release.
- Notes / follow-ups: CI (P0-06) was skipped for now (no GitHub repo yet, D3); since the check is a ctest test, CI picks it up automatically once it exists.

## 2026-11-18 · P0-05 Test harness
- What changed: `tests/` has one folder per src module (app, engine, dsp, analysis, library, beatmaker, codebeat, matcher, ui, util), each with a `*SmokeTests.cpp` tagged `[smoke][<module>]`. One `DevilDJTests` exe (`juce_add_console_app`, links Catch2WithMain + juce_core + SQLite + xxHash). `enable_testing()` + `catch_discover_tests(... DISCOVERY_MODE PRE_TEST)` registers each TEST_CASE with ctest. The P0-04 link tests moved into `tests/library/`.
- Tests / measurements: `ctest --preset windows-x64-debug` and `-release`: 15/15 pass in ~0.5 s. 0 build warnings.
- Notes / follow-ups: the smoke tests check assumptions later code relies on (lock-free atomics, trivially copyable command variant, seeded RNG, UTF-8 Korean strings, SQLite FTS5 + thread safety). Real module tests replace or join them as each module gets code.

## 2026-11-18 · P0-04 vcpkg manifest
- What changed: `vcpkg.json` (catch2, sqlite3 with fts5, taglib, xxhash; baseline 0df93a05), preset uses `$env{VCPKG_ROOT}` toolchain with triplet `x64-windows-static-md` (static libs, no DLLs to ship). `find_package` calls in `cmake/Dependencies.cmake`. `tests/DevilDJTests` links Catch2 + SQLite + xxHash; the app links `TagLib::tag` and shows the TagLib version in a temporary build-info line.
- Tests / measurements: 3 test cases / 7 assertions pass in Debug and Release (SQLite in-memory query, FTS5 compiled in, xxHash determinism). Debug + Release build with 0 warnings. vcpkg package build added ~2 min to the first configure.
- Notes / follow-ups: vcpkg cloned to `C:\devcpkg`, `VCPKG_ROOT` set for the user. TagLib pulls in zlib (Zlib) and utfcpp (BSL-1.0); both added to LICENSES.md. Tests aren't registered with ctest yet (P0-05).

## 2026-11-18 · P0-03 App target
- What changed: `src/app/` Main.cpp (JUCEApplication, single instance, dark LookAndFeel_V4), MainWindow (resizable, native title bar, min 960×600, saves/restores window state), MainComponent (empty, draws the name). Window state lives in `%APPDATA%\Devil-DJ\settings.xml` via a plain `juce::PropertiesFile` until P0-11 wraps it.
- Tests / measurements: launched Debug exe, resized to 1100×700 at (150,120), closed, relaunched → restored at 1100×699 (1 px frame rounding). Exits with code 0.
- Notes / follow-ups: exe path matches CLAUDE.md: `build\windows-x64\srcpp\DevilDJ_artefacts\Debug\Devil-DJ.exe`.

## 2026-11-18 · P0-02 CMake + presets
- What changed: top-level CMakeLists (C++20, `devildj::compile_options` with `/W4 /permissive- /utf-8 /MP`, `DEVILDJ_WARNINGS_AS_ERRORS` option for CI), CMakePresets (configure `windows-x64`, build + test presets debug/release), `cmake/Dependencies.cmake` with JUCE 8.0.15 via FetchContent (shallow).
- Tests / measurements: configure 95 s first time (JUCE download + juceaide). Debug and Release build with 0 warnings. MSVC 19.50 (VS 2026 Community), CMake 4.1.1 bundled, Windows SDK 10.0.26100.
- Notes / follow-ups: generator is "Visual Studio 18 2026" instead of 2022 (owner's machine). CI (P0-06) needs a runner image with VS 2026, or a second preset for 2022. VS's CMake isn't on PATH by default; use a Developer PowerShell or add `...\Common7\IDE\CommonExtensions\Microsoft\CMake\CMakein`.

## 2026-11-18 · P0-01 Repository skeleton
- What changed: folder tree from CLAUDE.md (src/*, js/codebeat, tests, tools, installer, cmake, docs/reports; empty folders hold `.gitkeep`), `.gitignore`, `.gitattributes` (LF text, binary audio), `.editorconfig`, `.clang-format` (LLVM base, Allman braces, 4-space, 120 cols), `src/util/StyleExample.h`.
- Tests / measurements: `clang-format --dry-run --Werror src/util/StyleExample.h` passes (clang-format 23.1.5 from `pip install --user clang-format`; dev tool only, not shipped).
- Notes / follow-ups: owner's machine has Visual Studio **2026** (v18) without the C++ workload; P0-02 presets will target "Visual Studio 18 2026" instead of 2022.

## 2026-11-18 · Planning: Track Matcher
- Added docs/MATCHER_SPEC.md and tasks P2-24, P3-19 (rewritten), P3-24, P3-25, P6-09…P6-13, P7-07…P7-09. Old P7-07/P7-08 (video, phone remote) are now P7-10/P7-11 (stretch).

## 2026-11-17 · Planning
- Plan, architecture and module specs written. Framework decided: C++20 + JUCE 8 (D2).
- Next: Phase 0, task P0-01.
