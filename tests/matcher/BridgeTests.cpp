// P7-09: Bridge (MATCHER_SPEC §9.3) - the neighbour graph and the best 1-3 hop paths to a target.

#include "app/BridgePanel.h"
#include "library/Connection.h"
#include "library/Database.h"
#include "matcher/Bridge.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <chrono>
#include <cmath>
#include <filesystem>
#include <cstdio>
#include <random>

using namespace devildj;
using namespace devildj::matcher;
using Catch::Matchers::WithinAbs;

namespace
{
// 1 is playing, 9 is the target.
//   1 -> 2 (0.9) -> 9 (0.9)                 cost -log .9 -log .9 = 0.211   the best
//   1 -> 3 (0.8) -> 4 (0.9) -> 9 (0.9)      0.434
//   1 -> 2 (0.9) -> 5 (0.95) -> 9 (0.8)     0.380  (shares 2 with the best: not an alternative)
//   1 -> 9 (0.5)                            0.693  straight in
//   1 -> 6 (0.99) -> 7 (0.99) -> 8 (0.99) -> 9 (0.99)   4 hops: too long
//   3 -> 1 (0.99) a way back to the start: never used
NeighborGraph handBuilt()
{
    return makeGraph({{1, 2, 0.9}, {2, 9, 0.9}, {1, 3, 0.8}, {3, 4, 0.9}, {4, 9, 0.9}, {2, 5, 0.95}, {5, 9, 0.8},
                      {1, 9, 0.5}, {1, 6, 0.99}, {6, 7, 0.99}, {7, 8, 0.99}, {8, 9, 0.99}, {3, 1, 0.99}});
}

std::vector<TrackInfo> randomTracks(int n, unsigned seed)
{
    std::mt19937 random(seed);
    std::uniform_real_distribution<double> u(0.0, 1.0);
    std::normal_distribution<float> g(0.0f, 1.0f);
    std::vector<TrackInfo> out;
    for (int i = 0; i < n; ++i)
    {
        TrackInfo t;
        t.id = i + 1;
        t.contentHash = "h" + std::to_string(i);
        t.artist = "Artist " + std::to_string(i % 17);
        t.bpm = i % 10 == 0 ? 174.0 : 120.0 + 8.0 * u(random); // every tenth one is drum & bass
        t.key = static_cast<int>(random() % 24);
        t.energy = u(random);
        for (int d = 0; d < 32; ++d)
            t.sound.push_back(g(random));
        out.push_back(std::move(t));
    }
    return out;
}
} // namespace

TEST_CASE("Bridge: the best paths on a hand-built graph", "[matcher][bridge]")
{
    const auto g = handBuilt();
    const auto paths = findPaths(g, 1, 9);
    REQUIRE(paths.size() == 3);
    CHECK(paths[0].tracks == std::vector<std::int64_t>{1, 2, 9});
    CHECK_THAT(paths[0].cost, WithinAbs(-2.0 * std::log(0.9), 1e-9));
    CHECK_THAT(paths[0].quality(), WithinAbs(0.9, 1e-9));
    // 1-2-5-9 is cheaper than 1-3-4-9 but goes through 2 again: the alternative is 1-3-4-9, then straight in.
    CHECK(paths[1].tracks == std::vector<std::int64_t>{1, 3, 4, 9});
    CHECK(paths[2].tracks == std::vector<std::int64_t>{1, 9});
    CHECK(paths[2].scores == std::vector<double>{0.5});
    // The 4-hop way is never offered, however good its hops.
    for (const auto& p : paths)
        CHECK(p.tracks.size() <= 4);
    // Fewer hops allowed.
    const auto twoHops = findPaths(g, 1, 9, 2);
    REQUIRE(twoHops.size() == 2);
    CHECK(twoHops[0].tracks == std::vector<std::int64_t>{1, 2, 9});
    CHECK(twoHops[1].tracks == std::vector<std::int64_t>{1, 9});
    // Nowhere to go: no paths; to itself: none.
    CHECK(findPaths(g, 9, 1).empty());
    CHECK(findPaths(g, 1, 1).empty());
    CHECK(findPaths(g, 42, 9).empty());
    // The lists are best first.
    REQUIRE(g.next(1).size() == 4);
    CHECK(g.next(1).front().first == 6);
    CHECK(g.previous(9).front().first == 8);
}

