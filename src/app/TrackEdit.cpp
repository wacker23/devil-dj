#include "TrackEdit.h"

#include <algorithm>
#include <cmath>

namespace devildj::app
{

namespace
{
// Empty pieces dropped, neighbours that are contiguous in the source joined.
TrackEdit normalized(EditPieces pieces)
{
    TrackEdit out;
    for (const auto& p : pieces)
    {
        if (p.end <= p.start)
            continue;
        if (!out.pieces.empty() && out.pieces.back().end == p.start)
            out.pieces.back().end = p.end;
        else
            out.pieces.push_back(p);
    }
    return out;
}

void append(EditPieces& to, const EditPieces& from)
{
    to.insert(to.end(), from.begin(), from.end());
}

// The output positions of the source downbeats inside the pieces (no piece starts, no end).
std::vector<long long> outputDownbeats(const TrackEdit& edit, const util::Beatgrid& grid)
{
    std::vector<long long> out;
    long long offset = 0;
    for (const auto& p : edit.pieces)
    {
        for (const long long d : downbeats(grid, p.start, p.end))
            out.push_back(offset + (d - p.start));
        offset += p.length();
    }
    return out;
}
} // namespace

TrackEdit TrackEdit::whole(long long sourceLength)
{
    TrackEdit e;
    if (sourceLength > 0)
        e.pieces.push_back({0, sourceLength});
    return e;
}

long long TrackEdit::length() const noexcept
{
    long long n = 0;
    for (const auto& p : pieces)
        n += p.length();
    return n;
}

long long TrackEdit::pieceStart(int index) const noexcept
{
    long long n = 0;
    for (int i = 0; i < index && i < static_cast<int>(pieces.size()); ++i)
        n += pieces[static_cast<std::size_t>(i)].length();
    return n;
}

long long TrackEdit::sourceAt(long long out) const noexcept
{
    if (out < 0)
        return -1;
    for (const auto& p : pieces)
    {
        if (out < p.length())
            return p.start + out;
        out -= p.length();
    }
    return -1;
}

EditPieces extract(const TrackEdit& edit, long long from, long long to)
{
    EditPieces out;
    long long offset = 0;
    for (const auto& p : edit.pieces)
    {
        const long long a = std::max(from, offset), b = std::min(to, offset + p.length());
        if (b > a)
            out.push_back({p.start + (a - offset), p.start + (b - offset)});
        offset += p.length();
    }
    return out;
}

TrackEdit erased(TrackEdit edit, long long from, long long to)
{
    const long long n = edit.length();
    from = std::clamp(from, 0LL, n);
    to = std::clamp(to, from, n);
    auto pieces = extract(edit, 0, from);
    append(pieces, extract(edit, to, n));
    return normalized(std::move(pieces));
}

TrackEdit inserted(TrackEdit edit, long long at, const EditPieces& add)
{
    const long long n = edit.length();
    at = std::clamp(at, 0LL, n);
    auto pieces = extract(edit, 0, at);
    append(pieces, add);
    append(pieces, extract(edit, at, n));
    return normalized(std::move(pieces));
}

std::vector<long long> downbeats(const util::Beatgrid& grid, long long start, long long end)
{
    std::vector<long long> out;
    if (grid.empty() || grid.firstBpm() <= 0.0 || end <= start)
        return out;
    auto beat = static_cast<long long>(std::floor(grid.beatAt(static_cast<double>(start)))) - 1;
    for (;; ++beat)
    {
        const auto at = std::llround(grid.sampleAt(static_cast<double>(beat)));
        if (at >= end)
            break;
        if (at >= start && grid.barBeatOf(beat) == 1)
            out.push_back(at);
    }
    return out;
}

std::vector<long long> barLines(const TrackEdit& edit, const util::Beatgrid& grid)
{
    auto lines = outputDownbeats(edit, grid);
    for (int i = 0; i < static_cast<int>(edit.pieces.size()); ++i)
        lines.push_back(edit.pieceStart(i));
    lines.push_back(edit.length());
    std::sort(lines.begin(), lines.end());
    lines.erase(std::unique(lines.begin(), lines.end()), lines.end());
    return lines;
}

long long snapToBar(const std::vector<long long>& lines, long long out)
{
    if (lines.empty())
        return out;
    const auto it = std::lower_bound(lines.begin(), lines.end(), out);
    if (it == lines.begin())
        return *it;
    if (it == lines.end())
        return lines.back();
    return (out - *(it - 1) <= *it - out) ? *(it - 1) : *it;
}

TrackEdit extendIntro(TrackEdit edit, const util::Beatgrid& grid, int bars)
{
    const auto d = outputDownbeats(edit, grid);
    if (bars <= 0 || static_cast<int>(d.size()) <= bars)
        return edit;
    const auto a = d.front(), b = d[static_cast<std::size_t>(bars)];
    const auto piece = extract(edit, a, b);
    return inserted(std::move(edit), b, piece);
}

TrackEdit extendOutro(TrackEdit edit, const util::Beatgrid& grid, int bars)
{
    const auto d = outputDownbeats(edit, grid);
    if (bars <= 0 || static_cast<int>(d.size()) <= bars)
        return edit;
    const auto b = d.back(), a = d[d.size() - 1 - static_cast<std::size_t>(bars)];
    const auto piece = extract(edit, a, b);
    return inserted(std::move(edit), b, piece);
}

EditPieces paletteSections(const library::StoredPhrases& phrases, const util::Beatgrid& grid, double rate,
                           long long sourceLength)
{
    EditPieces out;
    const auto bars = downbeats(grid, 0, sourceLength);
    if (bars.size() < 2 || rate <= 0.0)
        return out;
    std::vector<long long> starts;
    if (!phrases.phrases.empty())
    {
        for (const auto& p : phrases.phrases)
            starts.push_back(snapToBar(bars, std::llround(p.startSeconds * rate)));
    }
    else
        for (std::size_t i = 0; i < bars.size(); i += 8)
            starts.push_back(bars[i]);
    starts.push_back(bars.back());
    std::sort(starts.begin(), starts.end());
    starts.erase(std::unique(starts.begin(), starts.end()), starts.end());
    for (std::size_t i = 0; i + 1 < starts.size(); ++i)
        out.push_back({starts[i], starts[i + 1]});
    return out;
}

std::unique_ptr<engine::TrackBuffer> renderEdit(const engine::TrackBuffer& source, const TrackEdit& edit, int fadeSamples)
{
    const long long length = edit.length();
    const long long sourceLength = source.numSamples();
    if (length <= 0 || source.audio.getNumChannels() == 0)
        return nullptr;
    auto out = std::make_unique<engine::TrackBuffer>();
    out->sampleRate = source.sampleRate;
    out->sourceSampleRate = source.sampleRate;
    out->sourceChannels = 2;
    out->sourceLengthSamples = length;
    out->title = source.title.isNotEmpty() ? source.title + " (edit)" : juce::String();
    out->artist = source.artist;
    out->audio.setSize(2, static_cast<int>(length));
    const int channels = source.audio.getNumChannels();
    const int fade = std::max(0, fadeSamples);
    for (int c = 0; c < 2; ++c)
    {
        const float* src = source.audio.getReadPointer(channels > 1 ? c : 0);
        float* dst = out->audio.getWritePointer(c);
        long long offset = 0;
        const EditPiece* previous = nullptr;
        for (const auto& p : edit.pieces)
        {
            const auto start = std::clamp(p.start, 0LL, sourceLength), end = std::clamp(p.end, start, sourceLength);
            std::copy(src + start, src + end, dst + offset);
            std::fill(dst + offset + (end - start), dst + offset + p.length(), 0.0f); // past the source: silence
            const bool cut = previous == nullptr ? p.start != 0 : previous->end != p.start;
            for (long long k = 0; cut && k < std::min<long long>(fade, p.length()); ++k)
            {
                const auto in = static_cast<float>(static_cast<double>(k + 1) / (fade + 1.0));
                const long long old = previous != nullptr ? previous->end + k : -1;
                const float tail = old >= 0 && old < sourceLength ? src[old] : 0.0f;
                dst[offset + k] = dst[offset + k] * in + tail * (1.0f - in);
            }
            offset += p.length();
            previous = &p;
        }
        if (previous != nullptr && previous->end != sourceLength)
            for (long long k = 0; k < std::min<long long>(fade, length); ++k)
                dst[length - 1 - k] *= static_cast<float>(static_cast<double>(k + 1) / (fade + 1.0));
    }
    return out;
}

} // namespace devildj::app
