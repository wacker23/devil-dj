#include "app/UpdateCheck.h"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <mutex>
#include <optional>
#include <vector>
#include <thread>

using namespace devildj::app::updates;

namespace
{
Version v(const char* text)
{
    const auto parsed = Version::parse(text);
    REQUIRE(parsed.has_value());
    return *parsed;
}

juce::String release(const juce::String& tag, const juce::String& extra = {})
{
    return R"({"tag_name":")" + tag + R"(","name":"Devil-DJ )" + tag +
           R"(","html_url":"https://github.com/wacker23/devil-dj/releases/tag/)" + tag +
           R"(","body":"- Faster library\r\n- Fixes","draft":false,"prerelease":false,"assets":[)" + extra + "]}";
}
} // namespace

TEST_CASE("Updates: versions parse and sort like the release tags", "[updates]")
{
    CHECK(v("1.2.3").toString() == "1.2.3");
    CHECK(v("v1.2.3").toString() == "1.2.3");
    CHECK(v("V2").toString() == "2.0.0");
    CHECK(v("1.0.0-beta.2").toString() == "1.0.0-beta.2");
    CHECK(v("1.0.0+build.5").toString() == "1.0.0");
    CHECK_FALSE(Version::parse("").has_value());
    CHECK_FALSE(Version::parse("latest").has_value());
    CHECK_FALSE(Version::parse("1.x.0").has_value());
    CHECK_FALSE(Version::parse("1.2.3.4").has_value());

    CHECK(v("0.1.0") < v("0.2.0"));
    CHECK(v("0.9.9") < v("1.0.0"));
    CHECK(v("1.0.9") < v("1.0.10")); // by number, not text
    CHECK(v("1.0.0-beta.1") < v("1.0.0"));
    CHECK(v("1.0.0-beta.2") < v("1.0.0-beta.10"));
    CHECK(v("1.0.0-beta.2") < v("1.0.0-rc.1"));
    CHECK(v("1.0.0-beta") < v("1.0.0-beta.1"));
    CHECK(v("v1.0.0").compare(v("1.0.0")) == 0);
    CHECK_FALSE(v("1.0.0") < v("1.0.0-rc.1"));
}

TEST_CASE("Updates: a newer release offers its installer, an older or equal one doesn't", "[updates]")
{
    const auto installer =
        R"({"name":"Devil-DJ-1.0.0-setup.exe","browser_download_url":"https://github.com/wacker23/devil-dj/releases/download/v1.0.0/Devil-DJ-1.0.0-setup.exe"})";
    const auto other = R"({"name":"Source.zip","browser_download_url":"https://github.com/wacker23/devil-dj/archive/v1.0.0.zip"})";

    const auto r = evaluate(200, release("v1.0.0", juce::String(other) + "," + installer), v("0.1.0"));
    REQUIRE(r.status == Result::Status::available);
    CHECK(r.release.version.toString() == "1.0.0");
    CHECK(r.release.tag == "v1.0.0");
    CHECK(r.release.title == "Devil-DJ v1.0.0");
    CHECK(r.release.pageUrl == "https://github.com/wacker23/devil-dj/releases/tag/v1.0.0");
    CHECK(r.release.downloadUrl.endsWith("/Devil-DJ-1.0.0-setup.exe"));
    CHECK(r.release.notes == "- Faster library\n- Fixes");
    const auto text = describe(r.release, v("0.1.0"));
    CHECK(text.contains("Devil-DJ 1.0.0 is available (you have 0.1.0)"));
    CHECK(text.contains("- Faster library"));

    // No installer attached: the release page.
    const auto page = evaluate(200, release("v1.0.0", other), v("0.1.0"));
    REQUIRE(page.status == Result::Status::available);
    CHECK(page.release.downloadUrl == page.release.pageUrl);

    CHECK(evaluate(200, release("v1.0.0"), v("1.0.0")).status == Result::Status::upToDate);
    CHECK(evaluate(200, release("v0.9.0"), v("1.0.0")).status == Result::Status::upToDate);
    CHECK(evaluate(200, release("v1.0.0-rc.1"), v("1.0.0")).status == Result::Status::upToDate);
    CHECK(evaluate(200, release("v1.0.0"), v("1.0.0-rc.1")).status == Result::Status::available);
}

