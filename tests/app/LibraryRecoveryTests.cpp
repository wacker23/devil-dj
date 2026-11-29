// P8-04: a damaged library at start - moved aside, the newest good backup in its place (or an empty library).

#include "LibraryBackup.h"

#include <juce_events/juce_events.h>
#include "library/Connection.h"
#include "library/Database.h"
#include "library/TrackRepository.h"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>

using namespace devildj;
namespace backup = app::backup;

namespace
{
struct Folder
{
    juce::File dir;
    Folder()
    {
        dir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                  .getChildFile("devildj-recover-" + juce::String(juce::Time::getHighResolutionTicks()));
        dir.createDirectory();
    }
    ~Folder() { dir.deleteRecursively(); }
};

std::filesystem::path toPath(const juce::File& f)
{
    return std::filesystem::path(f.getFullPathName().toWideCharPointer());
}

// A library with `titles` (and enough rows to span many pages, so damage in the middle hits the tables).
void makeLibrary(const juce::File& dbFile, std::initializer_list<const char*> titles, int filler = 400)
{
    auto db = std::move(library::Database::open(toPath(dbFile))).value();
    db->writeAndWait(
        [&](library::Connection& c)
        {
            library::TrackRepository tracks(c);
            for (const char* title : titles)
            {
                library::Track t;
                t.path = std::string("C:\\Music\\") + title + ".mp3";
                t.contentHash = t.path;
                t.title = title;
                REQUIRE(tracks.add(t).isOk());
            }
            for (int i = 0; i < filler; ++i)
            {
                library::Track t;
                t.path = "C:\\Music\\filler\\" + std::to_string(i) + ".mp3";
                t.contentHash = t.path;
                t.title = "Filler " + std::to_string(i) + std::string(200, 'x');
                REQUIRE(tracks.add(t).isOk());
            }
        });
}

std::vector<std::string> titles(const juce::File& dbFile)
{
    auto db = std::move(library::Database::open(toPath(dbFile))).value();
    auto reader = std::move(db->openReader()).value();
    std::vector<std::string> out;
    for (const auto& t : library::TrackRepository(*reader).list())
        if (t.title.rfind("Filler", 0) != 0)
            out.push_back(t.title);
    std::sort(out.begin(), out.end());
    return out;
}

void backupNow(const juce::File& dbFile, const juce::File& zip)
{
    auto db = std::move(library::Database::open(toPath(dbFile))).value();
    REQUIRE(backup::create(*db, dbFile.getSiblingFile("settings.xml"), zip).wasOk());
}

// Overwrites `count` bytes at `offset` with garbage.
void damage(const juce::File& f, juce::int64 offset, int count)
{
    juce::MemoryBlock m;
    REQUIRE(f.loadFileAsData(m));
    REQUIRE(static_cast<juce::int64>(m.getSize()) >= offset + count);
    for (int i = 0; i < count; ++i)
        static_cast<std::uint8_t*>(m.getData())[offset + i] = static_cast<std::uint8_t>(0x5a ^ (i * 37));
    REQUIRE(f.replaceWithData(m.getData(), m.getSize()));
}

juce::File damagedCopy(const juce::File& dbFile)
{
    for (const auto& f : dbFile.getParentDirectory().findChildFiles(juce::File::findFiles, false, "library.db.damaged-*"))
        if (!f.getFileName().endsWith("-wal") && !f.getFileName().endsWith("-shm"))
            return f;
    return {};
}
} // namespace

TEST_CASE("Library recovery: a sound library is left alone", "[app][backup][recover]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    Folder tmp;
    const auto dbFile = tmp.dir.getChildFile("Devil-DJ/library.db");
    makeLibrary(dbFile, {"Alpha"});
    CHECK(backup::quickCheck(dbFile).isEmpty());
    CHECK(backup::recoverDamaged(dbFile, tmp.dir.getChildFile("backups")).isEmpty());
    CHECK(titles(dbFile) == std::vector<std::string>{"Alpha"});
    CHECK(damagedCopy(dbFile) == juce::File());
    // No library yet (a first start): nothing to do.
    CHECK(backup::recoverDamaged(tmp.dir.getChildFile("none/library.db"), tmp.dir).isEmpty());
}

TEST_CASE("Library recovery: a damaged library is replaced by the newest good backup", "[app][backup][recover]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    Folder tmp;
    const auto dbFile = tmp.dir.getChildFile("Devil-DJ/library.db");
    const auto backups = tmp.dir.getChildFile("backups");
    backups.createDirectory();

    makeLibrary(dbFile, {"Alpha"});
    backupNow(dbFile, backups.getChildFile("auto-20261101-090000.zip")); // older: Alpha
    {
        auto db = std::move(library::Database::open(toPath(dbFile))).value();
        db->writeAndWait([](library::Connection& c)
                         {
                             library::Track t;
                             t.path = "C:\\Music\\Bravo.mp3";
                             t.contentHash = t.path;
                             t.title = "Bravo";
                             REQUIRE(library::TrackRepository(c).add(t).isOk());
                         });
    }
    backupNow(dbFile, backups.getChildFile("auto-20261120-090000.zip")); // newer: Alpha, Bravo

    SECTION("the header destroyed: it doesn't open as a database")
    {
        damage(dbFile, 0, 100);
        CHECK(backup::quickCheck(dbFile).isNotEmpty());
        const auto what = backup::recoverDamaged(dbFile, backups);
        INFO(what);
        CHECK(what.contains("damaged"));
        CHECK(what.contains("20 Nov 2026"));
        CHECK(titles(dbFile) == std::vector<std::string>{"Alpha", "Bravo"});
        CHECK(damagedCopy(dbFile).existsAsFile()); // kept, for a later rescue
    }
    SECTION("pages in the middle overwritten: it opens, the check finds it")
    {
        const auto size = dbFile.getSize();
        REQUIRE(size > 16 * 4096);
        damage(dbFile, size / 2, 3 * 4096);
        const auto problem = backup::quickCheck(dbFile);
        INFO(problem);
        CHECK(problem.isNotEmpty());
        CHECK(backup::recoverDamaged(dbFile, backups).contains("restored the backup"));
        CHECK(titles(dbFile) == std::vector<std::string>{"Alpha", "Bravo"});
    }
    SECTION("the newest backup is damaged too: the one before it")
    {
        damage(backups.getChildFile("auto-20261120-090000.zip"), 200, 4000);
        damage(dbFile, 0, 100);
        const auto what = backup::recoverDamaged(dbFile, backups);
        INFO(what);
        CHECK(what.contains("1 Nov 2026"));
        CHECK(titles(dbFile) == std::vector<std::string>{"Alpha"});
    }
    SECTION("no good backup: an empty library next time it opens")
    {
        damage(dbFile, 0, 100);
        const auto what = backup::recoverDamaged(dbFile, tmp.dir.getChildFile("no-backups"));
        INFO(what);
        CHECK(what.contains("empty library"));
        CHECK(!dbFile.existsAsFile());
        CHECK(titles(dbFile).empty()); // Database::open makes a new one
    }
}
