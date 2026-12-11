#pragma once

#include "engine/AudioEngine.h"
#include "engine/TrackBuffer.h"
#include "ui/PadModes.h"
#include "ui/StemStrip.h"
#include "ui/VocalFader.h"
#include "ui/TrackDropTarget.h"
#include "util/MusicalKey.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <vector>

namespace devildj::ui
{

// One deck (P1-13): title / artist, elapsed / remaining time, BPM with tempo %, key lock, CUE (hold), PLAY,
// SYNC (until beat grids: P2-19), tempo slider, and the whole-track overview with playhead, cue marker and
// click / drag to seek. Reads the engine state at display rate (VBlankAttachment); sends engine commands.
// Every control is a plain JUCE component, so mouse and touch both work.
class DeckView final : public juce::Component, public TrackDropTarget
{
public:
    using TrackLookup = std::function<std::shared_ptr<const engine::TrackBuffer>(engine::BufferId)>;

    DeckView(engine::AudioEngine& engine, engine::DeckId deck, TrackLookup lookup);
    ~DeckView() override;

    void paint(juce::Graphics& g) override;
    void paintOverChildren(juce::Graphics& g) override;
    void resized() override;

    // Pulls the latest engine state into the controls (called every frame; public for tests).
    void refresh();

    // Overview: track position (samples) for an x position inside `area` (clamped to the track).
    static double sampleForX(float x, juce::Rectangle<float> area, int lengthSamples) noexcept;
    // Text helpers (public for tests).
    static juce::String formatTime(double seconds, bool remaining);
    static juce::String formatBpm(double tagBpm, double tempoPercent);
    static juce::String displayTitle(const engine::TrackBuffer& track);

    // Children, exposed for tests.
    class HoldButton;
    class Overview;
    HoldButton& cueButton() noexcept { return *cue; }
    juce::TextButton& playButton() noexcept { return play; }
    juce::TextButton& syncButton() noexcept { return sync; }
    juce::TextButton& keyLockButton() noexcept { return keyLock; }
    juce::TextButton& slipButton() noexcept { return slip; }
    juce::TextButton& reverseButton() noexcept { return reverse; }
    juce::TextButton& gridButton() noexcept { return grid; }
    juce::TextButton& tapButton() noexcept { return tap; }
    std::function<void()> onGridMenu; // GRID: the beatgrid tools (P2-14)
    // A track being loaded (P2-17): its title and cached waveform in the overview until the deck has it.
    void showPreview(std::shared_ptr<const analysis::Waveform> waveform, const juce::String& title);
    void clearPreview();
    bool hasPreview() const noexcept { return preview != nullptr; }

