// P8-03: a generated library for the performance runs - 20,000 analyzed tracks with grids, features, cues and
// playlists, the size the startup target (< 3 s) is set for. Hidden; run by name with DEVILDJ_PERF_LIBRARY set to
// the library.db to write (a test profile's, see app/DataDir.h).

#include "analysis/AnalysisService.h"
#include "analysis/TrackFeatures.h"
#include "library/BeatgridRepository.h"
#include "library/Connection.h"
#include "library/CueRepository.h"
#include "library/Database.h"
#include "library/PlaylistRepository.h"
#include "library/TrackRepository.h"
#include "util/Beatgrid.h"

#include <juce_core/juce_core.h>

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <random>

using namespace devildj;

TEST_CASE("Performance: a 20,000-track library", "[.][makelibrary]")
{
    const auto path = juce::SystemStats::getEnvironmentVariable("DEVILDJ_PERF_LIBRARY", {});
    if (path.isEmpty())
        SKIP("DEVILDJ_PERF_LIBRARY not set");
    const int count = juce::SystemStats::getEnvironmentVariable("DEVILDJ_PERF_TRACKS", "20000").getIntValue();
    const juce::File file(path);
    file.getParentDirectory().createDirectory();
    for (const char* suffix : {"", "-wal", "-shm"})
        juce::File(path + suffix).deleteFile();
    const auto started = std::chrono::steady_clock::now();
    auto db = std::move(library::Database::open(std::filesystem::path(file.getFullPathName().toWideCharPointer()))).value();
    std::mt19937 random(20000);
    std::uniform_real_distribution<double> u(0.0, 1.0);
    std::normal_distribution<float> g(0.0f, 1.0f);
    const char* genres[] = {"House", "Techno", "Deep House", "Tech House", "Drum & Bass", "Disco", "Hip Hop", "Pop"};
    std::vector<std::int64_t> ids;
    db->writeAndWait(
        [&](library::Connection& c)
        {
            REQUIRE(c.exec("BEGIN"));
            library::TrackRepository tracks(c);
            library::BeatgridRepository grids(c);
            library::CueRepository cues(c);
            auto* features = c.prepare("INSERT OR REPLACE INTO track_features (track_id, version, energy, energy_intro, "
                                       "energy_outro, sound_v1, groove) VALUES (?, 1, ?, ?, ?, ?, ?)");
            REQUIRE(features != nullptr);
            for (int i = 0; i < count; ++i)
            {
                library::Track t;
                t.path = "D:\\Music\\Artist " + std::to_string(i % 1500) + "\\Track " + std::to_string(i) + ".mp3";
                t.contentHash = "perf" + std::to_string(i);
                t.title = "Track " + std::to_string(i) + " (Original Mix)";
                t.artist = "Artist " + std::to_string(i % 1500);
                t.album = "Album " + std::to_string(i % 4000);
                t.genre = genres[i % 8];
                t.year = 1990 + i % 35;
                const double bpm = i % 8 == 4 ? 174.0 : 118.0 + 14.0 * u(random);
                t.durationMs = static_cast<std::int64_t>((180.0 + 240.0 * u(random)) * 1000.0);
                t.sampleRate = 44100;
                t.bitrateKbps = 320;
                t.fileSize = *t.durationMs * 40;
                t.bpm = bpm;
                t.musicalKey = static_cast<int>(random() % 24);
                t.keyConfidence = 0.8;
                t.loudnessLufs = -14.0 + 6.0 * u(random);
                t.rating = static_cast<int>(random() % 6);
                t.playCount = static_cast<int>(random() % 30);
                t.dateAdded = 1700000000 + i * 600;
                t.analysisVersion = analysis::kAnalysisVersion;
                const auto id = tracks.add(t);
                REQUIRE(id.isOk());
                ids.push_back(id.value());
                const auto grid = util::Beatgrid::constant(0.1 * 44100.0 * u(random), bpm, 44100.0);
                REQUIRE(grids.set(id.value(), grid.toJson(), false, bpm));
                for (int k = 0; k < 3; ++k)
                    REQUIRE(cues.add({0, id.value(), library::CueKind::HotCue, k, static_cast<std::int64_t>(44100 * (16 + 32 * k))}).isOk());
                std::vector<float> sound(32), groove(48);
                for (auto& x : sound)
                    x = g(random);
                for (auto& x : groove)
                    x = std::abs(g(random));
                const auto soundBlob = analysis::packFloats(sound), grooveBlob = analysis::packFloats(groove);
                const double energy = u(random);
                features->bind(1, id.value()).bind(2, energy).bind(3, std::max(0.0, energy - 0.2)).bind(4, std::max(0.0, energy - 0.1))
                    .bind(5, std::span<const std::uint8_t>(soundBlob)).bind(6, std::span<const std::uint8_t>(grooveBlob));
                REQUIRE(features->run());
            }
            // 60 playlists of 100 tracks in 6 folders.
            library::PlaylistRepository playlists(c);
            for (int f = 0; f < 6; ++f)
            {
                library::Playlist folder;
                folder.name = "Folder " + std::to_string(f);
                folder.kind = library::PlaylistKind::Folder;
                const auto fid = playlists.create(folder).value();
                for (int p = 0; p < 10; ++p)
                {
                    library::Playlist list;
                    list.parentId = fid;
                    list.name = "Set " + std::to_string(f * 10 + p);
                    const auto pid = playlists.create(list).value();
                    std::vector<std::int64_t> members;
                    for (int k = 0; k < 100; ++k)
                        members.push_back(ids[static_cast<std::size_t>(random() % ids.size())]);
                    REQUIRE(playlists.setTracks(pid, members));
                }
            }
            REQUIRE(c.exec("COMMIT"));
        });
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
    std::printf("perf library: %d tracks, %.1f MB, written in %.1f s: %s\n", count, file.getSize() / 1048576.0, seconds,
                file.getFullPathName().toRawUTF8());
}
