#include "matcher/SmartSort.h"

#include <algorithm>
#include <cctype>
#include <array>
#include <numeric>
#include <random>
#include <thread>
#include <utility>

namespace devildj::matcher
{

namespace
{
using Clock = std::chrono::steady_clock;

struct Point
{
    double x, y;
};

std::vector<Point> points(const EnergyArc& arc)
{
    switch (arc.shape)
    {
        case EnergyArc::Shape::None: return {{0.0, 0.5}, {1.0, 0.5}};
        case EnergyArc::Shape::WarmUp: return {{0.0, 0.3}, {1.0, 0.6}};
        case EnergyArc::Shape::Peak: return {{0.0, 0.7}, {0.25, 0.85}, {1.0, 0.85}};
        case EnergyArc::Shape::Wave: return {{0.0, 0.45}, {0.25, 0.8}, {0.5, 0.5}, {0.75, 0.85}, {1.0, 0.5}};
        case EnergyArc::Shape::CoolDown: return {{0.0, 0.8}, {1.0, 0.4}};
        case EnergyArc::Shape::Custom:
        {
            std::vector<Point> p;
            const auto n = static_cast<int>(arc.custom.size());
            for (int i = 0; i < n; ++i)
                p.push_back({n > 1 ? static_cast<double>(i) / (n - 1) : 0.0, std::clamp(arc.custom[static_cast<std::size_t>(i)], 0.0, 1.0)});
            if (p.empty())
                p = {{0.0, 0.5}, {1.0, 0.5}};
            if (p.size() == 1)
                p.push_back({1.0, p[0].y});
            return p;
        }
    }
    return {{0.0, 0.5}, {1.0, 0.5}};
}

std::string lower(std::string s)
{
    for (auto& c : s)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// The terms of J that a stretch [lo, hi) of the order touches: the edges into, inside and out of it, the arc at
// its positions, and the artist pairs within 3 with an end inside it. `at(k)` is the track at position k.
class Evaluator
{
public:
    Evaluator(const SortProblem& p, const SortOptions& o)
        : problem(p)
        , options(o)
        , n(p.size())
    {
        const bool arc = o.arc.shape != EnergyArc::Shape::None;
        cost.assign(static_cast<std::size_t>(n) * static_cast<std::size_t>(n), 0.0);
        for (int k = 0; k < n && arc; ++k)
        {
            const double target = o.arc.at(n > 1 ? static_cast<double>(k) / (n - 1) : 0.0);
            for (int t = 0; t < n; ++t)
                if (const auto& e = p.energy[static_cast<std::size_t>(t)])
                    cost[static_cast<std::size_t>(t) * static_cast<std::size_t>(n) + static_cast<std::size_t>(k)] =
                        o.beta * (*e - target) * (*e - target);
        }
    }

    double arcCost(int track, int position) const noexcept
    {
        return cost[static_cast<std::size_t>(track) * static_cast<std::size_t>(n) + static_cast<std::size_t>(position)];
    }
    bool sameArtist(int a, int b) const noexcept
    {
        const auto& x = problem.artist[static_cast<std::size_t>(a)];
        return !x.empty() && x == problem.artist[static_cast<std::size_t>(b)];
    }

    template <typename At>
    double partial(const At& at, int lo, int hi) const
    {
        double v = 0.0;
        for (int k = std::max(lo - 1, 0); k <= hi - 1 && k + 1 < n; ++k)
            v += problem.s(at(k), at(k + 1));
        for (int k = lo; k < hi; ++k)
            v -= arcCost(at(k), k);
        for (int a = std::max(lo - 3, 0); a < hi; ++a)
            for (int b = std::max(a + 1, lo); b <= a + 3 && b < n; ++b)
                if (sameArtist(at(a), at(b)))
                    v -= options.gamma;
        return v;
    }

private:
    const SortProblem& problem;
    const SortOptions& options;
    int n;
    std::vector<double> cost; // track x position
};

struct State
{
    std::vector<int> seq;
    std::vector<std::uint8_t> used;
    double value = 0.0;
};

std::vector<int> beamSearch(const SortProblem& p, const SortOptions& o, const Evaluator& eval)
{
    const int n = p.size();
    const int width = std::max(1, o.beamWidth);
    std::vector<State> beam(1);
    beam[0].used.assign(static_cast<std::size_t>(n), 0);
    if (o.keepFirst && n > 0)
    {
        beam[0].seq.push_back(0);
        beam[0].used[0] = 1;
        beam[0].value = -eval.arcCost(0, 0);
    }
    struct Step
    {
        double value;
        int state, track;
    };
    std::vector<Step> steps;
    for (int m = static_cast<int>(beam[0].seq.size()); m < n; ++m)
    {
        steps.clear();
        for (int si = 0; si < static_cast<int>(beam.size()); ++si)
        {
            const auto& st = beam[static_cast<std::size_t>(si)];
            for (int j = 0; j < n; ++j)
            {
                if (st.used[static_cast<std::size_t>(j)] != 0)
                    continue;
                double v = st.value - eval.arcCost(j, m);
                if (m > 0)
                    v += p.s(st.seq.back(), j);
                for (int back = 1; back <= 3 && back <= m; ++back)
                    if (eval.sameArtist(st.seq[static_cast<std::size_t>(m - back)], j))
                        v -= o.gamma;
                steps.push_back({v, si, j});
            }
        }
        const auto better = [](const Step& a, const Step& b)
        { return a.value != b.value ? a.value > b.value : a.state != b.state ? a.state < b.state : a.track < b.track; };
        const auto keep = std::min<std::size_t>(static_cast<std::size_t>(width), steps.size());
        std::partial_sort(steps.begin(), steps.begin() + static_cast<std::ptrdiff_t>(keep), steps.end(), better);
        std::vector<State> next;
        next.reserve(keep);
        for (std::size_t k = 0; k < keep; ++k)
        {
            State st = beam[static_cast<std::size_t>(steps[k].state)];
            st.seq.push_back(steps[k].track);
            st.used[static_cast<std::size_t>(steps[k].track)] = 1;
            st.value = steps[k].value;
            next.push_back(std::move(st));
        }
        beam = std::move(next);
    }
    return beam.empty() ? std::vector<int>{} : beam.front().seq;
}

// First-improvement passes of or-opt (blocks of 1-3) and swaps. Returns the passes run; `timedOut` when cut short.
int localSearch(std::vector<int>& seq, const SortOptions& o, const Evaluator& eval, Clock::time_point deadline,
                bool& timedOut)
{
    const int n = static_cast<int>(seq.size());
    const int first = o.keepFirst ? 1 : 0;
    std::vector<int> buffer(static_cast<std::size_t>(n));
    int lo = 0, hi = 0;
    const auto current = [&](int k) { return seq[static_cast<std::size_t>(k)]; };
    const auto moved = [&](int k) { return k >= lo && k < hi ? buffer[static_cast<std::size_t>(k - lo)] : seq[static_cast<std::size_t>(k)]; };
    long long tries = 0;
    const auto outOfTime = [&]
    {
        if ((++tries & 1023) != 0)
            return false;
        timedOut = Clock::now() >= deadline;
        return timedOut;
    };
    // Try the stretch [lo, hi) rearranged as `buffer`; keep it if J goes up.
    const auto attempt = [&]
    {
        const double delta = eval.partial(moved, lo, hi) - eval.partial(current, lo, hi);
        if (delta <= 1e-12)
            return false;
        std::copy(buffer.begin(), buffer.begin() + (hi - lo), seq.begin() + lo);
        return true;
    };
    int passes = 0;
    for (bool improved = true; improved && !timedOut;)
    {
        improved = false;
        ++passes;
        for (int len = 1; len <= 3 && !timedOut; ++len)
            for (int i = first; i + len <= n && !timedOut; ++i)
                for (int p = first; p + len <= n && !timedOut; ++p)
                {
                    if (p == i || outOfTime())
                        continue;
                    lo = std::min(i, p);
                    hi = std::max(i, p) + len;
                    auto out = buffer.begin();
                    if (p < i)
                    {
                        out = std::copy(seq.begin() + i, seq.begin() + i + len, out);
                        std::copy(seq.begin() + p, seq.begin() + i, out);
                    }
                    else
                    {
                        out = std::copy(seq.begin() + i + len, seq.begin() + p + len, out);
                        std::copy(seq.begin() + i, seq.begin() + i + len, out);
                    }
                    improved = attempt() || improved;
                }
        for (int i = first; i < n && !timedOut; ++i)
            for (int j = i + 1; j < n && !timedOut; ++j)
                for (const bool reverse : {false, true}) // a swap, or the stretch i..j reversed
                {
                    if ((reverse && j - i < 2) || outOfTime())
                        continue;
                    lo = i;
                    hi = j + 1;
                    std::copy(seq.begin() + i, seq.begin() + j + 1, buffer.begin());
                    if (reverse)
                        std::reverse(buffer.begin(), buffer.begin() + (j - i + 1));
                    else
                        std::swap(buffer[0], buffer[static_cast<std::size_t>(j - i)]);
                    improved = attempt() || improved;
                }
    }
    return passes;
}

SortResult finish(const SortProblem& p, const SortOptions& o, std::vector<int> order)
{
    SortResult r;
    r.order = std::move(order);
    r.objective = objective(p, r.order, o);
    for (std::size_t k = 0; k + 1 < r.order.size(); ++k)
        r.transitions.push_back(p.s(r.order[k], r.order[k + 1]));
    return r;
}
} // namespace

EnergyArc EnergyArc::preset(Shape shape)
{
    EnergyArc a;
    a.shape = shape;
    if (shape == Shape::Custom)
        a.custom = EnergyArc::preset(Shape::WarmUp).sampled(kCustomPoints);
    return a;
}

const char* EnergyArc::name(Shape shape) noexcept
{
    switch (shape)
    {
        case Shape::None: return "No energy plan (transitions only)";
        case Shape::WarmUp: return "Warm-up ramp";
        case Shape::Peak: return "Peak plateau";
        case Shape::Wave: return "Wave (two peaks)";
        case Shape::CoolDown: return "Cool-down";
        case Shape::Custom: return "Custom (drag the curve)";
    }
    return "";
}

double EnergyArc::at(double x) const noexcept
{
    const auto p = points(*this);
    x = std::clamp(x, 0.0, 1.0);
    for (std::size_t i = 1; i < p.size(); ++i)
        if (x <= p[i].x)
        {
            const double span = p[i].x - p[i - 1].x;
            const double t = span > 0.0 ? (x - p[i - 1].x) / span : 1.0;
            return p[i - 1].y + t * (p[i].y - p[i - 1].y);
        }
    return p.back().y;
}

std::vector<double> EnergyArc::sampled(int count) const
{
    std::vector<double> out;
    for (int i = 0; i < count; ++i)
        out.push_back(at(count > 1 ? static_cast<double>(i) / (count - 1) : 0.0));
    return out;
}

SortProblem buildProblem(const std::vector<TrackInfo>& tracks, const Weights& weights, const HarmonicTable& harmonic)
{
    SortProblem p;
    const auto n = tracks.size();
    for (const auto& t : tracks)
    {
        p.energy.push_back(t.energy);
        p.artist.push_back(lower(t.artist));
    }
    p.score.assign(n * n, 0.0);
    Weights w = weights;
    w[FeatureId::Energy] = 0.0; // the arc is the energy plan
    const auto [c10, c90] = soundPercentiles(tracks);
    const auto row = [&](std::size_t i)
    {
        Context c;
        c.a = tracks[i];
        c.aInOutro = true; // A's mix-out into B's mix-in
        c.aBpmNow = tracks[i].bpm;
        c.intent = Intent::Hold;
        c.c10 = c10;
        c.c90 = c90;
        c.harmonic = harmonic;
        for (std::size_t j = 0; j < n; ++j)
            if (j != i)
            {
                p.score[i * n + j] = score(c, tracks[j], w).score; // penalties already taken off
            }
    };
    const auto threads = std::clamp<std::size_t>(std::thread::hardware_concurrency(), 1, 8);
    if (n < 64 || threads == 1)
        for (std::size_t i = 0; i < n; ++i)
            row(i);
    else
    {
        std::vector<std::thread> pool;
        for (std::size_t t = 0; t < threads; ++t)
            pool.emplace_back(
                [&, t]
                {
                    for (std::size_t i = t; i < n; i += threads)
                        row(i);
                });
        for (auto& th : pool)
            th.join();
    }
    return p;
}

double objective(const SortProblem& p, const std::vector<int>& order, const SortOptions& o)
{
    const Evaluator eval(p, o);
    return eval.partial([&](int k) { return order[static_cast<std::size_t>(k)]; }, 0, static_cast<int>(order.size()));
}

SortResult smartSort(const SortProblem& p, const SortOptions& o, Clock::time_point started)
{
    const Evaluator eval(p, o);
    const auto deadline = started + o.budget;
    const auto value = [&](const std::vector<int>& seq)
    { return eval.partial([&](int k) { return seq[static_cast<std::size_t>(k)]; }, 0, static_cast<int>(seq.size())); };
    auto best = beamSearch(p, o, eval);
    bool timedOut = false;
    int passes = localSearch(best, o, eval, deadline, timedOut);
    double bestValue = value(best);
    // Iterated local search: a double-bridge kick (A B C D -> A C B D) from the best order, local search again, kept
    // if better - until the budget is spent or a while without a better order. Seeded: the same input, the same kicks.
    const int n = static_cast<int>(best.size());
    const int first = o.keepFirst ? 1 : 0;
    std::mt19937 random(0x5eed);
    for (int stale = 0; !timedOut && n - first >= 4 && stale < std::max(100, 10 * n); ++stale)
    {
        auto seq = best;
        if (stale % 2 == 0) // double bridge
        {
            std::array<int, 3> cut{};
            for (auto& c : cut)
                c = first + static_cast<int>(random() % static_cast<unsigned>(n - first + 1));
            std::sort(cut.begin(), cut.end());
            if (cut[0] == cut[1] || cut[1] == cut[2])
                continue;
            std::rotate(seq.begin() + cut[0], seq.begin() + cut[1], seq.begin() + cut[2]);
        }
        else // a short stretch shuffled
        {
            const int len = std::min(n - first, 3 + static_cast<int>(random() % 4u));
            const int at = first + static_cast<int>(random() % static_cast<unsigned>(n - first - len + 1));
            std::shuffle(seq.begin() + at, seq.begin() + at + len, random);
        }
        passes += localSearch(seq, o, eval, deadline, timedOut);
        if (const double v = value(seq); v > bestValue + 1e-12)
        {
            best = std::move(seq);
            bestValue = v;
            stale = -1;
        }
    }
    auto r = finish(p, o, std::move(best));
    r.passes = passes;
    r.timedOut = timedOut;
    return r;
}

SortResult bruteForce(const SortProblem& p, const SortOptions& o)
{
    std::vector<int> order(static_cast<std::size_t>(p.size()));
    std::iota(order.begin(), order.end(), 0);
    auto best = order;
    double bestValue = -1e300;
    const auto from = order.begin() + (o.keepFirst && !order.empty() ? 1 : 0);
    do
    {
        if (const double v = objective(p, order, o); v > bestValue)
        {
            bestValue = v;
            best = order;
        }
    } while (std::next_permutation(from, order.end()));
    return finish(p, o, best);
}

std::vector<int> weakestTransitions(const SortResult& r, int count)
{
    std::vector<int> idx(r.transitions.size());
    std::iota(idx.begin(), idx.end(), 0);
    std::stable_sort(idx.begin(), idx.end(), [&](int a, int b)
                     { return r.transitions[static_cast<std::size_t>(a)] < r.transitions[static_cast<std::size_t>(b)]; });
    idx.resize(std::min(idx.size(), static_cast<std::size_t>(std::max(0, count))));
    return idx;
}

} // namespace devildj::matcher