    // The loaded track's key (the library's, 0..23; -1 = none) in the user's notation (P2-15). The header shows the
    // key it is heard in: moved by Key Shift with key lock, or by the tempo without (P2-22), e.g. "Ebm (+1)".
    void setTrackKey(int musicalKey, util::KeyNotation notation);
    juce::String keyText() const;
    std::function<void()> onTap;      // TAP: tap tempo
    // The pad grid (P3-06): 2 x 4 pads in the current mode; a pad press / release (any mode), a right-click (hot
    // cue mode: that cue's menu), the mode button (its menu). Hot cue mode shows the current page (A-H or I-P).
    class PadButton;
    std::function<void(int pad, bool down)> onHotCuePad;
    std::function<void(int pad)> onHotCueMenu;
    std::function<void()> onPadModeMenu;
    void setPadMode(PadMode mode);
    PadMode padMode() const noexcept { return padModeNow; }
    void setPadHeld(int pad, bool held); // a pad held from the keyboard (lights it like a finger on it)
    // Pad FX (P3-12): the bank's pads - names, colours, and which are release effects (lit while they act).
    void setPadFxLooks(const std::array<juce::String, 8>& names, const std::array<std::uint32_t, 8>& colours,
                       const std::array<bool, 8>& release, int bank);
    std::function<void(int pad)> onPadFxMenu; // right-click a pad in Pad FX mode: edit its preset
    std::function<void(int pad)> onDrumSwapMenu; // right-click a pad in Drum Swap mode: capture, Beat Maker, clear
    // Smart cues (P6-07): a suggestion's reason ("DROP", ...) on an empty hot cue pad ("" = none), shown dimmed.
    void setCueSuggestions(const std::array<juce::String, 16>& reasons);
    // Drum Swap (P6-05): the slots' names ("" = empty) and whether the deck layers them (multi).
    void setDrumSwapLooks(const std::array<juce::String, 8>& names, bool multi);
    // Sampler pads (P3-13): which bank the pads play.
    void setSamplerBank(int bank);
    // Sequence Call pads (P3-15): which of the bank's 8 sequences have something in them, and which is in the engine.
    void setSequenceLooks(const std::array<bool, 8>& filled, int current);
    void setBeatPatternLooks(int playing, int queued); // P4-09: the Beat Maker's patterns on the pads
    void setBeatPadNames(const std::array<juce::String, 8>& names, bool recording); // P4-11
    juce::TextButton& padModeButton() noexcept { return modeButton; }
    StemStrip& stemStrip() noexcept { return stems; } // P6-04: the stem buttons (and the WAVE toggle)
    VocalFader& vocalFader() noexcept { return vocal; } // P8-12: the VOCAL fader
    // P8-12: FADE - the vocal out (or back) over the fader's bars at the deck's tempo (Alt+V / Alt+/).
    void vocalFade() { vocal.fade(); }
    // How long `bars` bars last at this deck's tempo now (4 beats a bar; 120 BPM without a grid).
    static double barsSeconds(const engine::DeckState& state, int bars) noexcept;
    // Memory cues (P3-02): MEM opens the list; their positions (buffer samples) and colours for the overview.
    std::function<void()> onMemoryPanel;
    // Loops (P3-03): the loop row's buttons; the app sends the engine commands (auto loop size, export, ...).
    enum class LoopButton
    {
        In,
        Out,
        Auto,
        Halve,
        Double,
        Reloop,
        Menu,
    };
    std::function<void(LoopButton)> onLoopButton;
    juce::TextButton& loopButton(LoopButton b) noexcept { return loopButtons[static_cast<std::size_t>(b)]; }
    void setMemoryCues(std::vector<std::pair<double, std::uint32_t>> cues);
    juce::TextButton& memButton() noexcept { return mem; }
    void setHotCuePage(int page);
    // The colours and labels of the 16 hot cues (positions and set / empty come from the engine).
    void setHotCueLooks(const std::array<std::uint32_t, 16>& colours, const std::array<juce::String, 16>& labels);
    PadButton& padButton(int pad) noexcept { return *pads[static_cast<std::size_t>(pad)]; }
    int hotCuePage() const noexcept { return padPage; }
    // Beat jump (P2-21): the arrows jump back / forward by the size; the size button opens the size menu.
    std::function<void(int direction)> onBeatJump;
    std::function<void()> onJumpSizeMenu;
    void setJumpSizeText(const juce::String& text) { jumpSize.setButtonText(text); }
    juce::TextButton& jumpBackButton() noexcept { return jumpBack; }
    juce::TextButton& jumpForwardButton() noexcept { return jumpForward; }
    juce::TextButton& jumpSizeButton() noexcept { return jumpSize; }
    juce::Slider& tempoSlider() noexcept { return tempo; }
    Overview& overview() noexcept { return *overviewView; }