TEST_CASE("Updates: links outside the project are never opened", "[updates]")
{
    const auto body = R"({"tag_name":"v2.0.0","html_url":"https://evil.example/devil-dj","assets":[)"
                      R"({"name":"Devil-DJ-2.0.0-setup.exe","browser_download_url":"https://evil.example/x-setup.exe"},)"
                      R"({"name":"Devil-DJ-2.0.0-setup.exe","browser_download_url":"https://github.com/wacker23/devil-dj.evil.example/a-setup.exe"}]})";
    const auto r = evaluate(200, body, v("1.0.0"));
    REQUIRE(r.status == Result::Status::available);
    CHECK(r.release.pageUrl == "https://github.com/wacker23/devil-dj/releases/latest");
    CHECK(r.release.downloadUrl == r.release.pageUrl);
    CHECK(r.release.title == "v2.0.0"); // no name: the tag
}

TEST_CASE("Updates: no release yet, refusals and broken replies", "[updates]")
{
    CHECK(evaluate(404, R"({"message":"Not Found"})", v("0.1.0")).status == Result::Status::noReleases);

    const auto offline = evaluate(0, {}, v("0.1.0"));
    CHECK(offline.status == Result::Status::failed);
    CHECK(offline.error == "no connection to GitHub");
    CHECK(evaluate(403, "{}", v("0.1.0")).error.contains("too many checks"));
    CHECK(evaluate(500, "{}", v("0.1.0")).error == "GitHub answered 500");
    CHECK(evaluate(200, "<html>", v("0.1.0")).status == Result::Status::failed);
    CHECK(evaluate(200, R"({"tag_name":"nightly"})", v("0.1.0")).status == Result::Status::failed);
    CHECK(evaluate(200, R"({"tag_name":"v9.0.0","draft":true})", v("0.1.0")).status == Result::Status::upToDate);
    CHECK(evaluate(200, R"({"tag_name":"v9.0.0","prerelease":true})", v("0.1.0")).status == Result::Status::upToDate);

    // Long notes are cut at a line.
    juce::String notes;
    for (int i = 0; i < 100; ++i)
        notes << "- change number " << i << "\\n";
    const auto r = evaluate(200, R"({"tag_name":"v1.0.0","body":")" + notes + R"("})", v("0.1.0"));
    REQUIRE(r.status == Result::Status::available);
    CHECK(r.release.notes.length() <= 610);
    CHECK(r.release.notes.endsWith("\n..."));
}

TEST_CASE("Updates: the automatic check runs once a day and only when on", "[updates]")
{
    constexpr double day = kCheckIntervalSeconds;
    const double now = 1'800'000'000.0;
    CHECK(isDue(true, now, 0.0));             // never checked
    CHECK_FALSE(isDue(false, now, 0.0));      // turned off
    CHECK_FALSE(isDue(true, now, now - 60.0)); // a minute ago
    CHECK_FALSE(isDue(true, now, now - day + 1.0));
    CHECK(isDue(true, now, now - day));
    CHECK(isDue(true, now, now + day)); // the clock went back
}

