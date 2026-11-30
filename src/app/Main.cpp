#include "AppMenu.h"
#include "DataDir.h"
#include "AudioSettingsWindow.h"
#include "LibraryBackup.h"
#include "MainComponent.h"
#include "MainWindow.h"
#include "Settings.h"
#include "SettingsKeys.h"
#include "OnboardingWizard.h"
#include "StartupTimer.h"
#include "TouchpadCheck.h"
#include "CrashReport.h"
#include "UpdateCheck.h"

#include "engine/AudioDeviceService.h"
#include "engine/AudioEngine.h"
#include "engine/BufferRegistry.h"
#include "engine/CueDevice.h"
#include "engine/TrackLoader.h"
#include "beatmaker/ProjectFile.h"
#include "library/Database.h"
#include "util/CrashHandler.h"
#include "util/Log.h"
#include "ui/GraphiteLookAndFeel.h"
#include "ui/Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <algorithm>
#include <filesystem>
#include <memory>

namespace devildj::app
{
constexpr float kTouchScale = 1.25f; // P3-21: touch mode's scale


namespace
{
// A one-off job on its own low-priority thread (library backups).
class Worker final : public juce::Thread
{
public:
    Worker(const juce::String& name, std::function<void()> j)
        : juce::Thread(name)
        , job(std::move(j))
    {
    }
    ~Worker() override { stopThread(60000); } // a backup of a big library can take a few seconds
    void run() override { job(); }

private:
    std::function<void()> job;
};

#if JUCE_DEBUG
constexpr bool kDebugBuild = true;
#else
constexpr bool kDebugBuild = false;
#endif
} // namespace

class DevilDJApplication final : public juce::JUCEApplication
{
public:
    DevilDJApplication() = default;

    const juce::String getApplicationName() override { return JUCE_APPLICATION_NAME_STRING; }
    const juce::String getApplicationVersion() override { return JUCE_APPLICATION_VERSION_STRING; }
    bool moreThanOneInstanceAllowed() override { return false; }

