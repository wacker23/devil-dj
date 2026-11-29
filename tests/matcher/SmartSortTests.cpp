// P7-08: energy arcs and Smart Sort (MATCHER_SPEC §9.1-9.2).

#include "matcher/SmartSort.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <chrono>
#include <numeric>
#include <random>

using namespace devildj::matcher;
using Catch::Matchers::WithinAbs;

namespace
{
// Random tracks the way the library has them: 118-132 BPM, any key, energy, a sound vector, a few artists.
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
        t.artist = "Artist " + std::to_string(random() % std::max(2, n / 3));
        t.bpm = 118.0 + 14.0 * u(random);
        t.key = static_cast<int>(random() % 24);
        t.energy = u(random);
        t.energyIn = std::clamp(*t.energy + 0.1 * (u(random) - 0.5), 0.0, 1.0);
        t.energyOut = std::clamp(*t.energy + 0.1 * (u(random) - 0.5), 0.0, 1.0);
        for (int d = 0; d < 32; ++d)
            t.sound.push_back(g(random));
        t.rating = static_cast<int>(random() % 6);
        out.push_back(std::move(t));
    }
    return out;
}

// Random scores and energies, for the search alone.
SortProblem randomProblem(int n, unsigned seed)
{
    std::mt19937 random(seed);
    std::uniform_real_distribution<double> u(0.0, 1.0);
    SortProblem p;
    for (int i = 0; i < n; ++i)
    {
        p.energy.push_back(u(random));
        p.artist.push_back("a" + std::to_string(random() % 3));
    }
    for (int i = 0; i < n * n; ++i)
        p.score.push_back(u(random));
    return p;
}
} // namespace

TEST_CASE("Energy arcs: the presets' shapes and a custom curve", "[matcher][smartsort]")
{
    const auto warm = EnergyArc::preset(EnergyArc::Shape::WarmUp);
    CHECK_THAT(warm.at(0.0), WithinAbs(0.3, 1e-9));
    CHECK_THAT(warm.at(0.5), WithinAbs(0.45, 1e-9));
    CHECK_THAT(warm.at(1.0), WithinAbs(0.6, 1e-9));
    const auto cool = EnergyArc::preset(EnergyArc::Shape::CoolDown);
    CHECK(cool.at(0.0) > cool.at(1.0));
    const auto peak = EnergyArc::preset(EnergyArc::Shape::Peak);
    CHECK_THAT(peak.at(0.6), WithinAbs(0.85, 1e-9));
    const auto wave = EnergyArc::preset(EnergyArc::Shape::Wave);
    CHECK(wave.at(0.25) > wave.at(0.5));
    CHECK(wave.at(0.75) > wave.at(0.5)); // two peaks

    auto custom = EnergyArc::preset(EnergyArc::Shape::Custom);
    REQUIRE(custom.custom.size() == EnergyArc::kCustomPoints);
    CHECK_THAT(custom.at(0.5), WithinAbs(warm.at(0.5), 1e-9)); // starts as the warm-up
    custom.custom[4] = 1.0;                                     // the middle point up
    CHECK_THAT(custom.at(0.5), WithinAbs(1.0, 1e-9));
    CHECK_THAT(custom.at(0.5625), WithinAbs(0.5 * (1.0 + warm.at(0.625)), 1e-9));
}

TEST_CASE("Smart Sort: 8 tracks within 2 % of the brute-force best", "[matcher][smartsort]")
{
    for (unsigned seed = 1; seed <= 12; ++seed)
    {
        for (const auto shape : {EnergyArc::Shape::WarmUp, EnergyArc::Shape::Wave, EnergyArc::Shape::None})
        {
            SortOptions o;
            o.arc = EnergyArc::preset(shape);
            o.keepFirst = seed % 2 == 0;
            const auto p = seed <= 6 ? buildProblem(randomTracks(8, seed), defaultPresets().front().weights)
                                     : randomProblem(8, seed);
            const auto best = bruteForce(p, o);
            const auto got = smartSort(p, o);
            INFO("seed " << seed << ", arc " << EnergyArc::name(shape) << ": " << got.objective << " vs " << best.objective);
            CHECK(got.objective >= best.objective - 0.02 * std::abs(best.objective));
            CHECK(got.order.size() == 8);
            if (o.keepFirst)
                CHECK(got.order.front() == 0);
        }
    }
}

