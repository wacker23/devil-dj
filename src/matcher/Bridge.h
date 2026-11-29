#pragma once

// Bridge (MATCHER_SPEC §9.3, P7-09): "I want to get to track X - what can I play in between?"
//
// The neighbour graph: for every analyzed track, its best 50 next tracks by S (A's mix-out into B's mix-in, Hold,
// the default filters: tempo reachable within 8 %, keys relaxed), stored in `track_neighbors` and rebuilt in the
// background after analysis. A path A -> ... -> X of 1-3 hops costs sum(-log S) over its edges; the best ones are
// found exactly by searching every path of up to 3 hops (with k = 50 that is at most 50 + 50^2 middles, checked
// against X's predecessors), cheaper than a Dijkstra and exact under the hop limit. Pure; any thread.

#include "matcher/Scorer.h"

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace devildj::library
{
class Connection;
}

namespace devildj::matcher
{

struct NeighborEdge
{
    std::int64_t from = 0, to = 0;
    double score = 0.0;
};

class NeighborGraph
{
public:
    void add(std::int64_t from, std::int64_t to, double score);
    const std::vector<std::pair<std::int64_t, double>>& next(std::int64_t track) const; // best first
    const std::vector<std::pair<std::int64_t, double>>& previous(std::int64_t track) const;
    std::size_t edges() const noexcept { return count; }
    std::size_t tracks() const noexcept { return out.size(); }
    bool empty() const noexcept { return count == 0; }
    void sort(); // each list best first (after the adds)

private:
    std::unordered_map<std::int64_t, std::vector<std::pair<std::int64_t, double>>> out, in;
    std::size_t count = 0;
};

// Every track's best `k` successors by S among the tracks that pass the filters. On up to 8 threads.
std::vector<NeighborEdge> buildNeighbors(const std::vector<TrackInfo>& tracks, const Weights& weights, int k = 50,
                                         const HarmonicTable& harmonic = {});
NeighborGraph makeGraph(const std::vector<NeighborEdge>& edges);

// `track_neighbors`: replaced in one transaction (writer connection) / read back.
bool storeNeighbors(library::Connection& db, const std::vector<NeighborEdge>& edges);
NeighborGraph loadNeighbors(library::Connection& db);

struct BridgePath
{
    std::vector<std::int64_t> tracks; // from A to X, both included (2-4 tracks)
    std::vector<double> scores;       // S of each hop
    double cost = 0.0;                // sum of -log S
    double quality() const noexcept;  // the geometric mean of the hops' S
};

// The best `count` paths from `from` to `to` of 1..maxHops (<= 3) hops, cheapest first; no track twice in a path,
// and each path's middle tracks differ from the better ones' (alternatives, not the same route with one swap).
std::vector<BridgePath> findPaths(const NeighborGraph& graph, std::int64_t from, std::int64_t to, int maxHops = 3,
                                  int count = 3);

} // namespace devildj::matcher