TEST_CASE("Updates: the checker asks once, with its version, and answers through post", "[updates]")
{
    std::atomic<int> calls{0};
    juce::String seenUrl, seenAgent;
    std::atomic<bool> release{false};
    std::vector<std::function<void()>> posted;
    std::mutex postedMutex;

    Checker checker(
        v("0.1.0"),
        [&](const juce::String& url, const juce::String& agent)
        {
            ++calls;
            seenUrl = url;
            seenAgent = agent;
            while (!release.load())
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            return Checker::Reply{200, R"({"tag_name":"v0.2.0","html_url":"https://github.com/wacker23/devil-dj/releases/tag/v0.2.0"})"};
        },
        "https://example.test/releases/latest",
        [&](std::function<void()> job)
        {
            std::lock_guard lock(postedMutex);
            posted.push_back(std::move(job));
        });

    std::optional<Result> answer;
    REQUIRE(checker.start([&](const Result& r) { answer = r; }));
    CHECK_FALSE(checker.start([&](const Result&) { FAIL("a second check while one runs"); }));
    CHECK(checker.running());
    release = true;
    for (int i = 0; i < 2000 && checker.running(); ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    for (int i = 0; i < 2000; ++i)
    {
        std::lock_guard lock(postedMutex);
        if (!posted.empty())
            break;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    CHECK_FALSE(checker.running());
    CHECK(calls == 1);
    CHECK(seenUrl == "https://example.test/releases/latest");
    CHECK(seenAgent == "Devil-DJ/0.1.0");
    CHECK_FALSE(answer.has_value()); // only on the message thread (here: when the posted job runs)
    {
        std::lock_guard lock(postedMutex);
        REQUIRE(posted.size() == 1);
        posted.front()();
    }
    REQUIRE(answer.has_value());
    CHECK(answer->status == Result::Status::available);
    CHECK(answer->release.version.toString() == "0.2.0");

    // Again (the last thread is reused cleanly).
    answer.reset();
    REQUIRE(checker.start([&](const Result& r) { answer = r; }));
    for (int i = 0; i < 2000 && checker.running(); ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    CHECK(calls == 2);
}

TEST_CASE("Updates: a checker destroyed mid-check drops its answer", "[updates]")
{
    std::atomic<bool> release{false};
    std::vector<std::function<void()>> posted;
    std::mutex postedMutex;
    bool answered = false;
    {
        Checker checker(
            v("0.1.0"),
            [&](const juce::String&, const juce::String&)
            {
                while (!release.load())
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                return Checker::Reply{200, R"({"tag_name":"v0.2.0"})"};
            },
            "https://example.test/x",
            [&](std::function<void()> job)
            {
                std::lock_guard lock(postedMutex);
                posted.push_back(std::move(job));
            });
        REQUIRE(checker.start([&](const Result&) { answered = true; }));
        std::thread unblock([&] {
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
            release = true;
        });
        unblock.detach();
    } // waits for the fetch
    for (auto& job : posted)
        job();
    CHECK_FALSE(answered);
}

TEST_CASE("Updates: a local file stands in for GitHub (smoke tests)", "[updates]")
{
    const auto file = juce::File::createTempFile(".json");
    REQUIRE(file.replaceWithText(R"({"tag_name":"v3.0.0"})"));
    const auto reply = Checker::httpFetch(juce::URL(file).toString(false), "Devil-DJ/0.1.0");
    CHECK(reply.status == 200);
    CHECK(evaluate(reply.status, reply.body, v("0.1.0")).status == Result::Status::available);
    file.deleteFile();
    CHECK(Checker::httpFetch(juce::URL(file).toString(false), "x").status == 404);
}

TEST_CASE("Updates: release candidates are offered to release-candidate builds only", "[updates]")
{
    // /releases: newest first as GitHub lists them, but the order mustn't matter.
    const auto list = R"([
        {"tag_name":"v1.0.0-rc.2","prerelease":true,"html_url":"https://github.com/wacker23/devil-dj/releases/tag/v1.0.0-rc.2"},
        {"tag_name":"v1.1.0","draft":true},
        {"tag_name":"v0.9.0","prerelease":false},
        {"tag_name":"v1.0.0-rc.1","prerelease":true},
        {"tag_name":"not-a-version"}
    ])";
    const auto rc = evaluate(200, list, v("1.0.0-rc.1"));
    REQUIRE(rc.status == Result::Status::available);
    CHECK(rc.release.version.toString() == "1.0.0-rc.2");
    CHECK(rc.release.pageUrl.endsWith("/v1.0.0-rc.2"));

    CHECK(evaluate(200, list, v("1.0.0-rc.2")).status == Result::Status::upToDate);
    // A final build ignores pre-releases (and the draft): 0.9.0 is the newest it sees.
    const auto final = evaluate(200, list, v("0.8.0"));
    REQUIRE(final.status == Result::Status::available);
    CHECK(final.release.version.toString() == "0.9.0");
    CHECK(evaluate(200, list, v("0.9.0")).status == Result::Status::upToDate);

    // The final release reaches the testers too.
    const auto done = evaluate(200, R"([{"tag_name":"v1.0.0-rc.2","prerelease":true},{"tag_name":"v1.0.0"}])", v("1.0.0-rc.2"));
    REQUIRE(done.status == Result::Status::available);
    CHECK(done.release.version.toString() == "1.0.0");
    // /releases/latest answering a pre-release to an rc build: offered.
    CHECK(evaluate(200, R"({"tag_name":"v1.0.0-rc.3","prerelease":true})", v("1.0.0-rc.2")).status == Result::Status::available);

    CHECK(evaluate(200, "[]", v("1.0.0-rc.1")).status == Result::Status::noReleases);
    CHECK(evaluate(200, R"([{"tag_name":"v2.0.0-rc.1","prerelease":true}])", v("1.0.0")).status == Result::Status::noReleases);

    CHECK(apiUrlFor(v("1.0.0")) == kReleaseApiUrl);
    CHECK(apiUrlFor(v("1.0.0-rc.1")) == kReleasesApiUrl);
}
