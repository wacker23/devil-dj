#include "app/CrashReport.h"

#include <catch2/catch_test_macros.hpp>

using namespace devildj::app::crash;

namespace
{
struct TempDir
{
    juce::File dir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                         .getChildFile("devildj-crash-" + juce::String::toHexString(juce::Random::getSystemRandom().nextInt64()));
    TempDir() { dir.createDirectory(); }
    ~TempDir() { dir.deleteRecursively(); }
};

juce::File makeFile(const juce::File& dir, const juce::String& name, const juce::String& text, juce::int64 msAgo)
{
    auto f = dir.getChildFile(name);
    REQUIRE(f.replaceWithText(text, false, false, nullptr)); // line ends as written
    f.setLastModificationTime(juce::Time(juce::Time::currentTimeMillis() - msAgo));
    return f;
}
} // namespace

TEST_CASE("Crash reports: dumps are found newest first, new ones counted, old ones pruned", "[crashreport]")
{
    TempDir t;
    const auto oldest = makeFile(t.dir, "devil-dj-crash-20261101-100000-1.dmp", "a", 30'000'000);
    const auto middle = makeFile(t.dir, "devil-dj-crash-20261120-100000-2.dmp", "b", 20'000'000);
    const auto newest = makeFile(t.dir, "devil-dj-crash-20261130-100000-3.dmp", "c", 1'000);
    makeFile(t.dir, "devil-dj.log", "log", 0);
    makeFile(t.dir, "something.dmp", "not ours", 0);

    const auto all = findDumps(t.dir);
    REQUIRE(all.size() == 3);
    CHECK(all[0] == newest);
    CHECK(all[2] == oldest);

    CHECK(newDumps(t.dir, 0).size() == 3);
    const auto handled = middle.getLastModificationTime().toMilliseconds();
    const auto fresh = newDumps(t.dir, handled);
    REQUIRE(fresh.size() == 1);
    CHECK(fresh[0] == newest);
    CHECK(newDumps(t.dir, newest.getLastModificationTime().toMilliseconds()).isEmpty());

    CHECK(pruneDumps(t.dir, 2) == 1);
    CHECK_FALSE(oldest.exists());
    CHECK(middle.exists());
    CHECK(pruneDumps(t.dir, 2) == 0);
    CHECK(t.dir.getChildFile("something.dmp").exists());
}

TEST_CASE("Crash reports: the log of the crashed session is the one that names the dump", "[crashreport]")
{
    TempDir t;
    const auto dump = makeFile(t.dir, "devil-dj-crash-20261130-100000-3.dmp", "dump", 60'000);
    const auto crashed = makeFile(t.dir, "devil-dj.1.log", "... [FATAL] Access violation. Minidump: C:\\x\\devil-dj-crash-20261130-100000-3.dmp\n", 60'000);
    makeFile(t.dir, "devil-dj.2.log", "an older session", 900'000);
    const auto current = makeFile(t.dir, "devil-dj.log", "this session", 0);
    CHECK(logForDump(t.dir, dump) == crashed);
    CHECK(logForDump(t.dir, juce::File()) == current); // no dump: the newest log
    const auto other = makeFile(t.dir, "devil-dj-crash-20261001-100000-9.dmp", "dump", 99'000'000);
    CHECK(logForDump(t.dir, other) == current); // no log names it
    TempDir empty;
    CHECK(logForDump(empty.dir, dump) == juce::File());
}

TEST_CASE("Crash reports: the Windows user's folder and name are taken out of the log", "[crashreport]")
{
    const juce::String log = "Loaded C:\\Users\\Mina\\Music\\track.mp3\nopened c:/users/mina/Music/b.flac\nuser Mina signed in";
    const auto out = scrub(log, "C:\\Users\\Mina", "Mina");
    CHECK(out == "Loaded %USERPROFILE%\\Music\\track.mp3\nopened %USERPROFILE%/Music/b.flac\nuser <user> signed in");
    CHECK_FALSE(out.containsIgnoreCase("mina"));
    CHECK(scrub("Al played", "", "Al") == "Al played"); // too short a name to replace safely
}

TEST_CASE("Crash reports: the zip holds the dump, the scrubbed log and a summary", "[crashreport]")
{
    TempDir t;
    const auto dump = makeFile(t.dir, "devil-dj-crash-20261130-100000-3.dmp", "MDMP-bytes", 0);
    const auto log = makeFile(t.dir, "devil-dj.1.log", "start C:\\Users\\Mina\\Music\\a.mp3\n[FATAL] crash", 0);
    const Info info{"0.1.0", "Windows 11", juce::Time(2026, 10, 30, 10, 0)};
    const auto zip = t.dir.getChildFile("reports/" + reportName(info.crashedAt, true));
    CHECK(zip.getFileName() == "devil-dj-crash-20261130-100000.zip");

    REQUIRE(writeReport(zip, dump, log, info, "C:\\Users\\Mina", "Mina").wasOk());
    REQUIRE(zip.existsAsFile());
    CHECK_FALSE(zip.withFileExtension(".partial").exists());

    juce::ZipFile archive(zip);
    REQUIRE(archive.getNumEntries() == 3);
    auto read = [&](const char* name)
    {
        const int i = archive.getIndexOfFileName(name);
        REQUIRE(i >= 0);
        std::unique_ptr<juce::InputStream> in(archive.createStreamForEntry(i));
        return in->readEntireStreamAsString();
    };
    CHECK(read("devil-dj-crash-20261130-100000-3.dmp") == "MDMP-bytes");
    CHECK(read("devil-dj.log") == "start %USERPROFILE%\\Music\\a.mp3\n[FATAL] crash");
    const auto summary = read("report.txt");
    CHECK(summary.contains("crash report"));
    CHECK(summary.contains("version: 0.1.0"));
    CHECK(summary.contains("windows: Windows 11"));

    // Without a crash: only the log and the summary.
    const auto problem = t.dir.getChildFile("reports/" + reportName(info.crashedAt, false));
    CHECK(problem.getFileName().startsWith("devil-dj-report-"));
    REQUIRE(writeReport(problem, juce::File(), log, info, "C:\\Users\\Mina", "Mina").wasOk());
    CHECK(juce::ZipFile(problem).getNumEntries() == 2);
}

TEST_CASE("Crash reports: the GitHub issue is pre-filled without personal data", "[crashreport]")
{
    const Info info{"0.1.0", "Windows 11", juce::Time::getCurrentTime()};
    const auto url = issueUrl(info, "devil-dj-crash-20261130-100000.zip", true);
    const auto text = url.toString(true);
    CHECK(text.startsWith("https://github.com/wacker23/devil-dj/issues/new?"));
    CHECK(url.getParameterNames().contains("title"));
    CHECK(url.getParameterValues()[url.getParameterNames().indexOf("title")] == "Crash in Devil-DJ 0.1.0");
    const auto body = url.getParameterValues()[url.getParameterNames().indexOf("body")];
    CHECK(body.contains("0.1.0 on Windows 11"));
    CHECK(body.contains("devil-dj-crash-20261130-100000.zip"));
    CHECK(text.length() < 2000);
    CHECK(issueUrl(info, "x.zip", false).getParameterValues()[0] == "Problem in Devil-DJ 0.1.0");

    const auto ask = askText(juce::Time(2026, 10, 30, 21, 5), 2);
    CHECK(ask.contains("2 times"));
    CHECK(ask.contains("30 Nov 2026 at 21:05"));
    CHECK(ask.contains("Nothing is sent unless you post it"));
}
