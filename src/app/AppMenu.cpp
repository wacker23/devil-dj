#include "AppMenu.h"

#include "util/CrashHandler.h"
#include "util/Log.h"

#include <cmath>
#include <thread>

namespace devildj::app
{

AppMenu::AppMenu(juce::File logDir, bool debugMenu)
    : logDirectory(std::move(logDir))
    , showDebugMenu(debugMenu)
{
}

juce::StringArray AppMenu::getMenuBarNames()
{
    juce::StringArray names{TRANS("Decks"), TRANS("Mixer"), TRANS("Options")}; // P8-05: shown translated
    if (showDebugMenu)
        names.add("Debug");
    return names;
}

juce::PopupMenu AppMenu::getMenuForIndex(int topLevelMenuIndex, const juce::String& /*shownName*/)
{
    // P8-05: by index - the names on the bar are translated.
    static const char* const kMenus[] = {"Decks", "Mixer", "Options", "Debug"};
    const juce::String menuName = topLevelMenuIndex >= 0 && topLevelMenuIndex < 4 ? kMenus[topLevelMenuIndex] : "";
    juce::PopupMenu menu;
    if (menuName == "Decks")
    {
        menu.addItem(ImportFolder, TRANS("Add music folder to the library..."));
        menu.addItem(ImportPlaylist, TRANS("Import playlist (M3U / M3U8)..."));
        menu.addItem(ImportLibrary, TRANS("Import library from other software (XML)..."));
        menu.addItem(CheckMissing, TRANS("Check for missing files"));
        menu.addItem(Relocate, TRANS("Relocate missing files (search a folder)..."));
        menu.addSeparator();
        menu.addItem(LoadDeckA, TRANS("Load track to deck A..."));
        menu.addItem(LoadDeckB, TRANS("Load track to deck B..."));
        menu.addSeparator();
        menu.addItem(UnloadDeckA, TRANS("Unload deck A"));
        menu.addItem(UnloadDeckB, TRANS("Unload deck B"));
        menu.addSeparator();
        menu.addItem(KeyLockA, TRANS("Key lock deck A (Ctrl+W)"));
        menu.addItem(KeyLockB, TRANS("Key lock deck B (Ctrl+I)"));
        menu.addItem(ResetTempoA, TRANS("Reset tempo deck A"));
        menu.addItem(ResetTempoB, TRANS("Reset tempo deck B"));
        juce::PopupMenu ranges;
        ranges.addItem(TempoRange6, "+-6 %", true, tempoRange == 6.0);
        ranges.addItem(TempoRange10, "+-10 %", true, tempoRange == 10.0);
        ranges.addItem(TempoRange16, "+-16 %", true, tempoRange == 16.0);
        ranges.addItem(TempoRange50, "+-50 %", true, tempoRange == 50.0);
        menu.addSubMenu(TRANS("Tempo range"), ranges);
        // P3-05: how PAUSE stops, and the brake / spin-back times.
        juce::PopupMenu stops;
        const juce::String styles[] = {TRANS("Instantly"), TRANS("Vinyl brake"), TRANS("Spin-back")};
        for (int i = 0; i < 3; ++i)
            stops.addItem(PauseStyleFirst + i, TRANS("Pause:") + " " + styles[i], true, pauseStyle == i);
        stops.addSeparator();
        juce::PopupMenu brakeTimes, spinTimes;
        for (int i = 0; i < 5; ++i)
        {
            const auto name = juce::String(kStopTimes[i]) + " s";
            brakeTimes.addItem(BrakeTimeFirst + i, name, true, std::abs(brakeSeconds - kStopTimes[i]) < 1e-6);
            spinTimes.addItem(SpinTimeFirst + i, name, true, std::abs(spinBackSeconds - kStopTimes[i]) < 1e-6);
        }
        stops.addSubMenu(TRANS("Brake time (Ctrl+Shift+D / L)"), brakeTimes);
        stops.addSubMenu(TRANS("Spin-back time (Ctrl+Shift+F / ;)"), spinTimes);
        menu.addSubMenu(TRANS("Pause / stop"), stops);
        menu.addSeparator();
        menu.addItem(DebugOverlay, TRANS("Show status overlay (F12)"));
    }
    else if (menuName == "Mixer")
    {
        menu.addItem(Isolator, TRANS("Isolator EQ (both channels)"), true, isolator);
        juce::PopupMenu curves;
        curves.addItem(CurveSmooth, TRANS("Smooth (constant power)"), true, crossfaderCurve == 0);
        curves.addItem(CurveLinear, TRANS("Linear"), true, crossfaderCurve == 1);
        curves.addItem(CurveCut, TRANS("Cut (scratch)"), true, crossfaderCurve == 2);
        menu.addSubMenu(TRANS("Crossfader curve"), curves);
        for (int deck = 0; deck < 2; ++deck)
        {
            juce::PopupMenu sides;
            const juce::String names[] = {TRANS("A side"), TRANS("THRU (ignores the crossfader)"), TRANS("B side")};
            for (int a = 0; a < 3; ++a)
                sides.addItem(AssignFirst + deck * 3 + a, names[a], true, assign[deck] == a);
            menu.addSubMenu(TRANS("Crossfader assign deck") + " " + (deck == 0 ? "A" : "B"), sides);
        }
        juce::PopupMenu mix;
        const juce::String mixNames[] = {TRANS("Cue only"), TRANS("Mostly cue"), TRANS("Cue + master (both full)"), TRANS("Mostly master"),
                                               TRANS("Master only")};
        for (int i = 0; i < 5; ++i)
            mix.addItem(CueMixFirst + i, mixNames[i], true, cueMixIndex == i);
        menu.addSubMenu(TRANS("Headphone mix (cue / master)"), mix);
        // P3-17: the auto-transition (T).
        juce::PopupMenu transition;
        const int lengths[] = {8, 16, 32};
        for (int i = 0; i < 3; ++i)
            transition.addItem(TransitionBeatsFirst + i, juce::String(lengths[i]) + " " + TRANS("beats"), true,
                               transitionBeats == lengths[i]);
        transition.addSeparator();
        const juce::String styles[] = {TRANS("Blend (crossfader, low EQ swap)"), TRANS("With a filter sweep out"), TRANS("Ending on an echo out")};
        for (int i = 0; i < 3; ++i)
            transition.addItem(TransitionStyleFirst + i, styles[i], true, transitionStyle == i);
        menu.addSubMenu(TRANS("Auto-transition (T)"), transition);
        juce::PopupMenu level;
        for (int i = 0; i < 4; ++i)
            level.addItem(LevelFirst + i, i == 0 ? juce::String("0 dB") : juce::String(-6 * i) + " dB", true,
                          levelIndex == i);
        menu.addSubMenu(TRANS("Headphone level"), level);
        menu.addSeparator();
        menu.addItem(-1, TRANS("Crossfader: hold G / H to glide, Shift+G / Shift+H snap, B centre"), false);
        menu.addItem(-1, TRANS("Headphone CUE: Ctrl+E (A), Ctrl+O (B)"), false);
        menu.addItem(-1, TRANS("Kill low / mid / high: Ctrl+A/S/D (A), Ctrl+J/K/L (B)"), false);
        menu.addItem(-1, TRANS("Filter: hold Shift+3 / Shift+4 (A), Shift+9 / Shift+0 (B)"), false);
        menu.addItem(-1, TRANS("Filter reset: Shift+5 (A), Shift+- (B)"), false);
    }
    else if (menuName == "Options")
    {
        menu.addItem(AudioSettings, TRANS("Audio settings..."));
        menu.addSeparator();
        menu.addItem(BackupNow, TRANS("Back up library now..."));
        menu.addItem(RestoreBackup, TRANS("Restore library from a backup..."));
        menu.addItem(OpenBackups, TRANS("Open backups folder"));
        menu.addSeparator();
        menu.addItem(HighQualityResampling, TRANS("High-quality resampling (sinc)"), true, highQuality);
        menu.addItem(TouchMode, TRANS("Touch mode (larger controls)"), true, touchMode);
        // P8-05: the UI size.
        juce::PopupMenu sizes;
        for (int i = 0; i < 5; ++i)
        {
            const double scale = 1.0 + 0.25 * i;
            sizes.addItem(UiScaleFirst + i, juce::String(juce::roundToInt(100.0 * scale)) + " %", true,
                          std::abs(uiScale - scale) < 1e-3);
        }
        menu.addSubMenu(TRANS("UI size"), sizes);
        juce::PopupMenu themes; // P8-01
        themes.addItem(ThemeDark, TRANS("Dark (Graphite)"), true, theme == 0);
        themes.addItem(ThemeLight, TRANS("Light (for daylight)"), true, theme == 1);
        themes.addSeparator();
        themes.addItem(-1, TRANS("Applies the next time Devil-DJ starts"), false);
        menu.addSubMenu(TRANS("Theme"), themes);
        menu.addItem(FourDecks, TRANS("4 decks (C below A, D below B; Shift+Tab / Shift+Enter switch the hands)"), true,
                     fourDecks);
        juce::PopupMenu layout; // P3-23
        layout.addItem(LayoutHorizontal, TRANS("Waveforms across (one above the other)"), true, layoutWaves == 0);
        layout.addItem(LayoutVertical, TRANS("Waveforms upright (beside the mixer)"), true, layoutWaves == 1);
        layout.addSeparator();
        layout.addItem(LayoutBigBrowser, TRANS("Enlarged browser (Ctrl+B)"), true, layoutBigBrowser);
        layout.addItem(LayoutNextTrack, TRANS("Next Track panel (beside the browser)"), true, layoutNextTrack);
        menu.addSubMenu(TRANS("Layout"), layout);
        juce::PopupMenu spotify; // P4-20: playlists' track lists only; Spotify audio is never played
        spotify.addItem(SpotifyClientId, spotifyHasClientId ? TRANS("Client ID (set)...") : TRANS("Client ID (needed first)..."));
        spotify.addItem(SpotifySignIn, spotifySignedIn ? TRANS("Signed in - sign in again") : TRANS("Sign in (in your browser)"), spotifyHasClientId);
        spotify.addItem(SpotifySignOut, TRANS("Sign out"), spotifySignedIn);
        spotify.addSeparator();
        spotify.addItem(SpotifyImport, TRANS("Import playlists (matched to your own files)..."), spotifySignedIn);
        menu.addSubMenu(TRANS("Spotify"), spotify);
        juce::PopupMenu choices; // P6-11: what the Track Matcher learns from (kept on this computer)
        choices.addItem(ChoiceLogToggle, TRANS("Log my choices (for the personal ranker)"), true, choiceLogging);
        choices.addSeparator();
        choices.addItem(ChoiceLogExportCsv, TRANS("Export as CSV..."));
        choices.addItem(ChoiceLogExportJson, TRANS("Export as JSON..."));
        choices.addSeparator();
        choices.addItem(ChoiceLogDelete, TRANS("Delete the log..."));
        choices.addSeparator();
        choices.addItem(ChoiceLogCare, TRANS("What you care about (the personal ranker)..."));
        menu.addSubMenu(TRANS("Track Matcher log"), choices);
        menu.addSeparator();
        juce::PopupMenu keyMenu;
        keyMenu.addItem(KeyMusical, TRANS("Musical (Am, F#)"), true, keyNotation == 0);
        keyMenu.addItem(KeyCamelot, TRANS("Camelot (8A, 2B)"), true, keyNotation == 1);
        menu.addSubMenu(TRANS("Show keys as"), keyMenu);
        juce::PopupMenu gainMenu;
        gainMenu.addItem(AutoGainToggle, TRANS("Auto Gain: set the trim when a track loads"), true, autoGain);
        gainMenu.addSeparator();
        for (int i = 0; i < 4; ++i)
            gainMenu.addItem(AutoGainTargetFirst + i, TRANS("Target") + " " + juce::String(kAutoGainTargets[i]) + " LUFS", true,
                             autoGainTarget == kAutoGainTargets[i]);
        menu.addSubMenu(TRANS("Auto Gain"), gainMenu);
        juce::PopupMenu quantizeMenu;
        quantizeMenu.addItem(QuantizeToggle, TRANS("Quantize (` key)"), true, quantize);
        quantizeMenu.addSeparator();
        const juce::String names[] = {TRANS("1/8 beat"), TRANS("1/4 beat"), TRANS("1/2 beat"), TRANS("1 beat")};
        for (int i = 0; i < 4; ++i)
            quantizeMenu.addItem(QuantizeFirst + i, names[i], true, quantizeEighths == kQuantizeEighths[i]);
        menu.addSubMenu(TRANS("Quantize"), quantizeMenu);
        menu.addItem(KeySyncCompatible, TRANS("Key Sync: compatible keys too (smaller moves)"), true, keySyncCompatible);
        menu.addSeparator();
        menu.addItem(EditKeymap, TRANS("Edit keymap..."));
        menu.addItem(MidiLearn, TRANS("MIDI Learn (map a MIDI controller)..."));
        menu.addItem(Microphone, TRANS("Microphone (input, talkover, feedback reducer)..."));
        menu.addItem(MidiClock, TRANS("MIDI clock (tempo sync with a DAW or another app)..."));
        menu.addItem(OpenKeymapFolder, TRANS("Open keymap folder (keymap.json)"));
        menu.addItem(ReloadKeymap, TRANS("Reload keymap"));
        menu.addItem(KeyboardMap, TRANS("Keyboard map (or hold Ctrl + /)"));
        menu.addItem(TouchpadTip, TRANS("Touchpad and keyboard pads together..."));
        menu.addItem(SetupGuide, TRANS("Setup guide (sound, music, keys)..."));
        menu.addItem(UserGuide, TRANS("User guide (opens in your web browser)"));
        menu.addSeparator();
        if (availableUpdate.isNotEmpty())
            menu.addItem(DownloadUpdate, TRANS("Download Devil-DJ") + " " + availableUpdate + "...");
        menu.addItem(CheckUpdates, TRANS("Check for updates now"));
        menu.addItem(AutoUpdateCheck, TRANS("Check for updates automatically (once a day)"), true, autoUpdateCheck);
        menu.addItem(ReportProblem, TRANS("Report a problem (makes a zip for a GitHub issue)..."));
        menu.addSeparator();
        juce::PopupMenu soakMenu;
        soakMenu.addItem(Soak60, TRANS("Run for 60 minutes"));
        soakMenu.addItem(Soak5, TRANS("Run for 5 minutes"));
        soakMenu.addItem(SoakStop, TRANS("Stop soak test"));
        menu.addSubMenu(TRANS("Soak test (needs tracks on A and B)"), soakMenu);
    }
    else if (menuName == "Debug")
    {
        menu.addItem(DebugOverlay, "Debug overlay (F12)");
        menu.addItem(TestTone, "Test tone 440 Hz on/off");
        menu.addSeparator();
        menu.addItem(OpenLogFolder, "Open log folder");
        menu.addSeparator();
        menu.addItem(CrashUiThread, "Crash test (UI thread)");
        menu.addItem(CrashWorkerThread, "Crash test (worker thread)");
    }
    return menu;
}

void AppMenu::menuItemSelected(int menuItemID, int /*topLevelMenuIndex*/)
{
    if (menuItemID >= UiScaleFirst && menuItemID < UiScaleFirst + 5) // P8-05
    {
        if (onUiScale)
            onUiScale(1.0 + 0.25 * (menuItemID - UiScaleFirst));
        return;
    }
    if (menuItemID == ReportProblem) // P8-10
    {
        if (onReportProblem)
            onReportProblem();
        return;
    }
    if (menuItemID == CheckUpdates || menuItemID == AutoUpdateCheck || menuItemID == DownloadUpdate) // P8-08
    {
        if (menuItemID == CheckUpdates && onCheckForUpdates)
            onCheckForUpdates();
        else if (menuItemID == AutoUpdateCheck)
        {
            autoUpdateCheck = !autoUpdateCheck;
            if (onAutoUpdateCheck)
                onAutoUpdateCheck(autoUpdateCheck);
        }
        else if (menuItemID == DownloadUpdate && onDownloadUpdate)
            onDownloadUpdate();
        return;
    }
    if (menuItemID == ThemeDark || menuItemID == ThemeLight) // P8-01
    {
        if (onTheme)
            onTheme(menuItemID == ThemeLight ? 1 : 0);
        return;
    }
    if (menuItemID == QuantizeToggle || (menuItemID >= QuantizeFirst && menuItemID <= QuantizeLast))
    {
        if (menuItemID == QuantizeToggle)
            quantize = !quantize;
        else
            quantizeEighths = kQuantizeEighths[menuItemID - QuantizeFirst];
        if (onQuantize)
            onQuantize(quantize, quantizeEighths);
        return;
    }
    if (menuItemID >= TransitionBeatsFirst && menuItemID <= TransitionStyleLast)
    {
        if (menuItemID <= TransitionBeatsLast)
            transitionBeats = menuItemID == TransitionBeatsFirst ? 8 : menuItemID == TransitionBeatsFirst + 1 ? 16 : 32;
        else
            transitionStyle = menuItemID - TransitionStyleFirst;
        if (onTransition)
            onTransition(transitionBeats, transitionStyle);
        return;
    }
    if (menuItemID >= PauseStyleFirst && menuItemID <= SpinTimeLast)
    {
        if (menuItemID <= PauseStyleLast)
            pauseStyle = menuItemID - PauseStyleFirst;
        else if (menuItemID <= BrakeTimeLast)
            brakeSeconds = kStopTimes[menuItemID - BrakeTimeFirst];
        else
            spinBackSeconds = kStopTimes[menuItemID - SpinTimeFirst];
        if (onStopStyle)
            onStopStyle(pauseStyle, brakeSeconds, spinBackSeconds);
        return;
    }
    if (menuItemID >= AutoGainTargetFirst && menuItemID <= AutoGainTargetLast)
    {
        autoGainTarget = kAutoGainTargets[menuItemID - AutoGainTargetFirst];
        if (onAutoGain)
            onAutoGain(autoGain, autoGainTarget);
        return;
    }
    switch (menuItemID)
    {
        case AudioSettings:
            if (onAudioSettings)
                onAudioSettings();
            break;

        case ImportFolder:
            if (onImportFolder)
                onImportFolder();
            break;

        case ImportPlaylist:
            if (onImportPlaylist)
                onImportPlaylist();
            break;

        case ImportLibrary:
            if (onImportLibrary)
                onImportLibrary();
            break;

        case BackupNow:
            if (onBackupNow)
                onBackupNow();
            break;

        case RestoreBackup:
            if (onRestoreBackup)
                onRestoreBackup();
            break;

        case OpenBackups:
            if (onOpenBackups)
                onOpenBackups();
            break;

        case KeySyncCompatible:
            keySyncCompatible = !keySyncCompatible;
            if (onKeySyncCompatible)
                onKeySyncCompatible(keySyncCompatible);
            break;

        case AutoGainToggle:
            autoGain = !autoGain;
            if (onAutoGain)
                onAutoGain(autoGain, autoGainTarget);
            break;

        case KeyMusical:
        case KeyCamelot:
            keyNotation = menuItemID == KeyCamelot ? 1 : 0;
            if (onKeyNotation)
                onKeyNotation(keyNotation);
            break;

        case CheckMissing:
            if (onCheckMissing)
                onCheckMissing();
            break;

        case Relocate:
            if (onRelocate)
                onRelocate();
            break;

        case DebugOverlay:
            if (onToggleDebugOverlay)
                onToggleDebugOverlay();
            break;

        case LoadDeckA:
        case LoadDeckB:
            if (onLoadTrack)
                onLoadTrack(menuItemID == LoadDeckA ? 0 : 1);
            break;

        case UnloadDeckA:
        case UnloadDeckB:
            if (onUnloadTrack)
                onUnloadTrack(menuItemID == UnloadDeckA ? 0 : 1);
            break;

        case ResetTempoA:
        case ResetTempoB:
            if (onResetTempo)
                onResetTempo(menuItemID == ResetTempoA ? 0 : 1);
            break;

        case TempoRange6:
        case TempoRange10:
        case TempoRange16:
        case TempoRange50:
            tempoRange = menuItemID == TempoRange6    ? 6.0
                         : menuItemID == TempoRange10 ? 10.0
                         : menuItemID == TempoRange16 ? 16.0
                                                      : 50.0;
            if (onTempoRange)
                onTempoRange(tempoRange);
            break;

        case KeyLockA:
        case KeyLockB:
            if (onToggleKeyLock)
                onToggleKeyLock(menuItemID == KeyLockA ? 0 : 1);
            break;

        case CurveSmooth:
        case CurveLinear:
        case CurveCut:
            crossfaderCurve = menuItemID - CurveSmooth;
            if (onCrossfaderCurve)
                onCrossfaderCurve(crossfaderCurve);
            break;

        case Isolator:
            isolator = !isolator;
            if (onIsolator)
                onIsolator(isolator);
            break;

        case Soak60:
        case Soak5:
        case SoakStop:
            if (onSoakTest)
                onSoakTest(menuItemID == Soak60 ? 60.0 : menuItemID == Soak5 ? 5.0 : 0.0);
            break;

        case MidiClock:
            if (onMidiClock)
                onMidiClock();
            break;

        case Microphone:
            if (onMicrophone)
                onMicrophone();
            break;

        case MidiLearn:
            if (onMidiLearn)
                onMidiLearn();
            break;

        case EditKeymap:
            if (onEditKeymap)
                onEditKeymap();
            break;

        case FourDecks:
            fourDecks = !fourDecks;
            if (onFourDecks)
                onFourDecks(fourDecks);
            break;

        case UserGuide:
            if (onUserGuide)
                onUserGuide();
            break;

        case SetupGuide:
            if (onSetupGuide)
                onSetupGuide();
            break;

        case KeyboardMap:
            if (onKeyboardMap)
                onKeyboardMap();
            break;
        case TouchpadTip:
            if (onTouchpadTip)
                onTouchpadTip();
            break;

        case ReloadKeymap:
            if (onReloadKeymap)
                onReloadKeymap();
            break;

        case OpenKeymapFolder:
            if (onOpenKeymapFolder)
                onOpenKeymapFolder();
            break;

        case HighQualityResampling:
            highQuality = !highQuality;
            if (onHighQualityResampling)
                onHighQualityResampling(highQuality);
            break;

        case ChoiceLogToggle:
        case ChoiceLogExportCsv:
        case ChoiceLogExportJson:
        case ChoiceLogDelete:
        case ChoiceLogCare:
            if (onChoiceLog)
                onChoiceLog(menuItemID - ChoiceLogToggle);
            break;
        case SpotifyClientId:
        case SpotifySignIn:
        case SpotifySignOut:
        case SpotifyImport:
            if (onSpotify)
                onSpotify(menuItemID == SpotifyClientId ? 0 : menuItemID == SpotifySignIn ? 1 : menuItemID == SpotifySignOut ? 2 : 3);
            break;

        case LayoutNextTrack:
            layoutNextTrack = !layoutNextTrack;
            if (onNextTrackPanel)
                onNextTrackPanel(layoutNextTrack);
            break;

        case LayoutHorizontal:
        case LayoutVertical:
        case LayoutBigBrowser:
            if (menuItemID == LayoutBigBrowser)
                layoutBigBrowser = !layoutBigBrowser;
            else
                layoutWaves = menuItemID == LayoutVertical ? 1 : 0;
            if (onLayout)
                onLayout(layoutWaves, layoutBigBrowser);
            break;

        case TouchMode:
            touchMode = !touchMode;
            if (onTouchMode)
                onTouchMode(touchMode);
            break;

        case TestTone:
            if (onToggleTestTone)
                onToggleTestTone();
            break;

        case CrashUiThread:
            util::logWarning("Crash test requested (UI thread)");
            util::Log::flush();
            util::crashForTesting();

        case CrashWorkerThread:
            util::logWarning("Crash test requested (worker thread)");
            util::Log::flush();
            std::thread([] { util::crashForTesting(); }).detach();
            break;

        case OpenLogFolder:
            logDirectory.startAsProcess();
            break;

        default:
            if (menuItemID >= CueMixFirst && menuItemID <= CueMixLast)
            {
                cueMixIndex = menuItemID - CueMixFirst;
                if (onCueMix)
                    onCueMix(0.25 * cueMixIndex);
            }
            else if (menuItemID >= LevelFirst && menuItemID <= LevelLast)
            {
                levelIndex = menuItemID - LevelFirst;
                if (onHeadphoneLevel)
                    onHeadphoneLevel(-6.0 * levelIndex);
            }
            else if (menuItemID >= AssignFirst && menuItemID <= AssignLast)
            {
                const int deck = (menuItemID - AssignFirst) / 3;
                assign[deck] = (menuItemID - AssignFirst) % 3;
                if (onCrossfaderAssign)
                    onCrossfaderAssign(deck, assign[deck]);
            }
            break;
    }
}

} // namespace devildj::app
