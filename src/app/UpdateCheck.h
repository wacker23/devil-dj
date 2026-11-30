#pragma once

#include <juce_core/juce_core.h>

#include <atomic>
#include <functional>
#include <memory>
#include <optional>
#include <thread>

// P8-08: the update check. Devil-DJ asks GitHub for the latest release of the project
// (GET /repos/<owner>/<repo>/releases/latest) and, when it is newer than this build, offers its installer.
// Nothing is downloaded or installed by the app: "Download" opens the release in the web browser.
namespace devildj::app::updates
{

// The project's releases. DEVILDJ_UPDATE_URL overrides the API address (tests, a local file:// for smoke tests).
inline constexpr const char* kReleaseApiUrl = "https://api.github.com/repos/wacker23/devil-dj/releases/latest";
// P8-11: a pre-release build (1.0.0-rc.1) reads the newest releases instead, pre-releases included, so testers are
// offered the next release candidate as well as the final release.
inline constexpr const char* kReleasesApiUrl = "https://api.github.com/repos/wacker23/devil-dj/releases?per_page=20";
// Links from the reply are only opened when they point into the project (the reply is data from the network).
inline constexpr const char* kTrustedPrefix = "https://github.com/wacker23/devil-dj/";
inline constexpr double kCheckIntervalSeconds = 24.0 * 60.0 * 60.0; // the automatic check: once a day

// A version "1.2.3", "v1.2.3" or "1.2.3-beta.2" (missing parts are 0). A pre-release sorts before its release.
struct Version
{
    int major = 0;
    int minor = 0;
    int patch = 0;
    juce::String pre; // "" for a release

    static std::optional<Version> parse(const juce::String& text);
    int compare(const Version& other) const; // < 0, 0, > 0
    bool operator<(const Version& other) const { return compare(other) < 0; }
    juce::String toString() const;
};

struct Release
{
    Version version;
    juce::String tag;         // "v1.0.0"
    juce::String title;       // the release's name (or the tag)
    juce::String notes;       // the release notes (Markdown), shortened
    juce::String pageUrl;     // the release page on GitHub
    juce::String downloadUrl; // the installer (Devil-DJ-*-setup.exe), else the release page
};

struct Result
{
    enum class Status
    {
        upToDate,   // the latest release is this version or older
        available,  // a newer release: see release
        noReleases, // the project has no published release yet (404)
        failed      // no connection, a refused or unreadable reply: see error
    };
    Status status = Status::failed;
    Release release;
    juce::String error;
};

// What a reply from the releases API means for this build (no network: tests feed it replies). The reply is one
// release (/releases/latest) or a list (/releases); from a list the newest non-draft release is taken. Pre-releases
// count only for a pre-release build (current.pre not empty).
Result evaluate(int httpStatus, const juce::String& body, const Version& current);

// The address to ask: the latest final release, or the release list for a pre-release build.
juce::String apiUrlFor(const Version& current);

// Is the automatic check due? (enabled, and never checked or last checked a day ago or more, or the clock moved back)
bool isDue(bool enabled, double nowSeconds, double lastCheckSeconds);

// The text for the "an update is available" dialog.
juce::String describe(const Release& release, const Version& current);

// One check on its own thread; the answer arrives on the message thread. Destroying the checker waits for a
// running check (a few seconds at most: the connection times out) and drops its answer.
class Checker
{
public:
    struct Reply
    {
        int status = 0;
        juce::String body;
    };
    using Fetch = std::function<Reply(const juce::String& url, const juce::String& userAgent)>;
    // How the answer reaches the message thread (default juce::MessageManager::callAsync; tests run it at once).
    using Post = std::function<void(std::function<void()>)>;

    Checker(Version current, Fetch fetch = {}, juce::String url = {}, Post post = {});
    ~Checker();

    // false when a check is already running (that one answers).
    bool start(std::function<void(const Result&)> onDone);
    bool running() const noexcept { return busy.load(); }
    const Version& currentVersion() const noexcept { return current; }

    static Reply httpFetch(const juce::String& url, const juce::String& userAgent);

private:
    Version current;
    Fetch fetch;
    juce::String url;
    Post post;
    std::thread thread;
    std::atomic<bool> busy{false};
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>>(true);
};

} // namespace devildj::app::updates
