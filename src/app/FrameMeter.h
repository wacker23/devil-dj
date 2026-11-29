#pragma once

// P8-03: UI frame timing - the interval between display-rate (VBlank) callbacks on the message thread. Painting and
// everything else the message thread does happen between them, so a long interval is a frame the screen missed.
// frame() at each VBlank; take() returns the stats since the last take() and starts again. At most the last 8,192
// intervals are kept (over two minutes at 60 Hz). Message thread.

#include <algorithm>
#include <array>
#include <cstddef>

namespace devildj::app
{

class FrameMeter
{
public:
    struct Stats
    {
        int frames = 0;
        double meanMs = 0.0, p99Ms = 0.0, maxMs = 0.0;
        int slow = 0; // intervals over 1.9 x the median: at least one frame missed
    };

    void frame(double nowMs) noexcept
    {
        if (last >= 0.0)
        {
            ring[head] = nowMs - last;
            head = (head + 1) % kSize;
            count = std::min(count + 1, kSize);
        }
        last = nowMs;
    }

    Stats take()
    {
        Stats s;
        if (count == 0)
            return s;
        std::array<double, kSize> sorted{};
        double sum = 0.0;
        for (std::size_t i = 0; i < count; ++i)
        {
            sorted[i] = ring[i];
            sum += ring[i];
        }
        std::sort(sorted.begin(), sorted.begin() + static_cast<std::ptrdiff_t>(count));
        s.frames = static_cast<int>(count);
        s.meanMs = sum / static_cast<double>(count);
        s.p99Ms = sorted[std::min(count - 1, static_cast<std::size_t>(0.99 * static_cast<double>(count)))];
        s.maxMs = sorted[count - 1];
        const double median = sorted[count / 2];
        s.slow = static_cast<int>(std::count_if(sorted.begin(), sorted.begin() + static_cast<std::ptrdiff_t>(count),
                                                [median](double v) { return v > 1.9 * median; }));
        count = head = 0;
        return s;
    }

private:
    static constexpr std::size_t kSize = 8192;
    std::array<double, kSize> ring{};
    std::size_t head = 0, count = 0;
    double last = -1.0;
};

} // namespace devildj::app
