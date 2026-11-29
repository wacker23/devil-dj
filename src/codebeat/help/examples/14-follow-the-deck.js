// Follow the DJ - half time while deck A is stopped, full time while it plays (read when you press Ctrl+Enter:
// evaluate again after deck A starts); a fill every fourth bar
s("bd*4, ~ cp, hh*8")
  .fast(deckA.playing ? 1 : 0.5)
  .every(4, (x) => x.ply(2))
