# Everything else

A tour of the rest of Devil-DJ. Each feature is a key or a right-click away. The keys are in [Keys](02-keys.md) and on the Ctrl + / map.

## On the decks

- **Hot cues** (8 per bank, banks A–H and I–P) and **memory cues / loops**. MEM on the deck lists them; **Ctrl+Z / Ctrl+M** stores one.
- **Loops**:
  - an auto loop (V, /) of 1/64 to 512 beats;
  - manual loop in / out;
  - reloop;
  - Beat Loop pads;
  - on the loop menu: saving a loop as a memory loop, exporting it as a WAV, or capturing it to the sampler.
- **Beat jump** by the jump size, or 5 ms fine jumps.
- **Slip**: loops, held cues, scratches and reverse play over the track, and the playhead comes back to where it would have been. **Reverse**, **brake** and **spin-back** are available too.
- **Key lock** keeps the key when the tempo changes. **Key Sync** moves a track to the master's key, and **Key Shift** changes it in semitones.
- **Sync and quantize**: SYNC matches tempo and phase to the master deck. Quantize puts cues, loops and jumps on the beat.
- **The beatgrid**: GRID on the deck sets the downbeat, nudges it, doubles or halves the BPM, taps the tempo, and locks the grid.
- **Phrases**: the waveform shows the track's phrases (8 / 16 / 32 bars) and their energy. Right-click it to move them or to set **MIX IN / MIX OUT** points, which Automix and auto-transitions use.
- **Smart cues**: an empty hot cue pad can suggest a cue (for example "? DROP"). Press the pad to take it, or Shift + pad to reject it; it learns which ones you take.
- **Edit mode**: right-click the waveform > Edit mode re-arranges a track on its bars:
  - cut, copy, paste and delete phrases;
  - make the intro or outro longer;
  - put a section back from the palette.

  RENDER TO LIBRARY makes it a new track; the original is never changed.
- **Stems**: right-click tracks > Separate stems, and the deck can then mute, solo or keep out of the FX each of drums, bass, other and vocals.
  - Stems need a separation model, which doesn't come with Devil-DJ. It goes in `Documents\Devil-DJ\Models`.
- **VOCAL fader**: the singer's level on its own control, under the deck's pads. With the model in place, a track is separated as soon as you load it; the fader says "separating n %" until then (about as long as the track lasts).
  - Drag the fader to set the vocal level; double-click is 100 %.
  - **FADE** (Alt+V on deck A, Alt+/ on deck B) fades the vocal out over the bars shown, in time with the track. Press it again to bring the vocal back to where it was; pressed during a fade, it turns round.
  - **BARS** sets the fade length: 1, 2, 4 or 8 bars (click: longer, right-click: shorter; Alt+Shift+V / Alt+Shift+/).
  - In Drum Swap pad mode, a deck's drums can be swapped for captured or Beat Maker drums, in time.

## Mixer and effects

- **Each channel** has trim, three-band EQ (or isolator, **Mixer > Isolator EQ**), a filter knob, a fader, CUE, a crossfader side and a Color FX knob. **Options > Auto Gain** sets the trims to a loudness target.
- **FX1 / FX2**: Beat FX on a deck, the master, the sampler, the Beat Maker or the Code deck. They include echo, ping-pong, reverb, spiral, flanger, phaser, filter LFO and bit-crush, timed to the beat.
- **Release FX**: echo out, brake, spin-back and a filter sweep to end a track. **Pad FX**: an effect per pad.
- **Auto-transition (T)**: a blend, a filter sweep or an echo out over 4–64 beats.
- **The transition editor (MIX panel)**: draw volume, EQ, filter and FX curves for the next transition, save them as presets, and play them with T.

## Sampler and recording

- **SAMPLER**: 4 banks of 8 slots that play in time, plus sequences recorded on them.
- **REC (F9)**: records the master, mic included, to a WAV file with a tracklist.

## Choosing and planning tracks

- **Next Track** (beside the browser) suggests what fits the playing track: tempo, key, energy, sound and groove, plus what you've played before. It explains why. **N** loads the top suggestion, and 👍 / 👎 (' / Shift+') teach it your taste.
- **Smart Sort**: right-click a playlist > Smart Sort orders it for good transitions along an energy plan (warm-up, peak, wave, cool-down, or your own curve). It saves the result as a new playlist.
- **Bridge**: right-click a track > Get me to this track finds 1–3 tracks that lead there from the one playing.
- **Automix (F10)**: plays a queue (the AUTOMIX tab) with transitions at the tracks' mix points.
- **Library**: playlists and folders, smart playlists from rules, tags, ratings and colours, the history of every set, and import / export of M3U8.

## More ways to play

- **4 decks**: Options > 4 decks.
- **Touch mode**: Options > Touch mode makes every control bigger.
- **MIDI Learn**: Options > MIDI Learn maps a controller.
- **Microphone**: Options > Microphone offers:
  - a MIC channel with EQ;
  - talkover, which lowers the music while you speak;
  - a feedback reducer, which notches a howl.
- **MIDI clock**: Options > MIDI clock sends the master tempo to a DAW or drum machine, with Start on a downbeat, or follows theirs.
- **Spotify**: Options > Spotify imports your playlists, matched to the files you have.
