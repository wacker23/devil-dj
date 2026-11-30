#include "app/CrashReport.h"

namespace devildj::app::crash
{

juce::Array<juce::File> findDumps(const juce::File& logDir)
{
    auto dumps = logDir.findChildFiles(juce::File::findFiles, false, "devil-dj-crash-*.dmp");
    std::sort(dumps.begin(), dumps.end(),
              [](const juce::File& a, const juce::File& b)
              {
                  const auto ta = a.getLastModificationTime().toMilliseconds();
                  const auto tb = b.getLastModificationTime().toMilliseconds();
                  return ta != tb ? ta > tb : a.getFileName() > b.getFileName();
              });
    return dumps;
}

juce::Array<juce::File> newDumps(const juce::File& logDir, juce::int64 handledUpToMs)
{
    juce::Array<juce::File> fresh;
    for (const auto& dump : findDumps(logDir))
        if (dump.getLastModificationTime().toMilliseconds() > handledUpToMs)
            fresh.add(dump);
    return fresh;
}

int pruneDumps(const juce::File& logDir, int keep)
{
    const auto dumps = findDumps(logDir);
    int removed = 0;
    for (int i = std::max(0, keep); i < dumps.size(); ++i)
        removed += dumps[i].deleteFile() ? 1 : 0;
    return removed;
}

juce::File logForDump(const juce::File& logDir, const juce::File& dump)
{
    auto logs = logDir.findChildFiles(juce::File::findFiles, false, "devil-dj*.log");
    std::sort(logs.begin(), logs.end(), [](const juce::File& a, const juce::File& b)
              { return a.getLastModificationTime() > b.getLastModificationTime(); });
    if (dump != juce::File())
        for (const auto& log : logs)
            if (log.getSize() < 64 * 1024 * 1024 && log.loadFileAsString().contains(dump.getFileName()))
                return log;
    return logs.isEmpty() ? juce::File() : logs[0];
}

juce::String scrub(const juce::String& text, const juce::String& userHome, const juce::String& userName)
{
    auto out = text;
    if (userHome.length() > 3)
    {
        out = out.replace(userHome, "%USERPROFILE%", true);
        out = out.replace(userHome.replaceCharacter('\\', '/'), "%USERPROFILE%", true);
    }
    if (userName.length() >= 3) // a very short name would hit ordinary words
        out = out.replace(userName, "<user>", true);
    return out;
}

juce::Result writeReport(const juce::File& zip, const juce::File& dump, const juce::File& log, const Info& info,
                         const juce::String& userHome, const juce::String& userName)
{
    juce::ZipFile::Builder builder;
    const bool withDump = dump.existsAsFile();
    if (withDump)
        builder.addFile(dump, 9, dump.getFileName());
    juce::String logText;
    if (log.existsAsFile())
    {
        logText = scrub(log.loadFileAsString(), userHome, userName);
        builder.addEntry(std::make_unique<juce::MemoryInputStream>(logText.toRawUTF8(), logText.getNumBytesAsUTF8(), true),
                         9, "devil-dj.log", juce::Time::getCurrentTime());
    }
    juce::String summary;
    summary << "Devil-DJ " << (withDump ? "crash report" : "problem report") << "\n"
            << "version: " << info.appVersion << "\n"
            << "windows: " << info.os << "\n"
            << (withDump ? "crashed: " : "made: ") << info.crashedAt.toISO8601(true) << "\n"
            << "files: " << (withDump ? dump.getFileName() + ", " : juce::String()) << (logText.isNotEmpty() ? "devil-dj.log, " : "")
            << "report.txt\n";
    builder.addEntry(std::make_unique<juce::MemoryInputStream>(summary.toRawUTF8(), summary.getNumBytesAsUTF8(), true), 9,
                     "report.txt", juce::Time::getCurrentTime());

    if (!zip.getParentDirectory().createDirectory())
        return juce::Result::fail("Can't make the folder " + zip.getParentDirectory().getFullPathName());
    const auto partial = zip.withFileExtension(".partial");
    bool written = false;
    {
        juce::FileOutputStream out(partial);
        if (out.openedOk())
        {
            out.setPosition(0);
            out.truncate();
            written = builder.writeToStream(out, nullptr) && out.getStatus().wasOk();
        }
    }
    if (!written || !partial.moveFileTo(zip))
    {
        partial.deleteFile();
        return juce::Result::fail("Can't write " + zip.getFullPathName());
    }
    return juce::Result::ok();
}

juce::String reportName(const juce::Time& when, bool crashed)
{
    return juce::String(crashed ? "devil-dj-crash-" : "devil-dj-report-") + when.formatted("%Y%m%d-%H%M%S") + ".zip";
}

juce::URL issueUrl(const Info& info, const juce::String& zipName, bool crashed)
{
    const juce::String title = crashed ? "Crash in Devil-DJ " + info.appVersion : "Problem in Devil-DJ " + info.appVersion;
    juce::String body;
    body << "**Devil-DJ** " << info.appVersion << " on " << info.os << "\n\n"
         << "**What were you doing when it happened?**\n\n\n\n"
         << "**The report:** drag `" << zipName << "` (Explorer has it open) into this box, then press Create.\n";
    return juce::URL(kNewIssueUrl).withParameter("title", title).withParameter("body", body);
}

juce::String askText(const juce::Time& crashedAt, int crashes)
{
    juce::String text;
    text << "Devil-DJ closed unexpectedly " << (crashes > 1 ? juce::String(crashes) + " times, the last on " : juce::String("on "))
         << crashedAt.formatted("%d %b %Y at %H:%M") << ".\n\n"
         << "Sending a report helps fix it. Devil-DJ makes a zip with the crash file and that session's log, shows it in "
            "Explorer and opens a new issue on GitHub, where you drag the zip in (you need a GitHub account). Nothing is "
            "sent unless you post it.\n\n"
            "The log names the tracks you loaded; your Windows user name is taken out. The crash file holds part of what "
            "Devil-DJ had in memory. You can open the zip and look before you send it.";
    return text;
}

} // namespace devildj::app::crash