    void initialise(const juce::String& commandLine) override
    {
        startup::mark("process to initialise");
        startDiagnostics();

        // A restore staged last time (Options > Restore library from a backup...) goes in before anything reads
        // the library or the settings (P2-11).
        const auto restored = backup::applyPendingRestore(libraryFile(), Settings::defaultFile());
        if (restored.isNotEmpty())
            util::logInfo("{}", restored.toStdString());
        // P8-04: a damaged library is moved aside and the newest good backup takes its place.
        const auto recovered = backup::recoverDamaged(libraryFile(), backup::defaultFolder());

        settings = std::make_unique<Settings>();
        startup::mark("settings");
        util::logInfo("Settings: {}", settings->getFile().getFullPathName().toStdString());
        // P8-01: the theme goes in before any component exists, so every file's colours follow it.
        ui::theme::apply(settings->get(keys::theme) == 1 ? ui::theme::Mode::Light : ui::theme::Mode::Dark);
        lookAndFeel.refresh();
        juce::LookAndFeel::setDefaultLookAndFeel(&lookAndFeel);

        startAudio();
        startup::mark("audio");
        const juce::String libraryProblem = openLibrary();
        startup::mark("library open");

        auto content = std::make_unique<MainComponent>(*engine, *audio, *loader, *registry, database.get(),
                                                       libraryProblem);
        mainComponent = content.get();
        startup::mark("main component");
        mainWindow = std::make_unique<MainWindow>(getApplicationName(), *settings, std::move(content));
        startup::mark("window");
        mainComponent->grabKeyboardFocus();
        if (pendingAudioNotice.isNotEmpty())
            mainComponent->showNotice(std::exchange(pendingAudioNotice, {}));
        if (const juce::File folder(settings->get(keys::browserFolder)); folder.isDirectory())
            mainComponent->browser().setFolder(folder);
        mainComponent->browser().onFolderChanged = [this](const juce::File& folder)
        { settings->set(keys::browserFolder, folder.getFullPathName()); };
        mainComponent->libraryView().setColumnLayout(settings->get(keys::libraryColumns));
        mainComponent->libraryView().onColumnLayoutChanged = [this](const juce::String& layout)
        { settings->set(keys::libraryColumns, layout); };

        const bool showDebugMenu =
            kDebugBuild || commandLine.contains("--debug-menu") || settings->get(keys::showDebugMenu);
        menu = std::make_unique<AppMenu>(logDirectory(), showDebugMenu);
        menu->onImportFolder = [this] { mainComponent->importToLibrary({}); };
        menu->onBackupNow = [this] { backupNow(); };
        menu->onRestoreBackup = [this] { chooseRestore(); };
        menu->onOpenBackups = [] { backup::defaultFolder().createDirectory(); backup::defaultFolder().startAsProcess(); };
        const bool camelot = settings->get(keys::keyNotation) == 1;
        menu->setKeyNotation(camelot ? 1 : 0);
        mainComponent->setKeyNotation(camelot ? util::KeyNotation::Camelot : util::KeyNotation::Musical);
        menu->setQuantize(settings->get(keys::quantize), settings->get(keys::quantizeEighths));
        mainComponent->setQuantize(settings->get(keys::quantize), settings->get(keys::quantizeEighths) / 8.0);
        menu->onQuantize = [this](bool on, int eighths)
        {
            settings->set(keys::quantize, on);
            settings->set(keys::quantizeEighths, eighths);
            mainComponent->setQuantize(on, eighths / 8.0);
        };
        mainComponent->onQuantizeChanged = [this](bool on, double beats)
        {
            const int eighths = static_cast<int>(std::lround(beats * 8.0));
            settings->set(keys::quantize, on);
            settings->set(keys::quantizeEighths, eighths);
            menu->setQuantize(on, eighths);
        };
        // The mixer as it was left (P2 follow-up).
        {
            const double cueMix = std::clamp(settings->get(keys::headphoneMix), 0.0, 1.0);
            const double level = std::clamp(settings->get(keys::headphoneLevelDb), -100.0, 6.0);
            const int curve = settings->get(keys::crossfaderCurve), assignA = settings->get(keys::crossfaderAssignA),
                      assignB = settings->get(keys::crossfaderAssignB);
            mainComponent->setCueMix(cueMix);
            mainComponent->setHeadphoneLevel(level);
            mainComponent->setCrossfaderCurve(std::clamp(curve, 0, 2));
            mainComponent->setCrossfaderAssign(0, std::clamp(assignA, 0, 2));
            mainComponent->setCrossfaderAssign(1, std::clamp(assignB, 0, 2));
            mainComponent->setCrossfaderAssign(2, std::clamp(settings->get(keys::crossfaderAssignC), 0, 2)); // P7-01
            mainComponent->setCrossfaderAssign(3, std::clamp(settings->get(keys::crossfaderAssignD), 0, 2));
            menu->setMixerState(cueMix, level, curve, assignA, assignB);
        }
        {
            const int style = std::clamp(settings->get(keys::pauseStyle), 0, 2);
            const double brake = std::clamp(settings->get(keys::brakeSeconds), 0.05, 10.0);
            const double spin = std::clamp(settings->get(keys::spinBackSeconds), 0.1, 10.0);
            menu->setStopStyle(style, brake, spin);
            mainComponent->setStopStyle(style, brake, spin);
        }
        menu->onStopStyle = [this](int style, double brake, double spin)
        {
            settings->set(keys::pauseStyle, style);
            settings->set(keys::brakeSeconds, brake);
            settings->set(keys::spinBackSeconds, spin);
            mainComponent->setStopStyle(style, brake, spin);
        };
        mainComponent->setColorFx(settings->get(keys::colorFx)); // P3-10
        mainComponent->onColorFxChanged = [this](int type) { settings->set(keys::colorFx, type); };
        mainComponent->setPadFxPresets(settings->get(keys::padFxPresets)); // P3-12
        mainComponent->setSequences(settings->get(keys::sequences));       // P3-15
        {
            const int beats = settings->get(keys::transitionBeats), style = std::clamp(settings->get(keys::transitionStyle), 0, 2);
            menu->setTransition(beats, style);
            mainComponent->setTransitionSettings(beats, style);
        }
        mainComponent->setAutomixSettings({settings->get(keys::automixRepeat), settings->get(keys::automixRandom),
                                           settings->get(keys::automixBeats), std::clamp(settings->get(keys::automixStyle), 0, 2),
                                           settings->get(keys::automixSmart)});
        mainComponent->onAutomixSettingsChanged = [this](const ui::AutomixPanel::Settings& s)
        {
            settings->set(keys::automixRepeat, s.repeat);
            settings->set(keys::automixRandom, s.random);
            settings->set(keys::automixBeats, s.beats);
            settings->set(keys::automixStyle, s.style);
            settings->set(keys::automixSmart, s.smart);
        };
        menu->onTransition = [this](int beats, int style)
        {
            settings->set(keys::transitionBeats, beats);
            settings->set(keys::transitionStyle, style);
            mainComponent->setTransitionSettings(beats, style);
        };
        mainComponent->setRecorderSettings({settings->get(keys::recordFlac), settings->get(keys::recordHeadphones),
                                            settings->get(keys::recordAutoStart), settings->get(keys::recordAutoSplit)});
        mainComponent->onRecorderSettingsChanged = [this](const ui::RecorderPanel::Settings& s)
        {
            settings->set(keys::recordFlac, s.flac);
            settings->set(keys::recordHeadphones, s.headphones);
            settings->set(keys::recordAutoStart, s.autoStart);
            settings->set(keys::recordAutoSplit, s.autoSplit);
        };
        mainComponent->onSequencesChanged = [this](const juce::String& json) { settings->set(keys::sequences, json); };
        mainComponent->onPadFxPresetsChanged = [this](const juce::String& json)
        { settings->set(keys::padFxPresets, json); };
        menu->setKeySyncCompatible(settings->get(keys::keySyncCompatible));
        mainComponent->setKeySyncCompatible(settings->get(keys::keySyncCompatible));
        menu->onKeySyncCompatible = [this](bool on)
        {
            settings->set(keys::keySyncCompatible, on);
            mainComponent->setKeySyncCompatible(on);
        };
        menu->setAutoGain(settings->get(keys::autoGain), settings->get(keys::autoGainTarget));
        mainComponent->setAutoGain(settings->get(keys::autoGain), settings->get(keys::autoGainTarget));
        menu->onAutoGain = [this](bool on, int target)
        {
            settings->set(keys::autoGain, on);
            settings->set(keys::autoGainTarget, target);
            mainComponent->setAutoGain(on, target);
        };
        menu->onKeyNotation = [this](int notation)
        {
            settings->set(keys::keyNotation, notation);
            mainComponent->setKeyNotation(notation == 1 ? util::KeyNotation::Camelot : util::KeyNotation::Musical);
        };
        menu->onImportPlaylist = [this] { mainComponent->importPlaylistFile(); };
        menu->onImportLibrary = [this] { mainComponent->importOtherLibrary(); };
        menu->onCheckMissing = [this] { mainComponent->checkMissingFiles(false); };
        menu->onRelocate = [this] { mainComponent->relocateMissingFiles(); };
        menu->onAudioSettings = [this] { showAudioSettingsWindow(*audio, *engine, audioCallbacks(), mainWindow.get()); };
        menu->onSetupGuide = [this] { showSetupGuide(false); }; // P8-02
        menu->onUserGuide = [this] { openUserGuide(); };        // P8-09
        // P8-05: the UI size (at once).
        menu->setUiScale(settings->get(keys::uiScale));
        menu->onUiScale = [this](double scale)
        {
            settings->set(keys::uiScale, scale);
            menu->setUiScale(scale);
            applyUiScale();
        };
        menu->setTheme(settings->get(keys::theme));
        menu->onTheme = [this](int t)
        {
            settings->set(keys::theme, t);
            menu->setTheme(t);
            mainComponent->showNotice(TRANS("Theme saved - it applies the next time Devil-DJ starts."));
        };
        // P8-08: updates from the project's GitHub releases.
        menu->setAutoUpdateCheck(settings->get(keys::checkForUpdates));
        menu->onAutoUpdateCheck = [this](bool on) { settings->set(keys::checkForUpdates, on); };
        menu->onCheckForUpdates = [this] { checkForUpdates(true); };
        menu->onReportProblem = [this] { reportProblem(); }; // P8-10
        menu->onDownloadUpdate = [this]
        {
            if (foundUpdate)
                showUpdate(*foundUpdate);
        };
        menu->onToggleDebugOverlay = [this] { mainComponent->toggleDebugOverlay(); };
        menu->onToggleTestTone = [this] { mainComponent->toggleTestTone(); };
        menu->onLoadTrack = [this](int deck) { mainComponent->chooseTrackForDeck(static_cast<engine::DeckId>(deck)); };
        menu->onUnloadTrack = [this](int deck) { mainComponent->unloadDeck(static_cast<engine::DeckId>(deck)); };
        menu->onResetTempo = [this](int deck) { mainComponent->resetTempo(static_cast<engine::DeckId>(deck)); };
        menu->onTempoRange = [this](double range) { mainComponent->setTempoRange(range); };
        menu->onHighQualityResampling = [this](bool on) { mainComponent->setHighQualityResampling(on); };
        // Touch mode (P3-21): the whole UI scaled up, so every control is a bigger target.
        {
            const bool touch = settings->get(keys::touchMode);
            menu->setTouchMode(touch);
            applyUiScale(); // P8-05: the UI size x touch mode
        }
        {
            const int waves = std::clamp(settings->get(keys::waveLayout), 0, 1);
            const bool big = settings->get(keys::browserBig);
            menu->setLayout(waves, big);
            mainComponent->onLayoutChanged = [this](int w, bool b)
            {
                settings->set(keys::waveLayout, w);
                settings->set(keys::browserBig, b);
                menu->setLayout(w, b);
            };
            mainComponent->setLayout(waves, big);
        }
        menu->onLayout = [this](int waves, bool big) { mainComponent->setLayout(waves, big); };
        menu->setNextTrackPanel(settings->get(keys::nextTrackPanel));
        mainComponent->setNextTrackPanel(settings->get(keys::nextTrackPanel));
        // Spotify (P4-20).
        mainComponent->setSpotifyApp(settings->get(keys::spotifyClientId), settings->get(keys::spotifyRedirectPort));
        menu->onSpotify = [this](int op) { mainComponent->spotifyMenu(op); };
        mainComponent->onSpotifyClientIdChanged = [this](const juce::String& id) { settings->set(keys::spotifyClientId, id); };
        mainComponent->onSpotifyStateChanged = [this]
        {
            menu->setSpotifyState(mainComponent->spotifyHasClientId(), mainComponent->spotifySignedIn());
            menu->menuItemsChanged();
        };
        menu->setSpotifyState(mainComponent->spotifyHasClientId(), mainComponent->spotifySignedIn());
        // P6-11: the choice log - on / off kept in the settings; export / delete in the app.
        mainComponent->setChoiceLogging(settings->get(keys::logChoices));
        menu->setChoiceLogging(settings->get(keys::logChoices));
        menu->onChoiceLog = [this](int op)
        {
            if (op == 0)
            {
                const bool on = !settings->get(keys::logChoices);
                settings->set(keys::logChoices, on);
                mainComponent->setChoiceLogging(on);
                menu->setChoiceLogging(on);
                menu->menuItemsChanged();
                return;
            }
            mainComponent->choiceLogMenu(op);
        };
        menu->onNextTrackPanel = [this](bool show)
        {
            settings->set(keys::nextTrackPanel, show);
            mainComponent->setNextTrackPanel(show);
        };
        // Microphone (P7-03): the input reopens if it was in use; MIC itself starts off.
        {
            MicSettings mic;
            mic.enabled = settings->get(keys::micEnabled);
            mic.device = settings->get(keys::micDevice);
            mic.channel = std::max(0, settings->get(keys::micChannel));
            mic.talkoverDepthDb = static_cast<float>(std::clamp(settings->get(keys::micTalkoverDepthDb), -40.0, 0.0));
            mic.feedbackReducer = settings->get(keys::micFeedbackReducer);
            mainComponent->setMicSettings(mic);
        }
        mainComponent->onMicSettingsChanged = [this](const MicSettings& mic)
        {
            settings->set(keys::micEnabled, mic.enabled);
            settings->set(keys::micDevice, mic.device);
            settings->set(keys::micChannel, mic.channel);
            settings->set(keys::micTalkoverDepthDb, static_cast<double>(mic.talkoverDepthDb));
            settings->set(keys::micFeedbackReducer, mic.feedbackReducer);
        };
        menu->onMicrophone = [this] { mainComponent->showMicSettings(); };
        // MIDI clock (P7-05).
        {
            MidiClockSettings clock;
            clock.mode = static_cast<MidiClockSettings::Mode>(std::clamp(settings->get(keys::midiClockMode), 0, 2));
            clock.output = settings->get(keys::midiClockOutput);
            clock.offsetMs = std::clamp(settings->get(keys::midiClockOffsetMs), -100.0, 100.0);
            clock.followDecks = settings->get(keys::midiClockFollowDecks);
            mainComponent->setMidiClockSettings(clock);
        }
        mainComponent->onMidiClockSettingsChanged = [this](const MidiClockSettings& clock)
        {
            settings->set(keys::midiClockMode, static_cast<int>(clock.mode));
            settings->set(keys::midiClockOutput, clock.output);
            settings->set(keys::midiClockOffsetMs, clock.offsetMs);
            settings->set(keys::midiClockFollowDecks, clock.followDecks);
        };
        menu->onMidiClock = [this] { mainComponent->showMidiClock(); };
        // MIDI Learn (P7-02).
        mainComponent->setMidiMapping(settings->get(keys::midiMapping).toStdString());
        mainComponent->onMidiMappingChanged = [this](const std::string& json)
        { settings->set(keys::midiMapping, juce::String::fromUTF8(json.c_str())); };
        menu->onMidiLearn = [this] { mainComponent->editMidi(); };
        // 4-deck mode (P7-01).
        menu->setFourDecks(settings->get(keys::fourDecks));
        mainComponent->setFourDecks(settings->get(keys::fourDecks));
        mainComponent->onFourDecksChanged = [this](bool on)
        {
            settings->set(keys::fourDecks, on);
            menu->setFourDecks(on);
        };
        menu->onFourDecks = [this](bool on) { mainComponent->setFourDecks(on); };
        menu->onTouchMode = [this](bool on)
        {
            settings->set(keys::touchMode, on);
            applyUiScale();
        };
        menu->onReloadKeymap = [this] { mainComponent->reloadKeymap(); };
        menu->onEditKeymap = [this] { mainComponent->editKeymap(); };
        menu->onTouchpadTip = [this] { showTouchpadTip(false); };
        menu->onKeyboardMap = [this] { mainComponent->showKeyboardMap(); };
        menu->onSoakTest = [this](double minutes)
        {
            if (minutes <= 0.0)
                mainComponent->stopSoak();
            else
                mainComponent->startSoak(minutes, false);
        };
        startSoakFromCommandLine(commandLine);
        importFromCommandLine(commandLine);
        openFilesFromCommandLine(commandLine); // P8-06
        menu->onOpenKeymapFolder = [this] { mainComponent->openKeymapFolder(); };
        menu->onToggleKeyLock = [this](int deck) { mainComponent->toggleKeyLock(static_cast<engine::DeckId>(deck)); };
        menu->onIsolator = [this](bool on) { mainComponent->setIsolator(on); };
        menu->onCrossfaderCurve = [this](int curve) { mainComponent->setCrossfaderCurve(curve); };
        menu->onCrossfaderAssign = [this](int deck, int assign) { mainComponent->setCrossfaderAssign(deck, assign); };
        menu->onCueMix = [this](double mix) { mainComponent->setCueMix(mix); };
        menu->onHeadphoneLevel = [this](double db) { mainComponent->setHeadphoneLevel(db); };
        mainWindow->setMenuBar(menu.get());

        if (restored.isNotEmpty())
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "Library restored", restored);
        if (recovered.isNotEmpty())
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "The library was damaged", recovered);
        startAutomaticBackup();
        startup::mark("initialised");
        // Not for unattended runs (a soak test or an import from the command line).
        const bool unattended = commandLine.contains("--soak") || commandLine.contains("--import");
        // P8-02: the setup guide on a fresh install (an empty library); a library that already has tracks is set up.
        bool guide = false;
        if (!unattended && !settings->get(keys::onboardingDone))
        {
            guide = mainComponent->libraryTrackCount() == 0;
            settings->set(keys::onboardingDone, true); // shown once, however it is closed
        }
        if (!unattended)
            offerCrashReport(); // P8-10
        if (!unattended && updates::isDue(settings->get(keys::checkForUpdates),
                                          static_cast<double>(juce::Time::currentTimeMillis()) / 1000.0,
                                          settings->get(keys::lastUpdateCheck)))
            juce::Timer::callAfterDelay(5000, [this] { checkForUpdates(false); }); // P8-08: after the start settles
        if (guide)
            juce::Timer::callAfterDelay(600, [this] { showSetupGuide(true); });
        else if (!unattended && touchpad::showAtStart(touchpad::readSensitivity(), settings->get(keys::touchpadTipDismissed)))
            juce::Timer::callAfterDelay(1500, [this] { showTouchpadTip(true); });
    }

    // P8-08: ask GitHub for the latest release. The automatic check (manual = false) only leaves a notice and the
    // Options > Download item, so nothing pops up during a set; Check for updates now answers in a dialog.
    void checkForUpdates(bool manual)
    {
        if (updateChecker == nullptr)
            updateChecker = std::make_unique<updates::Checker>(
                updates::Version::parse(JUCE_APPLICATION_VERSION_STRING).value_or(updates::Version{}));
        const bool started = updateChecker->start(
            [this, manual](const updates::Result& r)
            {
                if (settings == nullptr || mainComponent == nullptr)
                    return;
                using S = updates::Result::Status;
                if (r.status != S::failed)
                    settings->set(keys::lastUpdateCheck, static_cast<double>(juce::Time::currentTimeMillis()) / 1000.0);
                const auto current = updateChecker->currentVersion().toString();
                switch (r.status)
                {
                    case S::available:
                    {
                        const auto version = r.release.version.toString();
                        util::logInfo("Updates: {} is available (this is {})", version.toStdString(), current.toStdString());
                        foundUpdate = r.release;
                        menu->setAvailableUpdate(version);
                        menu->menuItemsChanged();
                        if (manual)
                            showUpdate(r.release);
                        else if (version != settings->get(keys::skippedUpdate))
                            mainComponent->showNotice("Devil-DJ " + version + " is available - Options > Download Devil-DJ " + version);
                        break;
                    }
                    case S::upToDate:
                        if (manual)
                            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "Updates",
                                                                   "You have the latest version of Devil-DJ (" + current + ").");
                        break;
                    case S::noReleases:
                        if (manual)
                            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "Updates",
                                                                   "No version of Devil-DJ has been published on GitHub yet. "
                                                                   "You have " + current + ".");
                        break;
                    case S::failed:
                        util::logWarning("Updates: the check failed: {}", r.error.toStdString());
                        if (manual)
                            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Updates",
                                                                   "Devil-DJ couldn't check for updates: " + r.error + ".");
                        break;
                }
            });
        if (!started && manual)
            mainComponent->showNotice(TRANS("Already checking for updates..."));
    }

    // P8-10: after a crash, ask (once per crash) whether to send a report; old dumps beyond the newest few go.
    void offerCrashReport()
    {
        const auto dir = logDirectory();
        crash::pruneDumps(dir);
        const auto fresh = crash::newDumps(dir, static_cast<juce::int64>(settings->get(keys::crashHandledUpTo)));
        if (fresh.isEmpty())
            return;
        const auto newest = fresh[0];
        settings->set(keys::crashHandledUpTo, static_cast<double>(newest.getLastModificationTime().toMilliseconds()));
        util::logInfo("Crash reports: {} new crash file(s), the newest {}", fresh.size(), newest.getFileName().toStdString());
        if (!settings->get(keys::askCrashReports))
            return;
        const int crashes = fresh.size();
        juce::Timer::callAfterDelay(2500, [this, newest, crashes]
        {
            juce::AlertWindow::showAsync(juce::MessageBoxOptions()
                                             .withIconType(juce::MessageBoxIconType::WarningIcon)
                                             .withTitle("Devil-DJ closed unexpectedly")
                                             .withMessage(crash::askText(newest.getLastModificationTime(), crashes))
                                             .withButton("Send a report...")
                                             .withButton("Don't ask again")
                                             .withButton("Not now"),
                                         [this, newest](int button)
                                         {
                                             if (button == 1)
                                                 sendReport(newest);
                                             else if (button == 2 && settings != nullptr)
                                                 settings->set(keys::askCrashReports, false);
                                         });
        });
    }

    // P8-10: Options > Report a problem - the newest crash file (if any) and this session's log.
    void reportProblem()
    {
        const auto dumps = crash::findDumps(logDirectory());
        sendReport(dumps.isEmpty() ? juce::File() : dumps[0], logDirectory().getChildFile("devil-dj.log"));
    }

    // P8-10: the zip in Documents\Devil-DJ\Crash reports, shown in Explorer, and the pre-filled GitHub issue.
    void sendReport(const juce::File& dump, juce::File log = {})
    {
        const bool crashed = dump.existsAsFile();
        if (log == juce::File())
            log = crash::logForDump(logDirectory(), dump);
        const crash::Info info{getApplicationVersion(), juce::SystemStats::getOperatingSystemName(),
                               crashed ? dump.getLastModificationTime() : juce::Time::getCurrentTime()};
        const auto zip = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                             .getChildFile("Devil-DJ/Crash reports")
                             .getChildFile(crash::reportName(info.crashedAt, crashed));
        const auto written = crash::writeReport(zip, dump, log, info,
                                                juce::File::getSpecialLocation(juce::File::userHomeDirectory).getFullPathName(),
                                                juce::SystemStats::getLogonName());
        if (written.failed())
        {
            util::logWarning("Crash reports: {}", written.getErrorMessage().toStdString());
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Report",
                                                   "Devil-DJ couldn't make the report: " + written.getErrorMessage());
            return;
        }
        util::logInfo("Crash reports: wrote {}", zip.getFileName().toStdString());
        zip.revealToUser();
        crash::issueUrl(info, zip.getFileName(), crashed).launchInDefaultBrowser();
    }

    // P8-08: the newer version - Download (opens the installer in the browser), Skip this version, or Later.
    void showUpdate(const updates::Release& release)
    {
        const auto current = updateChecker != nullptr ? updateChecker->currentVersion() : updates::Version{};
        juce::AlertWindow::showAsync(juce::MessageBoxOptions()
                                         .withIconType(juce::MessageBoxIconType::InfoIcon)
                                         .withTitle("Update available")
                                         .withMessage(updates::describe(release, current))
                                         .withButton("Download")
                                         .withButton("Skip this version")
                                         .withButton("Later"),
                                     [this, release](int button)
                                     {
                                         if (button == 1)
                                             juce::URL(release.downloadUrl).launchInDefaultBrowser();
                                         else if (button == 2 && settings != nullptr)
                                             settings->set(keys::skippedUpdate, release.version.toString());
                                     });
    }

    // P8-09: the user guide - installed next to the exe (user-guide\index.html); in a build from source, the
    // generated pages under build\installer, else the Markdown in docs\user-guide.
    void openUserGuide()
    {
        const auto exeDir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
        juce::File guide = exeDir.getChildFile("user-guide/index.html");
        for (auto dir = exeDir; !guide.existsAsFile() && dir.getParentDirectory() != dir; dir = dir.getParentDirectory())
        {
            if (const auto built = dir.getChildFile("installer/user-guide/index.html"); built.existsAsFile())
                guide = built;
            else if (const auto source = dir.getChildFile("docs/user-guide/README.md"); source.existsAsFile())
                guide = source;
        }
        if (!guide.existsAsFile() || !guide.startAsProcess())
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "User guide",
                                                   "The user guide isn't installed with this copy of Devil-DJ.");
    }

    // P8-05: the whole UI's size - the chosen UI size, x 1.25 in touch mode.
    void applyUiScale()
    {
        const double size = std::clamp(settings->get(keys::uiScale), 1.0, 2.0);
        const float scale = static_cast<float>(size) * (settings->get(keys::touchMode) ? kTouchScale : 1.0f);
        juce::Desktop::getInstance().setGlobalScaleFactor(scale);
        util::logInfo("UI scale: {:.2f}", scale);
    }

    // The audio settings page's hooks (Options > Audio settings and the setup guide's Sound step).
    AudioSettingsComponent::Callbacks audioCallbacks()
    {
        AudioSettingsComponent::Callbacks callbacks;
        callbacks.getLayout = [this] { return currentLayout(); };
        callbacks.setLayout = [this](engine::OutputLayout layout) { applyOutputLayout(layout, true); };
        callbacks.cueDevice = cueDevice.get();
        callbacks.setCueDevice = [this](const juce::String& name)
        {
            settings->set(keys::cueDevice, name);
            return openCueDevice();
        };
        return callbacks;
    }

    // P8-02: the first-run wizard (Options > Setup guide). After it on a first run, the touchpad tip if it applies.
    void showSetupGuide(bool firstRun)
    {
        if (setupGuide != nullptr)
        {
            setupGuide->toFront(true);
            return;
        }
        OnboardingWizard::Hooks hooks;
        hooks.makeAudioSettings = [this] { return std::make_unique<AudioSettingsComponent>(*audio, *engine, audioCallbacks()); };
        hooks.importFolder = [this](const juce::File& folder) { mainComponent->importToLibrary({folder}); };
        hooks.chooseFolder = [this] { mainComponent->importToLibrary({}); }; // asks for a folder
        hooks.libraryStatus = [this] { return mainComponent->librarySummary(); };
        hooks.bindings = mainComponent->keyBindings();
        hooks.onFinished = [this, firstRun]
        {
            if (auto* window = setupGuide != nullptr ? setupGuide->findParentComponentOfClass<juce::DialogWindow>() : nullptr)
                window->exitModalState(0);
            if (firstRun && touchpad::showAtStart(touchpad::readSensitivity(), settings->get(keys::touchpadTipDismissed)))
                juce::Timer::callAfterDelay(500, [this] { showTouchpadTip(true); });
        };
        auto* wizard = new OnboardingWizard(std::move(hooks));
        setupGuide = wizard;
        juce::DialogWindow::LaunchOptions options;
        options.content.setOwned(wizard);
        options.dialogTitle = "Devil-DJ setup";
        options.componentToCentreAround = mainWindow.get();
        options.dialogBackgroundColour = ::devildj::ui::theme::ground;
        options.escapeKeyTriggersCloseButton = true;
        options.useNativeTitleBar = true;
        options.resizable = false;
        options.launchAsync();
    }
    juce::Component::SafePointer<OnboardingWizard> setupGuide;

    // Windows mutes a precision touchpad for a moment after each key press, so it seems dead while pads are played
    // from the keyboard. Said once at start (until "Don't show again") and from Options at any time.
    void showTouchpadTip(bool atStart)
    {
        if (mainWindow == nullptr)
            return;
        const auto sensitivity = touchpad::readSensitivity();
        const bool muted = touchpad::mutesWhileTyping(sensitivity);
        auto* box = new juce::AlertWindow("Touchpad and keyboard pads", touchpad::tipText(sensitivity),
                                          juce::MessageBoxIconType::InfoIcon, mainWindow.get());
        constexpr int kOk = 0, kOpenSettings = 1, kDontShow = 2;
        if (muted)
            box->addButton("Open touchpad settings", kOpenSettings);
        if (atStart)
            box->addButton("Don't show again", kDontShow);
        box->addButton("OK", kOk, juce::KeyPress(juce::KeyPress::returnKey), juce::KeyPress(juce::KeyPress::escapeKey));
        box->enterModalState(true, juce::ModalCallbackFunction::create(
                                       [this](int result)
                                       {
                                           if (result == kOpenSettings)
                                               juce::Process::openDocument(touchpad::kSettingsUri, {});
                                           else if (result == kDontShow && settings != nullptr)
                                               settings->set(keys::touchpadTipDismissed, true);
                                       }),
                             true);
    }

    // P2-11: once a day, in the background, a backup into the backups folder (the newest 7 automatic ones kept).
    void startAutomaticBackup()
    {
        if (database == nullptr)
            return;
        settings->save();
        auto* db = database.get();
        const auto settingsFile = settings->getFile();
        backupThread = std::make_unique<Worker>(
            "Library backup",
            [db, settingsFile]
            {
                juce::String error;
                const auto zip = backup::runAutomatic(*db, settingsFile, backup::defaultFolder(),
                                                      juce::Time::getCurrentTime(), &error);
                if (zip != juce::File())
                    util::logInfo("Library backup: {}", zip.getFullPathName().toStdString());
                else if (error.isNotEmpty())
                    util::logWarning("Library backup failed: {}", error.toStdString());
            });
        backupThread->startThread(juce::Thread::Priority::low);
    }

    bool backupBusy() const { return backupThread != nullptr && backupThread->isThreadRunning(); }

    void tellUser(const juce::String& text)
    {
        juce::MessageManager::callAsync(
            [this, text]
            {
                if (mainComponent != nullptr)
                    mainComponent->libraryView().setStatus(text);
            });
    }

    void backupNow()
    {
        if (database == nullptr || backupBusy())
            return;
        const auto folder = backup::defaultFolder();
        folder.createDirectory();
        fileChooser = std::make_unique<juce::FileChooser>(
            "Back up the library to",
            folder.getChildFile("backup-" + juce::Time::getCurrentTime().formatted("%Y%m%d-%H%M%S") + ".zip"), "*.zip");
        fileChooser->launchAsync(
            juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
            [this](const juce::FileChooser& fc)
            {
                auto zip = fc.getResult();
                if (zip == juce::File() || database == nullptr || backupBusy())
                    return;
                if (!zip.hasFileExtension(".zip"))
                    zip = zip.withFileExtension(".zip");
                settings->save();
                auto* db = database.get();
                const auto settingsFile = settings->getFile();
                tellUser("Backing up the library...");
                backupThread = std::make_unique<Worker>(
                    "Library backup",
                    [this, db, settingsFile, zip]
                    {
                        const auto r = backup::create(*db, settingsFile, zip);
                        util::logInfo("Library backup to {}: {}", zip.getFullPathName().toStdString(),
                                      r.wasOk() ? "done" : r.getErrorMessage().toStdString());
                        tellUser(r.wasOk() ? "Backed up to " + zip.getFullPathName()
                                           : "Backup failed: " + r.getErrorMessage());
                    });
                backupThread->startThread(juce::Thread::Priority::low);
            });
    }

    void chooseRestore()
    {
        if (backupBusy())
            return;
        fileChooser = std::make_unique<juce::FileChooser>("Restore the library from a backup", backup::defaultFolder(),
                                                          "*.zip");
        fileChooser->launchAsync(
            juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& fc)
            {
                const auto zip = fc.getResult();
                if (!zip.existsAsFile() || backupBusy())
                    return;
                tellUser("Checking " + zip.getFileName() + "...");
                const auto settingsFile = settings->getFile();
                backupThread = std::make_unique<Worker>(
                    "Library restore",
                    [this, zip, settingsFile]
                    {
                        const auto r = backup::stageRestore(zip, libraryFile(), settingsFile);
                        util::logInfo("Library restore from {}: {}", zip.getFullPathName().toStdString(),
                                      r.wasOk() ? "staged" : r.getErrorMessage().toStdString());
                        juce::MessageManager::callAsync(
                            [r, zip]
                            {
                                if (r.failed())
                                {
                                    juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                                                                           "Can't restore", r.getErrorMessage());
                                    return;
                                }
                                juce::AlertWindow::showOkCancelBox(
                                    juce::MessageBoxIconType::QuestionIcon, "Restore the library",
                                    zip.getFileName() + " is ready. Devil-DJ restores it the next time it starts "
                                                        "(your current library is kept as a copy).\n\nQuit now?",
                                    "Quit now", "Later", nullptr,
                                    juce::ModalCallbackFunction::create(
                                        [](int result)
                                        {
                                            if (result == 1)
                                                juce::JUCEApplication::getInstance()->systemRequestedQuit();
                                        }));
                            });
                    });
                backupThread->startThread(juce::Thread::Priority::low);
            });
    }

    void shutdown() override
    {
        saveMixerState();
        updateChecker = nullptr; // P8-08: waits for a running check (it times out) and drops its answer
        if (mainWindow != nullptr)
            mainWindow->setMenuBar(nullptr);
        backupThread = nullptr; // waits for a running backup before the library closes
        fileChooser = nullptr;
        mainWindow = nullptr; // also destroys mainComponent (and stops a running import)
        mainComponent = nullptr;
        database = nullptr; // runs the queued writes, then closes the library
        menu = nullptr;
        loader = nullptr; // cancels and waits for running loads
        if (audio != nullptr)
            audio->setAudioCallback(nullptr); // stop calling the engine before it goes away
        cueDevice = nullptr; // its callback reads the engine's buffer
        audio = nullptr;
        engine = nullptr;
        registry = nullptr; // frees all track buffers (nothing uses them any more)
        settings = nullptr;
        juce::LookAndFeel::setDefaultLookAndFeel(nullptr);

        util::logInfo("Devil-DJ shut down cleanly");
        util::Log::stop();
    }

    void systemRequestedQuit() override { quit(); }

    // --soak=MIN [--soak-silent] [--soak-quit] [--soak-driver=NAME] [--soak-buffer=N] [--soak-tracks="a.mp3|b.mp3"]
    // (P1-20)
    void startSoakFromCommandLine(const juce::String& commandLine)
    {
        const auto args = juce::StringArray::fromTokens(commandLine, true);
        double minutes = 0.0;
        bool silent = false, quit = false;
        int buffer = 0;
        juce::String driver;
        juce::StringArray tracks;
        for (auto arg : args)
        {
            arg = arg.unquoted();
            if (arg.startsWith("--soak="))
                minutes = arg.fromFirstOccurrenceOf("=", false, false).getDoubleValue();
            else if (arg == "--soak-silent")
                silent = true;
            else if (arg.startsWith("--soak-driver="))
                driver = arg.fromFirstOccurrenceOf("=", false, false).unquoted();
            else if (arg.startsWith("--soak-buffer="))
                buffer = arg.fromFirstOccurrenceOf("=", false, false).getIntValue();
            else if (arg == "--soak-quit")
                quit = true;
            else if (arg.startsWith("--soak-tracks="))
                tracks =
                    juce::StringArray::fromTokens(arg.fromFirstOccurrenceOf("=", false, false).unquoted(), "|", "");
        }
        if (minutes <= 0.0)
            return;
        if (driver.isNotEmpty()) // e.g. "Windows Audio (Low Latency Mode)"; saved like a settings change
            if (const auto error = audio->setDeviceType(driver); error.isNotEmpty())
                util::logWarning("Soak test: driver {} not available: {}", driver.toStdString(), error.toStdString());
        if (buffer > 0) // saved like a change on the settings page
            if (const auto error = audio->setBufferSize(buffer); error.isNotEmpty())
                util::logWarning("Soak test: buffer {} not available: {}", buffer, error.toStdString());
        // P8-03: four tracks play four decks (4-deck mode).
        const int decks = tracks.size() >= 4 ? 4 : 2;
        if (decks == 4 && !mainComponent->fourDeckMode())
            mainComponent->setFourDecks(true);
        for (int d = 0; d < std::min(decks, tracks.size()); ++d)
            mainComponent->loadFile(static_cast<engine::DeckId>(d), juce::File(tracks[d]));
        util::logInfo("Soak test requested on the command line: {} min, {} decks", minutes, decks);
        mainComponent->startSoakWhenLoaded(minutes, silent, quit, decks);
    }

    // --import="C:\Music\Folder" (P2-04): adds a folder (or file) to the library at start, like IMPORT.
    void importFromCommandLine(const juce::String& commandLine)
    {
        juce::Array<juce::File> inputs;
        for (auto arg : juce::StringArray::fromTokens(commandLine, true))
        {
            arg = arg.unquoted();
            if (arg.startsWith("--import="))
                if (const juce::File f(arg.fromFirstOccurrenceOf("=", false, false).unquoted()); f.exists())
                    inputs.add(f);
        }
        if (!inputs.isEmpty())
            mainComponent->importToLibrary(inputs);
    }

    void anotherInstanceStarted(const juce::String& commandLine) override
    {
        if (mainWindow != nullptr)
            mainWindow->toFront(true);
        openFilesFromCommandLine(commandLine); // a .ddjbeat double-clicked while the app runs
    }

    // P8-06: files Explorer hands over ("Devil-DJ.exe" "C:\...\song.ddjbeat"): a Beat Maker project opens.
    void openFilesFromCommandLine(const juce::String& commandLine)
    {
        if (mainComponent == nullptr)
            return;
        for (auto arg : juce::StringArray::fromTokens(commandLine, true))
        {
            arg = arg.unquoted();
            if (arg.startsWith("-"))
                continue;
            if (const juce::File f(arg); juce::File::isAbsolutePath(arg) && f.existsAsFile() &&
                                          f.hasFileExtension(beatmaker::kFileExtension))
                mainComponent->openBeatProject(f);
        }
    }