TEST_CASE("Smart Sort: 300 tracks, the score matrix and the sort in 2 s", "[matcher][smartsort]")
{
    const auto tracks = randomTracks(300, 99);
    const auto started = std::chrono::steady_clock::now();
    const auto p = buildProblem(tracks, defaultPresets().front().weights);
    SortOptions o;
    o.arc = EnergyArc::preset(EnergyArc::Shape::Wave);
    const auto r = smartSort(p, o, started);
    const auto seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
    INFO("took " << seconds << " s, " << r.passes << " passes" << (r.timedOut ? " (budget spent)" : ""));
#ifdef NDEBUG
    CHECK(seconds <= 2.1); // the budget, and a moment to stop (the Done-when: Release)
#else
    CHECK(seconds <= 15.0); // Debug: the matrix and the beam alone outlast the budget
#endif
    REQUIRE(r.order.size() == 300);
    auto sorted = r.order;
    std::sort(sorted.begin(), sorted.end());
    for (int i = 0; i < 300; ++i)
        CHECK(sorted[static_cast<std::size_t>(i)] == i); // each track once
    // Better than the playlist as it was.
    std::vector<int> original(300);
    std::iota(original.begin(), original.end(), 0);
    CHECK(r.objective > objective(p, original, o));
    CHECK(r.transitions.size() == 299);
}

TEST_CASE("Smart Sort: the first track stays, artists are spaced, the energy follows the arc", "[matcher][smartsort]")
{
    // 9 tracks, every transition as good as any other: only the arc and the artists decide.
    SortProblem p;
    for (int i = 0; i < 9; ++i)
    {
        p.energy.push_back(0.1 * (8 - i) + 0.1); // 0.9 down to 0.1
        p.artist.push_back(i % 3 == 0 ? "same" : "other" + std::to_string(i));
    }
    p.score.assign(81, 0.5);
    SortOptions o;
    o.arc = EnergyArc::preset(EnergyArc::Shape::WarmUp); // 0.3 -> 0.6
    o.keepFirst = true;
    const auto r = smartSort(p, o);
    CHECK(r.order.front() == 0);
    // The three "same" tracks (0, 3, 6) are more than 3 apart.
    std::vector<int> where;
    for (int k = 0; k < 9; ++k)
        if (p.artist[static_cast<std::size_t>(r.order[static_cast<std::size_t>(k)])] == "same")
            where.push_back(k);
    REQUIRE(where.size() == 3);
    CHECK(where[1] - where[0] > 3);
    CHECK(where[2] - where[1] > 3);
    // After the fixed first track, the energy rises with the warm-up arc.
    CHECK(*p.energy[static_cast<std::size_t>(r.order[8])] > *p.energy[static_cast<std::size_t>(r.order[1])]);
}

TEST_CASE("Smart Sort: the weakest transitions, weakest first", "[matcher][smartsort]")
{
    SortResult r;
    r.transitions = {0.8, 0.2, 0.9, 0.1, 0.5};
    CHECK(weakestTransitions(r, 2) == std::vector<int>{3, 1});
    CHECK(weakestTransitions(r, 10).size() == 5);
}

// ---- The app side: a playlist in a real library, and the window ----

#include "app/SmartSortPanel.h"
#include "library/Connection.h"
#include "library/Database.h"
#include "library/PlaylistRepository.h"

#include <filesystem>

