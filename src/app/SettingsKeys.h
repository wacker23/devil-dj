#pragma once

#include "Settings.h"

// Every app setting, with its type and default. Add new keys here (one place, so defaults are testable).
namespace devildj::app::keys
{

// Main window size/position as written by juce::ResizableWindow::getWindowStateAsString(). Empty = centre.
inline const SettingKey<juce::String> mainWindowState{"mainWindowState", {}};

// Audio device choice (type, device, sample rate, buffer size) as written by AudioDeviceService::getStateXml().
// Empty = use the system default device.
inline const SettingKey<juce::String> audioDeviceState{"audioDeviceState", {}};

// Output layout (engine::OutputLayout): 0 = stereo master only, 1 = 4-channel (cue on 3/4), 2 = split mono,
// 3 = the cue on a separate headphone device (P2-25).
inline const SettingKey<int> outputLayout{"outputLayout", 0};

// P2-25: the headphone device for layout 3 (a device name of the main driver). Empty = the first other one.
inline const SettingKey<juce::String> cueDevice{"cueDevice", {}};

// The mixer as it was left (saved when the app closes, from the engine, so knobs and menus both count):
// headphone mix 0 = cue only (the default: the headphones prepare the next track) .. 1 = master only, headphone
// level dB, crossfader curve (0 smooth, 1 linear, 2 cut), each deck's crossfader side (0 A, 1 THRU, 2 B).
inline const SettingKey<double> headphoneMix{"headphoneMix", 0.0};
inline const SettingKey<double> headphoneLevelDb{"headphoneLevelDb", 0.0};
inline const SettingKey<int> crossfaderCurve{"crossfaderCurve", 0};
inline const SettingKey<int> crossfaderAssignA{"crossfaderAssignA", 0};
inline const SettingKey<int> crossfaderAssignB{"crossfaderAssignB", 2};

// Show the Debug menu (crash tests, log folder) in Release builds too. Debug builds always show it.
inline const SettingKey<bool> showDebugMenu{"showDebugMenu", false};

// P7-02: the MIDI mapping (MidiMap JSON; empty = none).
inline const SettingKey<juce::String> midiMapping{"midiMapping", ""};

// P7-03: the microphone - its input (open while micEnabled; the MIC button itself always starts off), talkover
// depth and the feedback reducer.
inline const SettingKey<bool> micEnabled{"micEnabled", false};
inline const SettingKey<juce::String> micDevice{"micDevice", ""};
inline const SettingKey<int> micChannel{"micChannel", 0};
inline const SettingKey<double> micTalkoverDepthDb{"micTalkoverDepthDb", -12.0};
inline const SettingKey<bool> micFeedbackReducer{"micFeedbackReducer", true};

// P7-05: MIDI clock - 0 off, 1 send, 2 follow; the output (a device name), the offset and Start / Stop with the decks.
inline const SettingKey<int> midiClockMode{"midiClockMode", 0};
inline const SettingKey<juce::String> midiClockOutput{"midiClockOutput", ""};
inline const SettingKey<double> midiClockOffsetMs{"midiClockOffsetMs", 0.0};
inline const SettingKey<bool> midiClockFollowDecks{"midiClockFollowDecks", true};

// P7-01: 4-deck mode (off: the 2-deck app) and the crossfader sides of channels C and D (0 A, 1 THRU, 2 B).
inline const SettingKey<bool> fourDecks{"fourDecks", false};
inline const SettingKey<int> crossfaderAssignC{"crossfaderAssignC", 0};
inline const SettingKey<int> crossfaderAssignD{"crossfaderAssignD", 2};

// The touchpad tip at start ("Don't show again"): Windows mutes the touchpad while keys are pressed.
inline const SettingKey<bool> touchpadTipDismissed{"touchpadTipDismissed", false};
// P8-02: the first-run setup guide was shown (or the library already had tracks when this build first ran).
inline const SettingKey<bool> onboardingDone{"onboardingDone", false};
// P8-05: the UI size (1 = 100 %; touch mode adds 25 %). The app is English only (owner, 2026-11-30).
inline const SettingKey<double> uiScale{"uiScale", 1.0};
// P8-01: the theme (0 = dark Graphite, 1 = light). Read at start, before the UI is built.
inline const SettingKey<int> theme{"theme", 0};
// P8-08: the automatic update check (once a day, against the project's GitHub releases), when it last ran (Unix
// seconds) and a version the owner chose to skip ("" = none).
inline const SettingKey<bool> checkForUpdates{"checkForUpdates", true};
inline const SettingKey<double> lastUpdateCheck{"lastUpdateCheck", 0.0};
inline const SettingKey<juce::String> skippedUpdate{"skippedUpdate", ""};
// P8-10: ask at start to send a report after a crash, and the newest crash dump dealt with (ms since 1970).
inline const SettingKey<bool> askCrashReports{"askCrashReports", true};
inline const SettingKey<double> crashHandledUpTo{"crashHandledUpTo", 0.0};

// Folder shown in the temporary file browser (P1-18). Empty = the Music folder.
inline const SettingKey<juce::String> browserFolder{"browserFolder", {}};

// Library track table columns (P2-04): order, widths, hidden columns and sort, as written by
// juce::TableHeaderComponent::toString(). Empty = the default layout.
inline const SettingKey<juce::String> libraryColumns{"libraryColumns", {}};

// How keys are shown (P2-15): 0 = musical ("F#m"), 1 = Camelot ("11A").
inline const SettingKey<int> keyNotation{"keyNotation", 0};

// Auto Gain (P2-16): a deck's trim is set when a track loads so it plays at the target loudness (LUFS).
inline const SettingKey<bool> autoGain{"autoGain", true};
inline const SettingKey<int> autoGainTarget{"autoGainTarget", -10};

// Quantize (P2-20): on / off and the resolution in eighths of a beat (1 = 1/8, 2 = 1/4, 4 = 1/2, 8 = 1 beat).
inline const SettingKey<bool> quantize{"quantize", false};
inline const SettingKey<int> quantizeEighths{"quantizeEighths", 8};

// Key Sync (P2-22): also accept keys compatible with the master's (a step round the Camelot wheel), not only its
// own Camelot number - smaller moves.
inline const SettingKey<bool> keySyncCompatible{"keySyncCompatible", false};
// P3-05: how PAUSE stops a playing deck (0 instantly, 1 vinyl brake, 2 spin-back) and the stop times in seconds.
inline const SettingKey<int> pauseStyle{"pauseStyle", 0};
// P3-10: what the FILTER knobs do (dsp::fx::ColorFx::Type: 0 filter, 1 space, 2 dub echo, 3 noise, 4 crush, 5 pitch).
inline const SettingKey<int> colorFx{"colorFx", 0};
// P3-12: the Pad FX presets (JSON; empty = the defaults).
inline const SettingKey<juce::String> padFxPresets{"padFxPresets", {}};
// P3-15: the sampler's sequences (JSON).
inline const SettingKey<juce::String> sequences{"sequences", {}};
// P3-16: the recorder's options.
inline const SettingKey<bool> recordFlac{"recordFlac", false};
inline const SettingKey<bool> recordHeadphones{"recordHeadphones", false};
inline const SettingKey<bool> recordAutoStart{"recordAutoStart", false};
inline const SettingKey<bool> recordAutoSplit{"recordAutoSplit", false};
// P3-17: the auto-transition's length in beats (8 / 16 / 32) and style (0 blend, 1 filter sweep, 2 echo out).
inline const SettingKey<int> transitionBeats{"transitionBeats", 16};
inline const SettingKey<int> transitionStyle{"transitionStyle", 0};
// P3-18: Automix's options.
inline const SettingKey<bool> automixRepeat{"automixRepeat", false};
inline const SettingKey<bool> automixRandom{"automixRandom", false};
inline const SettingKey<int> automixBeats{"automixBeats", 16};
inline const SettingKey<int> automixStyle{"automixStyle", 0};
inline const SettingKey<bool> automixSmart{"automixSmart", false}; // P3-25
// P3-21: touch mode (everything 1.25x: larger targets for fingers).
inline const SettingKey<bool> touchMode{"touchMode", false};
// P3-23: the layout - waveforms 0 across / 1 upright - and the enlarged browser.
inline const SettingKey<int> waveLayout{"waveLayout", 0};
inline const SettingKey<bool> browserBig{"browserBig", false};
// P3-24: the Next Track panel beside the browser.
inline const SettingKey<bool> nextTrackPanel{"nextTrackPanel", true};
inline const SettingKey<bool> logChoices{"logChoices", true}; // P6-11: the Track Matcher's choice log
// P4-20: the owner's own Spotify app (decision D8): its Client ID (not a secret: PKCE) and the redirect port
// registered with it (http://127.0.0.1:<port>/callback).
inline const SettingKey<juce::String> spotifyClientId{"spotifyClientId", {}};
inline const SettingKey<int> spotifyRedirectPort{"spotifyRedirectPort", 43879};
inline const SettingKey<double> brakeSeconds{"brakeSeconds", 1.0};
inline const SettingKey<double> spinBackSeconds{"spinBackSeconds", 1.0};

} // namespace devildj::app::keys