private:
    // %LOCALAPPDATA%\Devil-DJ\logs: log files and crash dumps (ARCHITECTURE §8).
    static juce::File logDirectory()
    {
        return juce::File::getSpecialLocation(juce::File::windowsLocalAppData)
            .getChildFile("Devil-DJ")
            .getChildFile("logs");
    }

    void startDiagnostics()
    {
        const auto dir = std::filesystem::path(logDirectory().getFullPathName().toWideCharPointer());

        util::LogOptions logOptions;
        logOptions.directory = dir;
        const bool logging = util::Log::start(logOptions);
        const bool crashHandler = util::installCrashHandler({dir});

        util::logInfo("Devil-DJ {} starting ({} build, {})", getApplicationVersion().toStdString(),
                      kDebugBuild ? "Debug" : "Release", juce::SystemStats::getOperatingSystemName().toStdString());
        if (!logging || !crashHandler)
            util::logWarning("Diagnostics incomplete: log={} crashHandler={}", logging, crashHandler);
    }

    // The library (ARCHITECTURE §8): %APPDATA%\Devil-DJ\library.db. Returns a problem to show, or empty.
    static juce::File libraryFile()
    {
        return appDataDir().getChildFile("library.db"); // P8-03: or the test profile's
    }

    juce::String openLibrary()
    {
        const auto file = libraryFile();
        auto opened = library::Database::open(std::filesystem::path(file.getFullPathName().toWideCharPointer()));
        if (!opened)
        {
            util::logError("Library: can't open {}: {}", file.getFullPathName().toStdString(), opened.error());
            return juce::String::fromUTF8(opened.error().c_str());
        }
        database = std::move(opened).value();
        util::logInfo("Library: {} (schema {})", file.getFullPathName().toStdString(), database->schemaVersion());
        return {};
    }

    // Opens the saved audio device (or the default one) and saves the user's choice whenever it changes.
    void startAudio()
    {
        engine = std::make_unique<engine::AudioEngine>();
        audio = std::make_unique<engine::AudioDeviceService>();
        audio->onNotice = [this](const juce::String& message) // P8-04
        {
            if (mainComponent != nullptr)
                mainComponent->showNotice(message);
            else
                pendingAudioNotice = message; // at start, before the window exists
        };
        audio->initialise(settings->get(keys::audioDeviceState));
        cueDevice = std::make_unique<engine::CueDevice>(*audio, engine->separateCueOutput());
        applyOutputLayout(currentLayout(), false);
        audio->setAudioCallback(engine.get());
        registry = std::make_unique<engine::BufferRegistry>();
        engine::TrackLoader::Options loaderOptions;
        loaderOptions.waveformCache = MainComponent::cacheFolder(); // P2-17
        loader = std::make_unique<engine::TrackLoader>(*engine, *registry, loaderOptions);
        audio->onDeviceChanged = [this]
        {
            // P8-04: on a fallback device (the chosen one unplugged) the state isn't the owner's choice.
            if (const auto state = audio->getStateXml(); state.isNotEmpty() && !audio->onFallbackDevice())
                settings->set(keys::audioDeviceState, state);
            // Another master device (or driver): the headphone device follows.
            if (currentLayout() == engine::OutputLayout::SeparateCueDevice)
                openCueDevice();
            // P7-03: a new output device drops the mic input; open it again (once - a failing one doesn't loop).
            if (!reopeningMic && settings->get(keys::micEnabled) && audio->getMicInputDevice().isEmpty())
            {
                reopeningMic = true;
                audio->setMicInput(settings->get(keys::micDevice), std::max(0, settings->get(keys::micChannel)));
                reopeningMic = false;
            }
        };
    }

    bool reopeningMic = false; // P7-03
    juce::String pendingAudioNotice; // P8-04

    engine::OutputLayout currentLayout() const
    {
        const int value = settings->get(keys::outputLayout);
        if (value < 0 || value >= engine::kNumOutputLayouts)
            return engine::OutputLayout::StereoMaster;
        return static_cast<engine::OutputLayout>(value);
    }

    // Tells the engine, opens the outputs the layout needs, optionally saves the choice.
    void applyOutputLayout(engine::OutputLayout layout, bool save)
    {
        if (save)
            settings->set(keys::outputLayout, static_cast<int>(layout));
        engine->send(engine::SetOutputLayout{layout});
        if (const auto error = audio->setOutputChannelCount(engine::outputChannelsFor(layout)); error.isNotEmpty())
            util::logWarning("Audio: {}", error.toStdString());
        util::logInfo("Audio: output layout {}", engine::outputLayoutName(layout));
        if (layout == engine::OutputLayout::SeparateCueDevice)
            openCueDevice();
        else if (cueDevice != nullptr)
            cueDevice->close();
    }

    // The mixer as it is now (knobs and menus both), for the next start.
    void saveMixerState()
    {
        if (engine == nullptr || settings == nullptr)
            return;
        const auto& s = engine->readState();
        if (s.blockCounter == 0) // the engine never ran (no sound card): it holds no choices of the user's
            return;
        settings->set(keys::headphoneMix, static_cast<double>(s.cueMix));
        settings->set(keys::headphoneLevelDb, static_cast<double>(s.headphoneLevelDb));
        settings->set(keys::crossfaderCurve, static_cast<int>(s.crossfaderCurve));
        settings->set(keys::crossfaderAssignA, static_cast<int>(s.channels[0].crossfaderAssign));
        settings->set(keys::crossfaderAssignB, static_cast<int>(s.channels[1].crossfaderAssign));
        settings->set(keys::crossfaderAssignC, static_cast<int>(s.channels[2].crossfaderAssign));
        settings->set(keys::crossfaderAssignD, static_cast<int>(s.channels[3].crossfaderAssign));
    }

    // P2-25: the saved headphone device, or the first other output of the driver. Error, or empty.
    juce::String openCueDevice()
    {
        if (cueDevice == nullptr)
            return "no audio";
        auto name = settings->get(keys::cueDevice);
        const auto available = cueDevice->availableDevices();
        if (!available.contains(name))
            name = available.isEmpty() ? juce::String() : available[0];
        const auto error = cueDevice->open(name);
        if (error.isNotEmpty())
            util::logWarning("Audio: headphone device: {}", error.toStdString());
        return error;
    }

    ui::GraphiteLookAndFeel lookAndFeel; // P8-01
    std::unique_ptr<Settings> settings;
    std::unique_ptr<engine::AudioEngine> engine;
    std::unique_ptr<engine::AudioDeviceService> audio;
    std::unique_ptr<engine::CueDevice> cueDevice; // P2-25; before the engine goes (it reads the engine's buffer)
    std::unique_ptr<engine::BufferRegistry> registry;
    std::unique_ptr<engine::TrackLoader> loader;
    std::unique_ptr<library::Database> database;
    std::unique_ptr<juce::Thread> backupThread;
    std::unique_ptr<juce::FileChooser> fileChooser;
    std::unique_ptr<MainWindow> mainWindow;
    std::unique_ptr<AppMenu> menu;
    std::unique_ptr<updates::Checker> updateChecker; // P8-08
    std::optional<updates::Release> foundUpdate;
    MainComponent* mainComponent = nullptr; // owned by mainWindow
};

} // namespace devildj::app

START_JUCE_APPLICATION(devildj::app::DevilDJApplication)
