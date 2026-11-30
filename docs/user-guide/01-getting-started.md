# Getting started

## Install

Run `Devil-DJ-<version>-setup.exe`. Installation needs no administrator rights: it installs for your Windows user only, into `%LOCALAPPDATA%\Programs\Devil-DJ`. Windows may warn that the publisher is unknown. Choose **More info > Run anyway**; the installer isn't signed yet.

Your data lives outside the program folder, so updating or reinstalling keeps it:

| What | Where |
| --- | --- |
| The library (tracks, cues, grids, playlists, history) and settings | `%APPDATA%\Devil-DJ` |
| Library backups (one a day, the newest 7 kept) | `%APPDATA%\Devil-DJ\backups` |
| Logs and waveform caches | `%LOCALAPPDATA%\Devil-DJ` |
| Your beats, edits, recordings, samples and keymaps | `Documents\Devil-DJ` |

## Updates

Once a day, a few seconds after it starts, Devil-DJ asks GitHub whether a newer version has been published (github.com/wacker23/devil-dj/releases). It sends nothing about you or your music: only the version you have, in the request's name tag, and your internet address, as any web request does. When there is one, the status line says so and **Options > Download Devil-DJ x.y.z...** appears. Nothing pops up during a set.

- **Options > Check for updates now** asks at once and answers in a window: **Download** opens the installer in your web browser, **Skip this version** stops the reminders until the next one, **Later** closes it.
- **Options > Check for updates automatically (once a day)** turns the daily check off or on.
- To update, close Devil-DJ and run the new installer over the old one. Your library, settings and recordings stay.

## Crash reports

If Devil-DJ ever closes by itself, it asks at the next start whether to send a report. Nothing is sent unless you post it yourself:

- The report is a zip with the crash file, that session's log and a short summary (version and Windows edition).
- The log names the tracks you loaded; your Windows user name is taken out. The crash file holds part of what Devil-DJ had in memory. You can open the zip and look before you send it.
- **Don't ask again** stops the question; **Options > Report a problem...** still makes a report when you want one.

When you uninstall, Devil-DJ asks whether to delete the library and settings as well; the answer defaults to No. Your music and `Documents\Devil-DJ` are never touched.

## Size

**Options > UI size** makes everything 100–200 % big; touch mode adds another 25 %. **Options > Theme** switches between the dark look and a light one for daylight; it applies the next time Devil-DJ starts.

## The setup guide

The first time Devil-DJ starts, the setup guide opens. You can bring it back with **Options > Setup guide**.

1. **Sound**: choose where the music goes and how you hear the next track (see below). Use the test tones to check the speakers and the headphones.
2. **Music**: add your music folder to the library.
3. **Keys**: shows the keyboard map and the keys to learn first.

## Sound and headphones

Open **Options > Audio settings**. The page has three parts.

1. **Sound card.** Pick the driver, the output device, the sample rate and the buffer size. The page shows the delay each buffer size gives.
   - **Windows Audio** suits most laptops.
   - **Windows Audio (Exclusive Mode)** and **(Low Latency Mode)** give less delay.
   - Below about 12 ms, the timing feels immediate.
2. **Headphones.** This sets how you hear the next track before the crowd does:
   - **Speakers only**: no headphone cue.
   - **Split cable**: one stereo output with a Y-splitter cable. The left ear carries the master in mono and the right ear the cue in mono. This works on any laptop.
   - **4-channel**: an audio interface with two stereo outputs, master on 1/2 and headphones on 3/4.
   - **Separate device**: the master on one device and the headphones on another, for example the laptop jack plus USB headphones.
3. **Check.** Test tones, the latency, a glitch counter and the CPU load.

If the output device is unplugged mid-set (a USB interface or Bluetooth headphones), Devil-DJ carries on through the laptop speakers. It returns to the device by itself when the device is back; the status line says what happened.

## Your music

Use **Decks > Add music folder to the library…**, or drag folders and files onto the library. Your files stay where they are. In the background, Devil-DJ finds each track's BPM, beatgrid, key, loudness, phrases and energy. Loading is then instant, and decks can sync.

Supported files: WAV, AIFF, FLAC, Ogg Vorbis, MP3, AAC / M4A (and ALAC).

Other sources:
- **Decks > Import playlist (M3U / M3U8)…**
- **Decks > Import library from other software (XML)…**: cues, grids and playlists come too.
- **Options > Spotify**: playlists matched to the files you have. No audio comes from Spotify.

If you move your music, use **Decks > Relocate missing files** to find it again.

## The screen

- **Decks** are at the top, with their waveforms: zoomed in at the playhead, plus an overview of the whole track. Each deck shows its BPM, key, pads, loop and cue controls.
- The **mixer** is in the middle: trim, three-band EQ, filter, fader and the headphone CUE per channel. Below them are the crossfader and the master and headphone levels.
- The **library browser** is at the bottom, beside the Next Track panel of suggestions. **Ctrl+Tab** switches the bottom panel between the browser, the Beat Maker, the transition editor (MIX) and the Code deck.
- The **FX / SAMPLER / REC / AUTOMIX** tabs sit beside the browser.

## Your first mix

1. Select a track in the browser (arrow keys, or **Ctrl+F** to search). Press **Tab** to load it onto deck A.
2. Press **X** to play deck A, and push the crossfader left with **G** (held, it glides) or **Shift+G** (snaps).
3. Select the next track and press **Enter** to load it onto deck B.
4. Press **Ctrl+O** to put deck B in your headphones (CUE), and **.** to SYNC it to deck A.
5. Press **,** to start deck B on a downbeat. With Quantize on (the **`** key) it waits for the beat.
6. Bring it in: glide the crossfader right with **H**, or press **T** for an automatic transition. Use the EQ kills while you do: **Ctrl+J / K / L** on deck B, **Ctrl+A / S / D** on deck A.
7. Press **N** to load the Next Track panel's top suggestion onto the idle deck.

## When something is wrong

| Problem | What to try |
| --- | --- |
| No sound, but the meters move | Options > Audio settings: the right output device? Play the speaker test tone. Is Windows' volume mixer muting Devil-DJ? |
| Crackles or dropouts | A larger buffer, or another driver; close heavy apps. F12 shows CPU use and glitches. |
| The touchpad seems dead while you play pads from the keyboard | Windows mutes a precision touchpad while keys are pressed: Options > Touchpad and keyboard pads together… explains the fix. |
| A track won't load | It may be damaged or not an audio file; the status line says why. |
| "The library was damaged" at start | Devil-DJ has put back the newest backup; anything added after that backup needs adding again. The damaged file is kept beside it. |
| Devil-DJ closed by itself | At the next start it asks to send a report. **Send a report...** makes a zip in `Documents\Devil-DJ\Crash reports`, shows it, and opens a new issue on GitHub: describe what you were doing, drag the zip into the box and press Create. **Options > Report a problem...** does the same at any time. |
| Something else | The newest log in `%LOCALAPPDATA%\Devil-DJ\logs` says what happened (paste it into Explorer's address bar). |