    // P7-01: 4-deck mode stacks two decks a side, so each gets shorter rows and smaller type (~210 px instead of
    // ~330). The overview shrinks first; nothing is hidden.
    void setCompact(bool on);
    bool isCompact() const noexcept { return compact; }
    static constexpr int kCompactHeight = 224;
    // Full size: the rows plus an overview of kOverviewHeight (the track's whole waveform with the cue flags). A
    // shorter deck puts VOCAL beside the stems before the overview drops under kOverviewMinimum.
    static constexpr int kOverviewHeight = 80, kOverviewMinimum = 56;
    static constexpr int kPreferredHeight = 322 + kOverviewHeight;
    // The keyboard's hand plays this deck (4-deck layers): an accent outline. Off in 2-deck mode.
    void setKeyFocus(bool on);
    bool hasKeyFocus() const noexcept { return keyFocus; }

private:
    engine::AudioEngine& engine;
    engine::DeckId deck;
    TrackLookup lookup;
    engine::BufferId shownBuffer = 0;
    std::shared_ptr<const engine::TrackBuffer> track;
    std::shared_ptr<const analysis::Waveform> preview;
    juce::String previewTitle;
    engine::BufferId previewOver = 0;
    engine::DeckState state;
    double sampleRate = 48000.0;
    int trackKey = -1;
    util::KeyNotation keyNotation = util::KeyNotation::Musical;
    juce::String shownKey;

    std::unique_ptr<HoldButton> cue;
    juce::TextButton play{"PLAY"}, sync{"SYNC"}, keyLock{"KEY LOCK"}, slip{"SLIP"}, reverse{"REV"}, grid{"GRID"}, tap{"TAP"}, mem{"MEM"};
    juce::TextButton jumpBack{juce::CharPointer_UTF8("\xe2\x97\x80")}, jumpForward{juce::CharPointer_UTF8("\xe2\x96\xb6")},
        jumpSize{"4"};
    juce::Slider tempo{juce::Slider::LinearVertical, juce::Slider::NoTextBox};
    std::unique_ptr<Overview> overviewView;
    juce::VBlankAttachment vblank;

    juce::Rectangle<int> headerArea, infoArea;
    bool compact = false, keyFocus = false;
    std::array<std::unique_ptr<PadButton>, 8> pads;
    int padPage = 0;
    PadMode padModeNow = PadMode::HotCue;
    std::uint8_t padsHeldByKeys = 0;
    juce::TextButton modeButton{"HOT CUE"};
    std::array<juce::String, 8> padFxNames;
    std::array<std::uint32_t, 8> padFxColours{};
    std::array<bool, 8> padFxRelease{};
    int padFxBank = 0;
    int samplerBank = 0;
    std::array<bool, 8> sequenceFilled{};
    int sequenceCurrent = -1;
    int beatPlaying = -1, beatQueued = -1;
    std::array<juce::String, 8> beatPadNames;
    std::array<juce::String, 8> drumSwapNames;
    std::array<juce::String, 16> cueSuggestions;
    bool drumSwapMulti = false;
    bool beatRecording = false;
    std::array<std::uint32_t, 16> hotCueColours{};
    std::array<juce::String, 16> hotCueLabels;
    std::vector<std::pair<double, std::uint32_t>> memoryCues;
    std::array<juce::TextButton, 7> loopButtons;
    StemStrip stems;
    VocalFader vocal;
    static juce::String beatsText(double beats); // "1/4", "4", "32" 
    void refreshPads();
    void dropHoverChanged() override { repaint(); }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DeckView)
};

// Sends press / release as the button goes down / up (mouse or finger), for CDJ-style cue.
class DeckView::HoldButton final : public juce::TextButton
{
public:
    explicit HoldButton(const juce::String& text)
        : juce::TextButton(text)
    {
    }
    std::function<void(bool down)> onHold;

private:
    void buttonStateChanged() override;
    bool wasDown = false;
};

// A hot cue pad: press / release like the CUE button (mouse or finger), right-click for its menu.
class DeckView::PadButton final : public juce::TextButton
{
public:
    std::function<void(bool down)> onHold;
    std::function<void()> onMenu;
    void mouseDown(const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
        {
            if (onMenu)
                onMenu();
            return;
        }
        juce::TextButton::mouseDown(e);
    }

private:
    void buttonStateChanged() override
    {
        const bool down = isDown();
        if (down != wasDown && onHold)
            onHold(down);
        wasDown = down;
    }
    bool wasDown = false;
};

class DeckView::Overview final : public juce::Component
{
public:
    explicit Overview(DeckView& owner)
        : deckView(owner)
    {
    }
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void seekToX(float x); // what a click or drag at x does

private:
    DeckView& deckView;
};

} // namespace devildj::ui
