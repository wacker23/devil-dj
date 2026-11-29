#pragma once

// Edit mode (P7-04): one track re-arranged on its beatgrid - phrases cut, copied, pasted, deleted, the intro or
// outro made longer - then rendered to a new file for the library.
//
// An edit is a list of pieces of the source, each a range of its samples. The output plays them one after another.
// Every edit works on output positions; the UI snaps them to the output's bar lines (where a source downbeat
// lands), so a cut is always on a downbeat of the grid, rounded to the nearest sample. Pure functions of plain
// values, so they can be tested without the UI; message thread (or a worker for the render).

#include "engine/TrackBuffer.h"
#include "library/PhraseRepository.h"
#include "util/Beatgrid.h"

#include <memory>
#include <vector>

namespace devildj::app
{

struct EditPiece
{
    long long start = 0, end = 0; // source samples [start, end)
    long long length() const noexcept { return end - start; }
    friend bool operator==(const EditPiece&, const EditPiece&) = default;
};

using EditPieces = std::vector<EditPiece>;

struct TrackEdit
{
    EditPieces pieces;

    static TrackEdit whole(long long sourceLength);
    long long length() const noexcept;
    // Where piece `index` starts in the output.
    long long pieceStart(int index) const noexcept;
    // The source sample that plays at output position `out` (-1 past the end).
    long long sourceAt(long long out) const noexcept;
    friend bool operator==(const TrackEdit&, const TrackEdit&) = default;
};

// The pieces that play over output [from, to) (cut to that range).
EditPieces extract(const TrackEdit& edit, long long from, long long to);
// Output [from, to) gone; the pieces either side join (one piece again when they are contiguous in the source).
TrackEdit erased(TrackEdit edit, long long from, long long to);
// `pieces` played from output position `at` on (what was there moves later).
TrackEdit inserted(TrackEdit edit, long long at, const EditPieces& pieces);

// The source's downbeats in [start, end), rounded to samples.
std::vector<long long> downbeats(const util::Beatgrid& grid, long long start, long long end);
// The output's bar lines: every source downbeat inside a piece, every piece start, and the end; sorted.
std::vector<long long> barLines(const TrackEdit& edit, const util::Beatgrid& grid);
// The bar line nearest `out`.
long long snapToBar(const std::vector<long long>& lines, long long out);

// The first `bars` bars from the output's first downbeat played twice; the same for the last `bars` complete bars.
// Nothing changes when the edit doesn't have that many bars.
TrackEdit extendIntro(TrackEdit edit, const util::Beatgrid& grid, int bars);
TrackEdit extendOutro(TrackEdit edit, const util::Beatgrid& grid, int bars);

// The palette: the track's phrases as source ranges, from the downbeat nearest each start to the next one's (the
// last: to the last downbeat before `sourceLength`). Without phrases, every 8 bars from the first downbeat.
EditPieces paletteSections(const library::StoredPhrases& phrases, const util::Beatgrid& grid, double rate,
                           long long sourceLength);

// The edit as audio, at the source's rate. A join between pieces that aren't contiguous in the source gets a short
// crossfade *after* the cut (the new piece starts exactly at the cut and is at full level `fadeSamples` later; the
// old one plays on underneath, fading out), so a cut doesn't click and doesn't move; contiguous joins and
// everything outside the fades are the source bit for bit. The end gets a fade-out of the same length when it isn't
// the source's own end. nullptr for an empty edit.
std::unique_ptr<engine::TrackBuffer> renderEdit(const engine::TrackBuffer& source, const TrackEdit& edit,
                                                int fadeSamples = 64);

} // namespace devildj::app
