# Code Beat: a tutorial

The Code deck plays music you write as short lines of code, and you change it while it plays. It sits on its own mixer channel, **CODE**, and is locked to the master tempo, so it plays in time with the decks. You can crossfade it against a track like any other channel.

Press **Ctrl+Tab** until the CODE panel shows. Type in the editor, then press **Ctrl+Enter**: the new code takes over at the start of the next cycle, so a change never lands off the beat. A *cycle* is one bar (four beats) unless you change it.

| Key | |
| --- | --- |
| Ctrl+Enter | Play the code (from the next cycle) |
| Ctrl+Shift+Enter | Play it now |
| Ctrl+. | Hush: silence |
| Ctrl+Space | Complete a name (inside a string: a sound) |
| Ctrl+` | The console (errors and `print`) |
| Ctrl+PageUp / PageDown | The previous / next buffer (tab) |

Hover over a name for its help. **EXAMPLES** opens 15 starter patterns in new tabs, and **RENDER** makes a WAV file or a sampler loop of what you wrote. Each example below can be pasted and played as it is.

## 1. A sound

```js
s("bd")
```

`s` picks the sound and the string says when it plays. One word fills the whole cycle: a kick on beat 1 of every bar.

The built-in drums are `bd` (kick), `sd` (snare), `cp` (clap), `hh` (closed hat), `oh` (open hat), `lt` / `mt` / `ht` (toms), `rim`, `cb` (cowbell) and `sh` (shaker). The synths are `sine`, `saw`, `square`, `tri`, `supersaw`, `subbass` and `fm`. A folder of WAVs in `Documents\Devil-DJ\Samples` is a sound too: `s("myfolder:2")` plays its third file (counting from 0).

## 2. Rhythm: mini-notation

The string is *mini-notation*. Its words share the cycle equally:

```js
s("bd sd bd sd")
```

| Write | Means |
| --- | --- |
| `bd*4` | four kicks in the time of one |
| `~` | a rest |
| `[hh hh]` | two hats in the time of one step |
| `<sd cp>` | a snare this cycle, a clap the next, ... |
| `bd, hh*8` | two rhythms at once |
| `bd(3,8)` | 3 hits spread over 8 steps (a Euclidean rhythm) |
| `hh?` | plays half the time |
| `sd:2` | the third variant of a sound |

```js
s("bd*4, ~ cp ~ cp, [~ hh]*4")
```

That is four on the floor: kicks on every beat, claps on 2 and 4, hats on the off-beats.

## 3. Layers with stack

`stack` plays several patterns together, and each can be shaped on its own:

```js
stack(
  s("bd*4"),
  s("~ cp ~ cp").room(0.2),
  s("[~ oh]*4").cut(1).gain(0.6),
  s("hh*16").gain(0.4)
)
```

The chained functions set things per event:

| Function | Sets |
| --- | --- |
| `.gain()` | loudness |
| `.pan()` | left to right, 0 to 1 |
| `.speed()` | a sample's rate |
| `.lpf()` / `.hpf()` | filters |
| `.room()` | reverb send |
| `.delay()` | echo send |
| `.crush()` | bit-crush |
| `.cut(1)` | sounds in group 1 stop each other |

Each value can itself be a pattern: `.gain("1 0.5")`.

## 4. Notes, scales and chords

```js
note("c3 e3 g3 c4").s("saw").lpf(1200)
```

`note` takes note names or MIDI numbers. In a scale, `n` gives degrees instead, so every number fits the key:

```js
n("0 ~ 0 3 ~ 5 3 ~").scale("A2:minor").s("subbass").legato(0.8)
```

A comma inside brackets makes a chord, and `< >` changes the chord each cycle:

```js
note("<[e3,g3,b3] [c3,e3,g3]>").s("saw").lpf(1100).room(0.3).gain(0.5)
```

## 5. Movement: signals

`sine`, `saw`, `tri`, `square`, `rand` and `perlin` are smooth values that change over the cycle. Use `.range(low, high)` to scale them:

```js
note("c2*8").s("saw").lpf(sine.slow(4).range(300, 3000)).resonance(0.5)
```

The filter opens and closes over four bars: an acid line.

## 6. Change over time

```js
stack(
  s("bd*4").every(4, (x) => x.ply(2)),
  s("~ sd ~ sd").every(4, (x) => x.fast(2)),
  s("hh*8").sometimes((x) => x.gain(0.4))
)
```

| Function | Does |
| --- | --- |
| `.every(4, f)` | changes every fourth cycle |
| `.fast(2)` / `.slow(2)` | twice as fast / half speed |
| `.ply(2)` | each hit twice |
| `.rev()` | backwards |
| `.off(0.125, f)` | a changed copy, a little later, on top |
| `.sometimes(f)` / `.degradeBy(0.3)` | changes or drops events at random |

The random choices are seeded, so they repeat the same way each time.

## 7. Named parts, live

`play` with a name gives each part a slot you can switch off and on while it plays:

```js
play("drums", s("bd*4, ~ cp, hh*8"))
play("bass", n("0 0 3 5").scale("E1:minor").s("subbass"))
```

Then evaluate `mute("bass")`, and later `unmute("bass")`. The drums keep going throughout. `hush()` (or **Ctrl+.**) stops everything.

## 8. Follow the DJ

The Code deck can read the decks: `deckA` to `deckD` (`.bpm`, `.key`, `.beat`, `.bar`, `.phrase`, `.playing`) and `master` (`.bpm`, `.beat`):

```js
s("bd*4, ~ cp, hh*8")
  .fast(deckA.playing ? 1 : 0.5)
  .every(4, (x) => x.ply(2))
```

This plays half-time if deck A is stopped when you press Ctrl+Enter, and full time if it is playing. The decks are read at that moment: press Ctrl+Enter again after deck A starts.

## 9. Into the mix

- The CODE channel has a fader, EQ and CUE in the mixer: bring it in like a deck, or cue it in the headphones first.
- FX1 / FX2 can target it: press Shift+F5 / Shift+F7 to cycle the target.
- `setcpb(3)` gives a cycle of 3 beats. `setbpm(126)` asks for a tempo, but only when the Code deck leads the clock (no deck playing).
- RENDER puts what you wrote into a WAV file or a sampler pad, to play from the decks' pads.

## Errors

A mistake doesn't stop the music: the last good code keeps playing, and the editor marks the error with a message. In mini-notation the exact character is underlined.
