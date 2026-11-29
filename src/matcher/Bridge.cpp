#include "matcher/Bridge.h"

#include "library/Connection.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <thread>

namespace devildj::matcher
{

namespace
{
const std::vector<std::pair<std::int64_t, double>> kNone;

double edgeCost(double s) noexcept
{
    return -std::log(std::clamp(s, 1e-3, 1.0));
}
} // namespace

void NeighborGraph::add(std::int64_t from, std::int64_t to, double score)
{
    out[from].push_back({to, score});
    in[to].push_back({from, score});
    ++count;
}

void NeighborGraph::sort()
{
    const auto best = [](const auto& a, const auto& b) { return a.second != b.second ? a.second > b.second : a.first < b.first; };
    for (auto& [id, list] : out)
        std::sort(list.begin(), list.end(), best);
    for (auto& [id, list] : in)
        std::sort(list.begin(), list.end(), best);
}

const std::vector<std::pair<std::int64_t, double>>& NeighborGraph::next(std::int64_t track) const
{
    const auto it = out.find(track);
    return it != out.end() ? it->second : kNone;
}

const std::vector<std::pair<std::int64_t, double>>& NeighborGraph::previous(std::int64_t track) const
{
    const auto it = in.find(track);
    return it != in.end() ? it->second : kNone;
}

std::vector<NeighborEdge> buildNeighbors(const std::vector<TrackInfo>& tracks, const Weights& weights, int k,
                                         const HarmonicTable& harmonic)
{
    const auto n = tracks.size();
    const auto [c10, c90] = soundPercentiles(tracks);
    std::vector<std::vector<NeighborEdge>> rows(n);
    const auto row = [&](std::size_t i)
    {
        Context c;
        c.a = tracks[i];
        c.aInOutro = true;
        c.aBpmNow = tracks[i].bpm;
        c.intent = Intent::Hold;
        c.playedPolicy = PlayedPolicy::Ignore;
        c.c10 = c10;
        c.c90 = c90;
        c.harmonic = harmonic;
        auto& list = rows[i];
        for (std::size_t j = 0; j < n; ++j)
            if (j != i && passesFilters(c, tracks[j]))
                list.push_back({tracks[i].id, tracks[j].id, score(c, tracks[j], weights).score});
        const auto keep = std::min(list.size(), static_cast<std::size_t>(std::max(0, k)));
        std::partial_sort(list.begin(), list.begin() + static_cast<std::ptrdiff_t>(keep), list.end(),
                          [](const NeighborEdge& a, const NeighborEdge& b)
                          { return a.score != b.score ? a.score > b.score : a.to < b.to; });
        list.resize(keep);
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
    std::vector<NeighborEdge> edges;
    for (auto& r : rows)
        edges.insert(edges.end(), r.begin(), r.end());
    return edges;
}

NeighborGraph makeGraph(const std::vector<NeighborEdge>& edges)
{
    NeighborGraph g;
    for (const auto& e : edges)
        g.add(e.from, e.to, e.score);
    g.sort();
    return g;
}

bool storeNeighbors(library::Connection& db, const std::vector<NeighborEdge>& edges)
{
    if (!db.exec("BEGIN"))
        return false;
    bool ok = db.exec("DELETE FROM track_neighbors");
    auto* ins = db.prepare("INSERT OR REPLACE INTO track_neighbors (track_id, neighbor_id, score) VALUES (?, ?, ?)");
    ok = ok && ins != nullptr;
    for (std::size_t i = 0; ok && i < edges.size(); ++i)
    {
        ins->bind(1, edges[i].from).bind(2, edges[i].to).bind(3, edges[i].score);
        ok = ins->run();
    }
    if (!ok)
    {
        db.exec("ROLLBACK");
        return false;
    }
    return db.exec("COMMIT");
}

NeighborGraph loadNeighbors(library::Connection& db)
{
    NeighborGraph g;
    if (auto* st = db.prepare("SELECT track_id, neighbor_id, score FROM track_neighbors"))
        while (st->step())
            g.add(st->getInt(0), st->getInt(1), st->getDouble(2));
    g.sort();
    return g;
}

double BridgePath::quality() const noexcept
{
    return scores.empty() ? 0.0 : std::exp(-cost / static_cast<double>(scores.size()));
}

std::vector<BridgePath> findPaths(const NeighborGraph& graph, std::int64_t from, std::int64_t to, int maxHops, int count)
{
    std::vector<BridgePath> all;
    if (from == to)
        return all;
    maxHops = std::clamp(maxHops, 1, 3);
    // X's predecessors: the last hop of every path.
    std::unordered_map<std::int64_t, double> intoTarget;
    for (const auto& [p, s] : graph.previous(to))
        intoTarget[p] = s;
    const auto push = [&](std::vector<std::int64_t> tracks, std::vector<double> scores)
    {
        BridgePath path;
        path.tracks = std::move(tracks);
        path.scores = std::move(scores);
        for (const double s : path.scores)
            path.cost += edgeCost(s);
        all.push_back(std::move(path));
    };
    for (const auto& [b, sAB] : graph.next(from))
    {
        if (b == to)
        {
            push({from, to}, {sAB});
            continue;
        }
        if (b == from)
            continue;
        if (maxHops >= 2)
            if (const auto it = intoTarget.find(b); it != intoTarget.end())
                push({from, b, to}, {sAB, it->second});
        if (maxHops >= 3)
            for (const auto& [c, sBC] : graph.next(b))
            {
                if (c == from || c == to || c == b)
                    continue;
                if (const auto it = intoTarget.find(c); it != intoTarget.end())
                    push({from, b, c, to}, {sAB, sBC, it->second});
            }
    }
    std::sort(all.begin(), all.end(), [](const BridgePath& a, const BridgePath& b)
              { return a.cost != b.cost ? a.cost < b.cost : a.tracks < b.tracks; });
    // Alternatives: no middle track shared with a better path.
    std::vector<BridgePath> chosen;
    std::set<std::int64_t> usedMiddles;
    for (auto& p : all)
    {
        if (static_cast<int>(chosen.size()) >= count)
            break;
        const bool shares = std::any_of(p.tracks.begin() + 1, p.tracks.end() - 1,
                                        [&](std::int64_t t) { return usedMiddles.count(t) > 0; });
        if (shares)
            continue;
        usedMiddles.insert(p.tracks.begin() + 1, p.tracks.end() - 1);
        chosen.push_back(std::move(p));
    }
    return chosen;
}

} // namespace devildj::matcher
