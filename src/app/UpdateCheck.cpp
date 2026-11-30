#include "app/UpdateCheck.h"

#include <juce_events/juce_events.h>

namespace devildj::app::updates
{

std::optional<Version> Version::parse(const juce::String& text)
{
    auto s = text.trim();
    if (s.startsWithIgnoreCase("v"))
        s = s.substring(1);
    const auto core = s.upToFirstOccurrenceOf("-", false, false).upToFirstOccurrenceOf("+", false, false);
    const auto pre = s.contains("-") ? s.fromFirstOccurrenceOf("-", false, false).upToFirstOccurrenceOf("+", false, false) : juce::String();
    const auto parts = juce::StringArray::fromTokens(core, ".", "");
    if (parts.isEmpty() || parts.size() > 3)
        return std::nullopt;
    int numbers[3] = {0, 0, 0};
    for (int i = 0; i < parts.size(); ++i)
    {
        if (parts[i].isEmpty() || !parts[i].containsOnly("0123456789") || parts[i].length() > 6)
            return std::nullopt;
        numbers[i] = parts[i].getIntValue();
    }
    return Version{numbers[0], numbers[1], numbers[2], pre};
}

int Version::compare(const Version& other) const
{
    if (major != other.major)
        return major < other.major ? -1 : 1;
    if (minor != other.minor)
        return minor < other.minor ? -1 : 1;
    if (patch != other.patch)
        return patch < other.patch ? -1 : 1;
    if (pre == other.pre)
        return 0;
    if (pre.isEmpty())
        return 1; // 1.0.0 > 1.0.0-beta
    if (other.pre.isEmpty())
        return -1;
    // Pre-releases: dot-separated parts, numbers by value, words by text ("beta.2" < "beta.10" < "rc.1").
    const auto a = juce::StringArray::fromTokens(pre, ".", "");
    const auto b = juce::StringArray::fromTokens(other.pre, ".", "");
    for (int i = 0; i < std::min(a.size(), b.size()); ++i)
    {
        const bool an = a[i].containsOnly("0123456789") && a[i].isNotEmpty();
        const bool bn = b[i].containsOnly("0123456789") && b[i].isNotEmpty();
        if (an && bn)
        {
            if (a[i].getLargeIntValue() != b[i].getLargeIntValue())
                return a[i].getLargeIntValue() < b[i].getLargeIntValue() ? -1 : 1;
        }
        else if (an != bn)
            return an ? -1 : 1;
        else if (const int c = a[i].compare(b[i]); c != 0)
            return c < 0 ? -1 : 1;
    }
    return a.size() == b.size() ? 0 : (a.size() < b.size() ? -1 : 1);
}

juce::String Version::toString() const
{
    auto s = juce::String(major) + "." + juce::String(minor) + "." + juce::String(patch);
    if (pre.isNotEmpty())
        s << "-" << pre;
    return s;
}

namespace
{
bool trusted(const juce::String& url)
{
    return url.startsWith(kTrustedPrefix) && !url.containsAnyOf(" \"'<>\r\n");
}

juce::String shortened(juce::String notes)
{
    notes = notes.replace("\r\n", "\n").trim();
    constexpr int kMax = 600;
    if (notes.length() > kMax)
        notes = notes.substring(0, kMax).upToLastOccurrenceOf("\n", false, false).trimEnd() + "\n...";
    return notes;
}
} // namespace

Result evaluate(int httpStatus, const juce::String& body, const Version& current)
{
    Result r;
    if (httpStatus == 404)
    {
        r.status = Result::Status::noReleases;
        return r;
    }
    if (httpStatus != 200)
    {
        r.error = httpStatus == 0 ? juce::String("no connection to GitHub")
                                  : (httpStatus == 403 || httpStatus == 429 ? juce::String("GitHub refused the request (too many checks - try again later)")
                                                                            : "GitHub answered " + juce::String(httpStatus));
        return r;
    }
    auto json = juce::JSON::parse(body);
    const bool testing = current.pre.isNotEmpty(); // a pre-release build is offered pre-releases too
    if (const auto* list = json.getArray()) // /releases: the newest usable one
    {
        juce::var best;
        std::optional<Version> bestVersion;
        for (const auto& entry : *list)
        {
            if (!entry.isObject() || static_cast<bool>(entry["draft"]) || (!testing && static_cast<bool>(entry["prerelease"])))
                continue;
            const auto v = Version::parse(entry["tag_name"].toString());
            if (v && (!bestVersion || *bestVersion < *v))
            {
                best = entry;
                bestVersion = v;
            }
        }
        if (!bestVersion)
        {
            r.status = Result::Status::noReleases;
            return r;
        }
        json = best;
    }
    if (!json.isObject())
    {
        r.error = "the reply from GitHub couldn't be read";
        return r;
    }
    const auto tag = json["tag_name"].toString();
    const auto version = Version::parse(tag);
    if (!version)
    {
        r.error = "the latest release has no version number (" + tag.substring(0, 40) + ")";
        return r;
    }
    if (static_cast<bool>(json["draft"]) || (!testing && static_cast<bool>(json["prerelease"])) || !(current < *version))
    {
        r.status = Result::Status::upToDate;
        r.release.version = *version;
        r.release.tag = tag;
        return r;
    }

    Release& rel = r.release;
    rel.version = *version;
    rel.tag = tag;
    rel.title = json["name"].toString().trim();
    if (rel.title.isEmpty())
        rel.title = tag;
    rel.notes = shortened(json["body"].toString());
    const auto page = json["html_url"].toString();
    rel.pageUrl = trusted(page) ? page : juce::String(kTrustedPrefix) + "releases/latest";
    if (const auto* assets = json["assets"].getArray())
        for (const auto& asset : *assets)
        {
            const auto name = asset["name"].toString();
            const auto link = asset["browser_download_url"].toString();
            if (name.endsWithIgnoreCase("-setup.exe") && trusted(link))
            {
                rel.downloadUrl = link;
                break;
            }
        }
    if (rel.downloadUrl.isEmpty())
        rel.downloadUrl = rel.pageUrl;
    r.status = Result::Status::available;
    return r;
}

juce::String apiUrlFor(const Version& current)
{
    return current.pre.isNotEmpty() ? kReleasesApiUrl : kReleaseApiUrl;
}

bool isDue(bool enabled, double nowSeconds, double lastCheckSeconds)
{
    if (!enabled)
        return false;
    return lastCheckSeconds <= 0.0 || nowSeconds < lastCheckSeconds || nowSeconds - lastCheckSeconds >= kCheckIntervalSeconds;
}

juce::String describe(const Release& release, const Version& current)
{
    juce::String text;
    text << "Devil-DJ " << release.version.toString() << " is available (you have " << current.toString() << ").";
    if (release.title.isNotEmpty() && release.title != release.tag)
        text << "\n\n" << release.title;
    if (release.notes.isNotEmpty())
        text << "\n\n" << release.notes;
    text << "\n\nDownload opens the installer in your web browser. Close Devil-DJ before you run it - your library, "
            "settings and recordings stay.";
    return text;
}

Checker::Reply Checker::httpFetch(const juce::String& url, const juce::String& userAgent)
{
    Reply reply;
    const juce::URL target(url);
    if (target.isLocalFile()) // DEVILDJ_UPDATE_URL=file:///... (smoke tests)
    {
        const auto file = target.getLocalFile();
        reply.status = file.existsAsFile() ? 200 : 404;
        reply.body = file.loadFileAsString();
        return reply;
    }
    auto stream = target.createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                                               .withExtraHeaders("User-Agent: " + userAgent +
                                                                 "\r\nAccept: application/vnd.github+json")
                                               .withConnectionTimeoutMs(8000)
                                               .withStatusCode(&reply.status));
    if (stream != nullptr)
        reply.body = stream->readString();
    return reply;
}