TEST_CASE("Smart Sort in the library: a playlist's analyzed tracks sorted, the rest after them", "[matcher][smartsort][library]")
{
    namespace fs = std::filesystem;
    using namespace devildj;
    const auto dir = fs::temp_directory_path() /
                     ("devildj-smartsort-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::int64_t playlist = 0;
    {
        auto db = std::move(library::Database::open(dir / "library.db")).value();
        db->writeAndWait(
            [&](library::Connection& conn)
            {
                auto* ins = conn.prepare("INSERT INTO tracks (id, path, content_hash, title, artist, bpm, musical_key, "
                                         "rating, date_added, missing) VALUES (?, ?, ?, ?, ?, ?, ?, 0, 0, 0)");
                auto* feat = conn.prepare("INSERT INTO track_features (track_id, version, energy) VALUES (?, 1, ?)");
                for (int i = 1; i <= 12; ++i)
                {
                    ins->bind(1, static_cast<std::int64_t>(i)).bind(2, "C:/m/" + std::to_string(i) + ".mp3")
                        .bind(3, "hash" + std::to_string(i)).bind(4, "Track " + std::to_string(i))
                        .bind(5, "Artist " + std::to_string(i % 4));
                    if (i == 12)
                        ins->bindNull(6); // not analyzed
                    else
                        ins->bind(6, 120.0 + i % 5);
                    ins->bind(7, (i * 7) % 24);
                    REQUIRE(ins->run());
                    ins->reset();
                    feat->bind(1, static_cast<std::int64_t>(i)).bind(2, 0.9 - 0.07 * i); // falling: the warm-up turns it
                    REQUIRE(feat->run());
                    feat->reset();
                }
                library::PlaylistRepository repo(conn);
                library::Playlist p;
                p.name = "Friday";
                playlist = repo.create(p).value();
                const std::vector<std::int64_t> ids{3, 12, 1, 2, 4, 5, 6, 7, 8, 9, 10, 11, 3}; // 3 twice, 12 unanalyzed
                REQUIRE(repo.setTracks(playlist, ids));
            });
        auto reader = std::move(db->openReader()).value();
        matcher::SortOptions o;
        o.arc = matcher::EnergyArc::preset(matcher::EnergyArc::Shape::WarmUp);
        o.keepFirst = true;
        const auto out = app::runSmartSort(*reader, playlist, matcher::defaultPresets().front().weights, o);
        REQUIRE(out.error.isEmpty());
        REQUIRE(out.rows.size() == 11);
        CHECK(out.rows.front().id == 3); // kept first
        CHECK(out.rows.front().title == "Track 3");
        CHECK(out.unsorted == 2);
        REQUIRE(out.trackIds.size() == 13);
        CHECK(out.trackIds[11] == 12); // the rest at the end, in their order
        CHECK(out.trackIds[12] == 3);
        // Energy rises along the warm-up arc (after the fixed first track).
        CHECK(*out.rows.back().energy > *out.rows[1].energy);

        juce::ScopedJuceInitialiser_GUI gui;
        app::SmartSortPanel panel("Friday", 13);
        std::optional<matcher::SortOptions> asked;
        panel.onSort = [&](const matcher::SortOptions& options) { asked = options; };
        panel.arcBox().setSelectedId(static_cast<int>(matcher::EnergyArc::Shape::Wave) + 1, juce::sendNotificationSync);
        panel.sortButton().onClick();
        REQUIRE(asked.has_value());
        CHECK(asked->arc.shape == matcher::EnergyArc::Shape::Wave);
        CHECK(!panel.saveButton().isEnabled());
        panel.setResult(out);
        CHECK(panel.saveButton().isEnabled());
        std::optional<std::vector<std::int64_t>> saved;
        panel.onSave = [&](const app::SmartSortOutput& r) { saved = r.trackIds; };
        panel.saveButton().onClick();
        REQUIRE(saved.has_value());
        CHECK(*saved == out.trackIds);
        // Drawing on the flow makes the arc a custom one.
        panel.setSize(900, 560);
        auto& flow = panel.flow();
        flow.drawAt({flow.getWidth() / 2.0f, 30.0f}); // a drag near the top, in the middle
        CHECK(flow.arc().shape == matcher::EnergyArc::Shape::Custom);
        CHECK(panel.arcBox().getSelectedId() == static_cast<int>(matcher::EnergyArc::Shape::Custom) + 1);
    }
    std::error_code ec;
    fs::remove_all(dir, ec);
}

// Hidden (run by name): the window with 60 sorted random tracks, drawn to the PNG named by DEVILDJ_SNAPSHOT.
TEST_CASE("Smart Sort window: snapshot", "[.][snapshot]")
{
    using namespace devildj;
    juce::ScopedJuceInitialiser_GUI gui;
    const auto tracks = randomTracks(60, 5);
    const auto p = buildProblem(tracks, defaultPresets().front().weights);
    SortOptions o;
    o.arc = EnergyArc::preset(EnergyArc::Shape::Wave);
    o.budget = std::chrono::milliseconds(500);
    app::SmartSortOutput out;
    out.result = smartSort(p, o);
    for (const int k : out.result.order)
    {
        const auto& t = tracks[static_cast<std::size_t>(k)];
        out.rows.push_back({t.id, "Track " + juce::String(t.id), juce::String(t.artist), t.energy, t.key});
        out.trackIds.push_back(t.id);
    }
    out.seconds = 0.5;
    app::SmartSortPanel panel("Friday night", 60);
    panel.arcBox().setSelectedId(static_cast<int>(EnergyArc::Shape::Wave) + 1, juce::sendNotificationSync);
    panel.setResult(out);
    const auto file = juce::File(juce::SystemStats::getEnvironmentVariable("DEVILDJ_SNAPSHOT", ""));
    if (file == juce::File())
        return;
    const auto image = panel.createComponentSnapshot(panel.getLocalBounds());
    file.deleteFile();
    juce::FileOutputStream stream(file);
    juce::PNGImageFormat().writeImageToStream(image, stream);
}
