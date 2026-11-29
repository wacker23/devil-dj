# Beat Maker

The Beat Maker is a groovebox inside Devil-DJ. It has a step sequencer for 8 drum tracks and a piano roll for 4 synth tracks. Its patterns lock to the master tempo (FOLLOW) or play at their own BPM. It has its own mixer channel, **BEATS**, with EQ, a fader and a headphone CUE, and you can send it to the FX or put it on a crossfader side.

Press **Ctrl+Tab** to show it in place of the browser. Click the grid, or tab into it, to give it the keys. Your work saves itself to `Documents\Devil-DJ\Beats\Current.ddjbeat` a moment after each change. Double-clicking any `.ddjbeat` file opens it here; the project it replaces is kept as `Previous.ddjbeat`.

## A first beat

1. **Space** (or PLAY) starts the Beat Maker on the next bar.
2. **1** selects drum track 1 (the kick). Move the step cursor with the arrow keys and press **Enter** on steps 1, 5, 9 and 13: four on the floor.
3. **2** for the snare or clap, with Enter on steps 5 and 13. **3** for the closed hat, with Enter on every other step.
4. Use **Shift+Up / Shift+Down** to set a step's velocity, and **- / =** for swing.

With the mouse, click a step to toggle it, or drag along a row to paint. Alt-drag on a step sets its velocity, and the velocity lane under the grid works too. Right-click a step for its editor: probability, micro-timing (earlier or later), and ratchets of 2–4 hits in one step.

## Sounds

Every drum sound is synthesized: kick, snare, clap, closed and open hat, three toms, rim, cowbell and shaker. Each has presets such as *Tight*, *Boomy* and *Distorted*.

- A track's sound picker changes the sound, and so do **Shift+Left / Shift+Right**.
- Kits (*Club*, *Minimal*, *Breaks*, *Trap*, *Lo-fi*) set all 8 tracks at once.
- The open and closed hats choke each other.
- **Your own samples:** drop WAV files on a row, or press **Ctrl+O** to pick a WAV, AIFF or FLAC file. The chooser opens in `Documents\Devil-DJ\Samples`, which is a good home for them: the Code deck finds its folders by name.

## Patterns and songs

- There are 8 patterns, **A–H**; **Ctrl+1 … Ctrl+8** picks one.
- **L** sets the length: 16, 32 or 64 steps. Page Up / Page Down move between the pages of 16.
- Copy, paste and clear steps with **Ctrl+C / Ctrl+V / Delete**; undo and redo with **Ctrl+Z / Ctrl+Y**.
- While playing, a newly picked pattern starts on the next bar (ON BAR), or when the playing one ends (**E** toggles which).
- **Song mode** plays a list of patterns: **Shift+B** adds the pattern shown, **Alt+B** removes the last one, and **B** (or SONG) turns song mode on.
- **REC** (**Ctrl+R**) records hits: keys 1–8 play drum tracks 1–8 into the nearest step.
- **M / S** mute or solo the cursor's track.

## Synths

**Tab** switches to the synth view, a piano roll for 4 synth tracks (**1–4** picks one). There are three synth engines: subtractive (with a supersaw mode), FM and sub-bass. Each has presets; **Shift+Left / Shift+Right** changes the track's sound.

- Click to draw a note, and drag on to make it longer. Drag a note to move it, drag its right edge to resize it, and right-click to delete it. With the keys: arrows move the cursor, Enter adds or removes a note, Alt+Left / Right make it shorter or longer, and Ctrl+arrows move it.
- **C** picks a chord stamp (note, maj, min, 7, maj7, min7, sus2, sus4), so one click draws the chord.
- **K** sets the scale; **Shift+K** (SNAP TO SCALE) keeps notes in it.
- **G** sets the snap (1/4 … 1/32, then triplets), and **Q** (QUANTIZE) moves the notes onto it.
- **A** turns on the arpeggiator (ARP). **Shift+A** changes its rate, **Alt+A** its mode, **Ctrl+A** its octaves.

## Taking it further

- **EXPORT** (**Ctrl+E**): the pattern or the song as a WAV file, as a sampler loop, or straight into the library as a track (it is then analyzed like any other).
- **Drum Swap**: in a deck's Drum Swap pad mode, a pattern can replace the track's drums in time (right-click a pad).
- **Code Beat** plays on the same clock: the two can play together.