Checker::Checker(Version currentVersion, Fetch f, juce::String address, Post p)
    : current(std::move(currentVersion))
    , fetch(f ? std::move(f) : Fetch(&Checker::httpFetch))
    , url(address.isNotEmpty() ? std::move(address)
                               : juce::SystemStats::getEnvironmentVariable("DEVILDJ_UPDATE_URL", apiUrlFor(current)))
    , post(p ? std::move(p) : Post([](std::function<void()> job) { juce::MessageManager::callAsync(std::move(job)); }))
{
}

Checker::~Checker()
{
    alive->store(false);
    if (thread.joinable())
        thread.join();
}

bool Checker::start(std::function<void(const Result&)> onDone)
{
    if (busy.exchange(true))
        return false;
    if (thread.joinable())
        thread.join(); // the last check (finished)
    thread = std::thread(
        [this, onDone = std::move(onDone), stillAlive = alive, deliver = post]
        {
            const auto reply = fetch(url, "Devil-DJ/" + current.toString());
            auto result = std::make_shared<Result>(evaluate(reply.status, reply.body, current));
            busy.store(false);
            if (!stillAlive->load())
                return;
            deliver(
                [onDone, result, stillAlive]
                {
                    if (stillAlive->load() && onDone)
                        onDone(*result);
                });
        });
    return true;
}

} // namespace devildj::app::updates
