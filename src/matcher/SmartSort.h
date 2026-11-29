#pragma once

// Set planning (MATCHER_SPEC §9.1-9.2, P7-08): energy arcs and Smart Sort.
//
// An arc is the target energy (0..1) along the set, a line through points at fixed x (0..1). Smart Sort orders a
// playlist to maximize
//
//     J = sum_i S(t_i -> t_i+1)  -  beta * sum_i (E(t_i) - arc(i / (n - 1)))^2  -  gamma * (same artist within 3)
//
// with S the matcher's score of the transition (its energy feature left out: the arc term is the energy plan). A
// beam search (width 16) builds an order, then first-improvement local search - or-opt (a block of 1-3 tracks
// moved) and swaps - runs until a pass finds nothing or the time budget is spent. Moves are scored by their exact
// change in J over the stretch they touch. Deterministic for a given input (the budget only cuts it short).

#include "matcher/Scorer.h"

#include <chrono>
#include <optional>
#include <string>
#include <vector>

namespace devildj::matcher
{

struct EnergyArc
{
    enum class Shape
    {
        None, // no energy plan: transitions only
        WarmUp,
        Peak,
        Wave,
        CoolDown,
        Custom,
    };
    static constexpr int kCustomPoints = 9; // a custom curve: these many points, evenly spaced

    Shape shape = Shape::WarmUp;
    std::vector<double> custom; // kCustomPoints values (0..1) for Custom

    static EnergyArc preset(Shape shape);
    static const char* name(Shape shape) noexcept; // "Warm-up ramp", ...
    // The target energy at x (0..1). None: 0.5 (unused).
    double at(double x) const noexcept;
    // `count` evenly spaced values of the arc (a custom curve starts from these).
    std::vector<double> sampled(int count) const;
};

struct SortOptions
{
    EnergyArc arc;
    double beta = 2.0;        // energy plan weight
    double gamma = 0.5;       // per artist repeat within 3
    bool keepFirst = false;   // the first track stays first
    int beamWidth = 16;
    std::chrono::milliseconds budget{2000}; // the whole sort, matrix included
};

// The problem: n tracks' energies (missing: no arc term), artists (empty: never a repeat), and the transition
// scores S[i][j] (row-major, n x n).
struct SortProblem
{
    std::vector<std::optional<double>> energy;
    std::vector<std::string> artist;
    std::vector<double> score;
    int size() const noexcept { return static_cast<int>(energy.size()); }
    double s(int from, int to) const noexcept
    {
        return score[static_cast<std::size_t>(from) * energy.size() + static_cast<std::size_t>(to)];
    }
};

// S for every ordered pair of tracks (A's mix-out into B's mix-in, Hold, no energy feature), on a few threads.
// Artists compared case-insensitively later; the problem keeps them lower-cased.
SortProblem buildProblem(const std::vector<TrackInfo>& tracks, const Weights& weights, const HarmonicTable& harmonic = {});

struct SortResult
{
    std::vector<int> order;          // indices into the problem
    double objective = 0.0;          // J
    std::vector<double> transitions; // S along the order (n - 1)
    int passes = 0;                  // local search passes
    bool timedOut = false;
};

double objective(const SortProblem& p, const std::vector<int>& order, const SortOptions& o);
SortResult smartSort(const SortProblem& p, const SortOptions& o,
                     std::chrono::steady_clock::time_point started = std::chrono::steady_clock::now());
// Every order (n <= 9), for the tests.
SortResult bruteForce(const SortProblem& p, const SortOptions& o);
// The `count` weakest transitions' positions in the order (i: from order[i] into order[i + 1]), weakest first.
std::vector<int> weakestTransitions(const SortResult& r, int count);

} // namespace devildj::matcher
