#pragma once

#include <juce_core/juce_core.h>

// P8-10: crash reports, opt-in and sent by the person. The crash handler (util/CrashHandler, P0-10) leaves a
// minidump in the log folder. At the next start Devil-DJ asks whether to send a report: yes packs the dump, the
// crashed session's log and a short summary into a zip in Documents\Devil-DJ\Crash reports, shows it in Explorer
// and opens a pre-filled "new issue" page of the project on GitHub, where the person drags the zip in. Nothing is
// uploaded by the app.
namespace devildj::app::crash
{

inline constexpr const char* kNewIssueUrl = "https://github.com/wacker23/devil-dj/issues/new";
inline constexpr int kDumpsKept = 5; // older dumps are deleted at start

// The crash dumps in 'logDir' (devil-dj-crash-*.dmp), newest first.
juce::Array<juce::File> findDumps(const juce::File& logDir);

// The dumps written after 'handledUpToMs' (the newest one dealt with, ms since 1970), newest first.
juce::Array<juce::File> newDumps(const juce::File& logDir, juce::int64 handledUpToMs);

// Deletes all but the newest 'keep' dumps. Returns how many went.
int pruneDumps(const juce::File& logDir, int keep = kDumpsKept);

// The log of the session that wrote 'dump' (the log file that names it), else the newest log; may not exist.
juce::File logForDump(const juce::File& logDir, const juce::File& dump);

// The log text with the Windows user's folder (C:\Users\<name>) and name replaced, so the report doesn't carry them.
juce::String scrub(const juce::String& text, const juce::String& userHome, const juce::String& userName);

struct Info
{
    juce::String appVersion;
    juce::String os;
    juce::Time crashedAt; // the dump's time (or now, for a report without a crash)
};

// Writes the report zip: the dump (when given), the scrubbed log (when it exists) and report.txt.
juce::Result writeReport(const juce::File& zip, const juce::File& dump, const juce::File& log, const Info& info,
                         const juce::String& userHome, const juce::String& userName);

// The report's file name: devil-dj-crash-<yyyymmdd-hhmmss>.zip (or devil-dj-report-... without a crash).
juce::String reportName(const juce::Time& when, bool crashed);

// The pre-filled GitHub issue (title and body; no personal data: the version, Windows' name and the zip's name).
juce::URL issueUrl(const Info& info, const juce::String& zipName, bool crashed);

// What the start-up question says.
juce::String askText(const juce::Time& crashedAt, int crashes);

} // namespace devildj::app::crash