TEST_CASE("Bridge: every track's best 50 mixable next tracks", "[matcher][bridge]")
{
    const auto tracks = randomTracks(300, 4);
    const auto edges = buildNeighbors(tracks, defaultPresets().front().weights, 50);
    const auto g = makeGraph(edges);
    CHECK(g.tracks() > 250);
    for (const auto& t : tracks)
    {
        const auto& next = g.next(t.id);
        CHECK(next.size() <= 50);
        for (std::size_t i = 1; i < next.size(); ++i)
            CHECK(next[i - 1].second >= next[i].second);
        for (const auto& [to, s] : next)
        {
            CHECK(to != t.id);
            const auto& b = tracks[static_cast<std::size_t>(to - 1)];
            CHECK(tempoReachable(t.bpm, b.bpm)); // drum & bass doesn't follow house
        }
    }
    CHECK(!g.next(1).empty()); // the 174 BPM tracks have each other
}

TEST_CASE("Bridge: the neighbours stored in the library and read back", "[matcher][bridge][library]")
{
    namespace fs = std::filesystem;
    const auto dir = fs::temp_directory_path() /
                     ("devildj-bridge-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    {
        auto db = std::move(library::Database::open(dir / "library.db")).value();
        const std::vector<NeighborEdge> edges{{1, 2, 0.9}, {2, 9, 0.8}, {1, 9, 0.5}};
        bool stored = false;
        db->writeAndWait([&](library::Connection& c) { stored = storeNeighbors(c, edges); });
        CHECK(stored);
        db->writeAndWait([&](library::Connection& c) { stored = storeNeighbors(c, {{5, 6, 0.7}, {1, 2, 0.9}}); }); // replaced
        auto reader = std::move(db->openReader()).value();
        const auto g = loadNeighbors(*reader);
        CHECK(g.edges() == 2);
        REQUIRE(g.next(5).size() == 1);
        CHECK_THAT(g.next(5).front().second, WithinAbs(0.7, 1e-12));
        CHECK(g.next(2).empty());
    }
    std::error_code ec;
    fs::remove_all(dir, ec);
}

TEST_CASE("Bridge: paths in a 5,000-track graph well inside 200 ms", "[matcher][bridge]")
{
    // 5,000 tracks x 50 neighbours, at random.
    std::mt19937 random(9);
    std::uniform_real_distribution<double> u(0.3, 1.0);
    std::vector<NeighborEdge> edges;
    for (std::int64_t a = 1; a <= 5000; ++a)
        for (int k = 0; k < 50; ++k)
            edges.push_back({a, 1 + static_cast<std::int64_t>(random() % 5000), u(random)});
    const auto g = makeGraph(edges);
    double worst = 0.0;
    int found = 0;
    for (int q = 0; q < 100; ++q)
    {
        const auto a = 1 + static_cast<std::int64_t>(random() % 5000), b = 1 + static_cast<std::int64_t>(random() % 5000);
        const auto started = std::chrono::steady_clock::now();
        const auto paths = findPaths(g, a, b);
        worst = std::max(worst, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count());
        found += paths.empty() ? 0 : 1;
        for (const auto& p : paths)
        {
            CHECK(p.tracks.front() == a);
            CHECK(p.tracks.back() == b);
        }
    }
    INFO("worst query " << worst << " ms");
    CHECK(worst < 200.0);
    CHECK(found > 50); // 50 x 50 x 50 / 5000 ways in 3 hops: most pairs are connected
}

TEST_CASE("Bridge window: a row per path, LOAD NEXT and SAVE AS PLAYLIST", "[matcher][bridge]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    std::vector<app::BridgePanel::Path> paths(2);
    paths[0].names = {"A", "B", "X"};
    paths[0].scores = {0.9, 0.8};
    paths[1].names = {"A", "X"};
    paths[1].scores = {0.5};
    app::BridgePanel panel("A", "X", paths, "Found in 1 ms");
    REQUIRE(panel.pathCount() == 2);
    int loaded = -1, saved = -1;
    panel.onLoadNext = [&](int i) { loaded = i; };
    panel.onSave = [&](int i) { saved = i; };
    panel.loadButton(1).onClick();
    panel.saveButton(0).onClick();
    CHECK(loaded == 1);
    CHECK(saved == 0);
    app::BridgePanel none("A", "X", {}, "");
    CHECK(none.pathCount() == 0);
}

// Hidden (run by name): how long the background build takes for a library of 3,000 tracks.
TEST_CASE("Bridge: building the graph for 3,000 tracks (timed)", "[.][bridgebench]")
{
    const auto tracks = randomTracks(3000, 8);
    const auto started = std::chrono::steady_clock::now();
    const auto edges = buildNeighbors(tracks, defaultPresets().front().weights, 50);
    const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
    std::printf("3000 tracks: %zu edges in %.2f s\n", edges.size(), s);
    CHECK(!edges.empty());
}
