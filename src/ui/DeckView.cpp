#include "DeckView.h"
#include "ui/Theme.h"
#include "util/PaintProfiler.h"

#include "ui/Icons.h"
#include "ui/WaveformColours.h"

#include <algorithm>
#include <cmath>

namespace devildj::ui
{

namespace
{
const juce::Colour& kBackground = ::devildj::ui::theme::ground;
const juce::Colour& kPanel = ::devildj::ui::theme::panel;
const juce::Colour& kAccent = ::devildj::ui::theme::accent; // Devil-DJ red
const juce::Colour& kCueColour = ::devildj::ui::theme::amber;
const juce::Colour& kText = ::devildj::ui::theme::text;
const juce::Colour& kDim = ::devildj::ui::theme::dim;
constexpr int kMargin = 8;
constexpr int kTempoWidth = 46;
} // namespace

// ---- helpers ----

double DeckView::sampleForX(float x, juce::Rectangle<float> area, int lengthSamples) noexcept
{
    if (lengthSamples <= 0 || area.getWidth() <= 0.0f)
        return 0.0;
    const double t = std::clamp((x - area.getX()) / area.getWidth(), 0.0f, 1.0f);
    return t * lengthSamples;
}

juce::String DeckView::formatTime(double seconds, bool remaining)
{
    seconds = std::max(0.0, seconds);
    const int tenths = static_cast<int>(std::floor(seconds * 10.0));
    const int minutes = tenths / 600;
    const int secs = (tenths / 10) % 60;
    return juce::String(remaining ? "-" : "") + juce::String(minutes).paddedLeft('0', 2) + ":" +
           juce::String(secs).paddedLeft('0', 2) + "." + juce::String(tenths % 10);
}

juce::String DeckView::formatBpm(double tagBpm, double tempoPercent)
{
    if (tagBpm <= 0.0)
        return "--.--";
    const double bpm = tagBpm * (1.0 + tempoPercent / 100.0);
    return juce::String(std::round(bpm * 100.0) / 100.0, 2);
}

juce::String DeckView::displayTitle(const engine::TrackBuffer& t)
{
    return t.title.isNotEmpty() ? t.title : t.file.getFileNameWithoutExtension();
}

// ---- hold button ----

void DeckView::HoldButton::buttonStateChanged()
{
    const bool down = isDown();
    if (down != wasDown)
    {
        wasDown = down;
        if (onHold)
            onHold(down);
    }
}

// ---- deck view ----

DeckView::DeckView(engine::AudioEngine& audioEngine, engine::DeckId deckId, TrackLookup trackLookup)
    : engine(audioEngine)
    , deck(deckId)
    , lookup(std::move(trackLookup))
    , cue(std::make_unique<HoldButton>("CUE"))
    , overviewView(std::make_unique<Overview>(*this))
    , vblank(this, [this] { refresh(); })
{
    cue->onHold = [this](bool down)
    {
        if (down)
            engine.send(engine::CuePress{deck});
        else
            engine.send(engine::CueRelease{deck});
    };
    play.onClick = [this] { engine.send(engine::TogglePlay{deck}); };
    // P8-01: the icon set beside the transport labels.
    icons::setIcon(play, icons::Icon::Play);
    icons::setIcon(*cue, icons::Icon::Cue);
    icons::setIcon(sync, icons::Icon::Sync);
    grid.onClick = [this]
    {
        if (onGridMenu)
            onGridMenu();
    };
    tap.onClick = [this]
    {
        if (onTap)
            onTap();
    };
    mem.onClick = [this]
    {
        if (onMemoryPanel)
            onMemoryPanel();
    };
    {
        // UTF-8: one half, "x2" with the times sign, an ellipsis.
        static const char* const texts[] = {"IN", "OUT", "LOOP 4", "\xc2\xbd", "\xc3\x97" "2", "RELOOP",
                                            "\xe2\x80\xa6"};
        static const char* const tips[] = {"Loop in (Ctrl+X / Ctrl+,)",
                                           "Loop out: loop from the in point (Ctrl+C / Ctrl+.)",
                                           "Auto loop on / off (V / /)",
                                           "Loop half as long; no loop: a smaller auto loop (3 / 9)",
                                           "Loop twice as long; no loop: a bigger auto loop (4 / 0)",
                                           "Looping: exit; else the last loop again (Shift+V / Shift+/)",
                                           "Loop: save as a memory loop, export as WAV"};
        for (int i = 0; i < 7; ++i)
        {
            auto& b = loopButtons[static_cast<std::size_t>(i)];
            b.setButtonText(juce::String::fromUTF8(texts[i]));
            b.setTooltip(tips[i]);
            b.onClick = [this, i]
            {
                if (onLoopButton)
                    onLoopButton(static_cast<LoopButton>(i));
            };
            b.setColour(juce::TextButton::buttonColourId, kPanel);
            b.setColour(juce::TextButton::buttonOnColourId, ::devildj::ui::theme::green);
            b.setColour(juce::TextButton::textColourOffId, kText);
            b.setColour(juce::TextButton::textColourOnId, juce::Colours::black);
            b.setWantsKeyboardFocus(false);
            addAndMakeVisible(b);
        }
    }
    mem.setTooltip("Memory cues and loops: the list (store: Ctrl+Z / Ctrl+M; call: Ctrl+3 / Ctrl+4, Ctrl+9 / Ctrl+0)");
    grid.setTooltip("Beatgrid tools: set downbeat, shift, BPM x2 / /2, metronome, lock (Ctrl+Shift keys)");
    tap.setTooltip("Tap tempo: tap 4 times or more in time with the track");
    keyLock.onClick = [this] { engine.send(engine::SetKeyLock{deck, !state.keyLock}); };
    slip.onClick = [this] { engine.send(engine::SetSlip{deck, !state.slip}); };
    reverse.onClick = [this] { engine.send(engine::SetReverse{deck, !state.reverse}); };
    reverse.setTooltip("Reverse: play backwards (hold Shift+X / Shift+, for a moment of it; with SLIP on, it "
                       "returns to where the track would be)");
    slip.setTooltip("Slip: loops, held hot cues, scratching and pause run on silently; letting go returns to "
                    "where the track would be (Ctrl+Q / Ctrl+U)");
    sync.onClick = [this] { engine.send(engine::SetSync{deck, !state.synced}); };
    sync.setTooltip("Sync: match the master's tempo and beat (C / . keys); the master is the deck marked MASTER");
    keyLock.setTooltip("Key lock: tempo changes keep the pitch");
    cue->setTooltip("Cue: hold to preview from the cue point; while paused, sets the cue point");

    // Tempo slider: like a CDJ, down = faster. Slider value = -tempo %, so the top is the minus end.
    tempo.setRange(-10.0, 10.0, 0.01);
    tempo.setDoubleClickReturnValue(true, 0.0);
    tempo.setTooltip("Tempo (drag; double-click resets to 0 %)");
    // refresh() updates the slider without notification, so this only fires for the user (drag, double-click).
    tempo.onValueChange = [this] { engine.send(engine::SetTempo{deck, 0.0 - tempo.getValue()}); };

    jumpBack.onClick = [this]
    {
        if (onBeatJump)
            onBeatJump(-1);
    };
    jumpForward.onClick = [this]
    {
        if (onBeatJump)
            onBeatJump(1);
    };
    jumpSize.onClick = [this]
    {
        if (onJumpSizeMenu)
            onJumpSizeMenu();
    };
    for (int i = 0; i < 8; ++i)
    {
        auto& p = pads[static_cast<std::size_t>(i)];
        p = std::make_unique<PadButton>();
        p->setColour(juce::TextButton::buttonColourId, kPanel);
        p->setColour(juce::TextButton::textColourOffId, kText);
        p->setWantsKeyboardFocus(false);
        p->setTooltip("Hot cue: press to set (empty pad) or jump / play from it; right-click for colour, name, "
                      "delete, sort. Keys: Q W E R A S D F (deck A), U I O P J K L ; (deck B); Shift deletes; F1 "
                      "switches A-H / I-P.");
        p->onHold = [this, i](bool down)
        {
            if (onHotCuePad)
                onHotCuePad(i, down);
        };
        p->onMenu = [this, i]
        {
            if (padModeNow == PadMode::HotCue)
            {
                if (onHotCueMenu)
                    onHotCueMenu(i);
            }
            else if (padModeNow == PadMode::DrumSwap && onDrumSwapMenu)
                onDrumSwapMenu(i);
            else if (padModeNow == PadMode::PadFx && onPadFxMenu)
            {
                onPadFxMenu(i);
            }
            else if (onPadModeMenu)
            {
                onPadModeMenu();
            }
        };
        addAndMakeVisible(*p);
    }
    modeButton.setColour(juce::TextButton::buttonColourId, kPanel);
    modeButton.setColour(juce::TextButton::textColourOffId, kText);
    modeButton.setWantsKeyboardFocus(false);
    modeButton.setTooltip("Pad mode: hot cue, beat loop, beat jump, slicer, key shift, keyboard, pad FX, sampler "
                          "(F1-F4, Shift+F1-F4: both decks)");
    modeButton.onClick = [this]
    {
        if (onPadModeMenu)
            onPadModeMenu();
    };
    addAndMakeVisible(modeButton);
    setPadMode(PadMode::HotCue);
    jumpBack.setTooltip("Beat jump back by the jump size (5 / - keys)");
    jumpForward.setTooltip("Beat jump forward by the jump size (6 / = keys)");
    jumpSize.setTooltip("Beat jump size in beats (larger / smaller: Shift+6 / Ctrl+Shift+6, Shift+= / Ctrl+Shift+=)");
    for (auto* b : {static_cast<juce::Button*>(cue.get()), static_cast<juce::Button*>(&play),
                    static_cast<juce::Button*>(&sync), static_cast<juce::Button*>(&keyLock),
                    static_cast<juce::Button*>(&slip), static_cast<juce::Button*>(&reverse),
                    static_cast<juce::Button*>(&grid), static_cast<juce::Button*>(&tap),
                    static_cast<juce::Button*>(&jumpBack), static_cast<juce::Button*>(&jumpForward),
                    static_cast<juce::Button*>(&jumpSize), static_cast<juce::Button*>(&mem)})
    {
        b->setColour(juce::TextButton::buttonColourId, kPanel);
        b->setColour(juce::TextButton::buttonOnColourId, kAccent);
        b->setColour(juce::TextButton::textColourOffId, kText);
        b->setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        b->setWantsKeyboardFocus(false); // keys stay with the main window's deck keys
        addAndMakeVisible(b);
    }
    cue->setColour(juce::TextButton::buttonOnColourId, kCueColour);
    tempo.setColour(juce::Slider::thumbColourId, kAccent);
    tempo.setColour(juce::Slider::trackColourId, kPanel.brighter(0.2f));
    tempo.setWantsKeyboardFocus(false);
    addAndMakeVisible(tempo);
    addAndMakeVisible(*overviewView);
    stems.onStem = [this](int stem, engine::StemParam param, float value) // P6-04
    { engine.send(engine::SetStem{deck, static_cast<std::uint8_t>(stem), param, value}); };
    addAndMakeVisible(stems);
    vocal.onLevel = [this](float level) // P8-12
    { engine.send(engine::SetStem{deck, 3, engine::StemParam::Level, level}); };
    vocal.onFade = [this](float target, int bars)
    {
        const auto seconds = static_cast<float>(barsSeconds(engine.readState().decks[deck], bars));
        engine.send(engine::SetStem{deck, 3, engine::StemParam::Level, target, seconds});
    };
    addAndMakeVisible(vocal);
    refresh();
}

DeckView::~DeckView() = default;

double DeckView::barsSeconds(const engine::DeckState& s, int bars) noexcept
{
    const double bpm = s.hasGrid && s.gridBpm > 0.0 ? s.gridBpm * (1.0 + s.tempoPercent / 100.0) : 120.0;
    return std::max(1, bars) * 4.0 * 60.0 / std::clamp(bpm, 30.0, 300.0);
}

void DeckView::refresh()
{
    const auto& s = engine.readState();
    if (s.sampleRate > 0.0)
        sampleRate = s.sampleRate;
    state = s.decks[deck];

    if (const auto key = keyText(); key != shownKey)
    {
        shownKey = key;
        repaint();
    }
    if (state.bufferId != shownBuffer)
    {
        shownBuffer = state.bufferId;
        track = state.loaded && lookup ? lookup(shownBuffer) : nullptr;
    }
    if (preview != nullptr && state.bufferId != previewOver)
        clearPreview(); // the loaded track is on the deck now

    play.setButtonText(state.playing && !state.cuePreview ? "PAUSE" : "PLAY");
    icons::setIcon(play, state.playing && !state.cuePreview ? icons::Icon::Pause : icons::Icon::Play);
    play.setToggleState(state.playing && !state.cuePreview, juce::dontSendNotification);
    cue->setToggleState(state.cuePreview, juce::dontSendNotification);
    keyLock.setToggleState(state.keyLock, juce::dontSendNotification);
    slip.setToggleState(state.slip, juce::dontSendNotification);
    reverse.setToggleState(state.reverse, juce::dontSendNotification);
    slip.setColour(juce::TextButton::buttonOnColourId, state.slipping ? ::devildj::ui::theme::amber : kAccent);
    for (auto* b : {static_cast<juce::Button*>(cue.get()), static_cast<juce::Button*>(&play),
                    static_cast<juce::Button*>(&keyLock), static_cast<juce::Button*>(&slip),
                    static_cast<juce::Button*>(&reverse), static_cast<juce::Button*>(&grid),
                    static_cast<juce::Button*>(&tap), static_cast<juce::Button*>(&mem)})
        b->setEnabled(state.loaded);
    grid.setToggleState(state.metronome || state.gridLocked, juce::dontSendNotification);
    sync.setToggleState(state.synced, juce::dontSendNotification);
    refreshPads();
    stems.setState(state);
    vocal.setState(state); // P8-12
    // The loop row: the auto-loop size, on while a loop plays; IN lit while it waits for OUT.
    {
        auto& autoLoop = loopButton(LoopButton::Auto);
        const auto text = "LOOP " + beatsText(state.loopActive && state.loopBeats > 0.0 ? state.loopBeats
                                                                                       : state.autoLoopBeats);
        if (autoLoop.getButtonText() != text)
            autoLoop.setButtonText(text);
        autoLoop.setToggleState(state.loopActive, juce::dontSendNotification);
        loopButton(LoopButton::In).setToggleState(state.loopInSet, juce::dontSendNotification);
        loopButton(LoopButton::Reloop).setButtonText(state.loopActive ? "EXIT" : "RELOOP");
        for (auto& b : loopButtons)
            b.setEnabled(state.loaded);
        autoLoop.setEnabled(state.loaded && state.hasGrid);
    }
    for (auto* b : {&jumpBack, &jumpForward})
        b->setEnabled(state.loaded && state.hasGrid); // beats need a beatgrid
    sync.setEnabled(state.loaded && state.hasGrid); // sync needs a beatgrid

    const double range = state.tempoRangePercent > 0.0 ? state.tempoRangePercent : 10.0;
    if (tempo.getMaximum() != range)
        tempo.setRange(-range, range, 0.01);
    if (!tempo.isMouseButtonDown())
        tempo.setValue(-state.tempoPercent, juce::dontSendNotification);

    repaint();
}

void DeckView::setCompact(bool on)
{
    if (compact == on)
        return;
    compact = on;
    resized();
    repaint();
}

void DeckView::setKeyFocus(bool on)
{
    if (keyFocus == on)
        return;
    keyFocus = on;
    repaint();
}

void DeckView::resized()
{
    // Row heights: full size, or compact for 4-deck mode (P7-01).
    const int margin = compact ? 5 : kMargin, headerH = compact ? 32 : 46, infoH = compact ? 22 : 26,
              buttonsH = compact ? 32 : 52, stemsH = compact ? 18 : 24, loopH = compact ? 22 : 28,
              padH = compact ? 20 : 26, gap = compact ? 3 : 4;
    auto area = getLocalBounds().reduced(margin);
    tempo.setBounds(area.removeFromRight(compact ? 34 : kTempoWidth));
    area.removeFromRight(margin);
    headerArea = area.removeFromTop(headerH);
    infoArea = area.removeFromTop(infoH);
    {
        auto tools = infoArea;
        tap.setBounds(tools.removeFromRight(48).reduced(0, 2));
        tools.removeFromRight(4);
        grid.setBounds(tools.removeFromRight(56).reduced(0, 2));
        tools.removeFromRight(4);
        mem.setBounds(tools.removeFromRight(52).reduced(0, 2));
    }
    area.removeFromTop(gap);
    auto buttons = area.removeFromBottom(buttonsH);
    area.removeFromBottom(margin);
    {
        auto stemRow = area.removeFromBottom(stemsH); // stems (P6-04)
        area.removeFromBottom(margin);
        // The VOCAL fader gets its own, bigger row (P8-12) when the overview keeps its least height; otherwise (and
        // in 4-deck mode) it sits beside the stems. The rows below the overview: pads, loops, VOCAL, each + margin.
        const int belowOverview = 2 * padH + gap + margin + loopH + margin + stemsH + 6 + margin;
        const bool ownRow = !compact && area.getHeight() - belowOverview >= kOverviewMinimum;
        if (!ownRow)
        {
            vocal.setBounds(stemRow.removeFromRight(stemRow.getWidth() * 45 / 100));
            stemRow.removeFromRight(4);
        }
        else
        {
            vocal.setBounds(area.removeFromBottom(stemsH + 6));
            area.removeFromBottom(margin);
        }
        stems.setBounds(stemRow);
    }
    {
        auto loopRow = area.removeFromBottom(loopH); // loops (P3-03)
        area.removeFromBottom(margin);
        const int widths[] = {46, 52, 0, 34, 34, 70, 30}; // 0: the rest (LOOP n)
        int fixed = 0;
        for (const int w : widths)
            fixed += w + 4;
        const int flexible = std::max(60, loopRow.getWidth() - fixed);
        for (int i = 0; i < 7; ++i)
        {
            loopButtons[static_cast<std::size_t>(i)].setBounds(loopRow.removeFromLeft(widths[i] > 0 ? widths[i] : flexible));
            loopRow.removeFromLeft(4);
        }
    }
    {
        auto padArea = area.removeFromBottom(2 * padH + gap); // the pad grid, 2 x 4 like the keys (P3-06)
        area.removeFromBottom(margin);
        modeButton.setBounds(padArea.removeFromLeft(72));
        padArea.removeFromLeft(4);
        const int pw = (padArea.getWidth() - 3 * 4) / 4;
        for (int row = 0; row < 2; ++row)
        {
            auto r = padArea.removeFromTop(padH);
            padArea.removeFromTop(gap);
            for (int c = 0; c < 4; ++c)
            {
                pads[static_cast<std::size_t>(row * 4 + c)]->setBounds(r.removeFromLeft(pw));
                r.removeFromLeft(4);
            }
        }
    }
    overviewView->setBounds(area);

    const int w = std::min(96, (buttons.getWidth() - 7 * margin - 120) / 6);
    cue->setBounds(buttons.removeFromLeft(w));
    buttons.removeFromLeft(margin);
    play.setBounds(buttons.removeFromLeft(w));
    buttons.removeFromLeft(margin);
    sync.setBounds(buttons.removeFromLeft(w));
    reverse.setBounds(buttons.removeFromRight(w));
    buttons.removeFromRight(margin);
    slip.setBounds(buttons.removeFromRight(w));
    buttons.removeFromRight(margin);
    keyLock.setBounds(buttons.removeFromRight(w + 16));
    // Beat jump between them: < size >.
    buttons.removeFromLeft(margin);
    buttons.removeFromRight(margin);
    auto jump = buttons.withSizeKeepingCentre(std::min(buttons.getWidth(), 150), buttons.getHeight());
    const int arrow = jump.getWidth() * 3 / 10;
    jumpBack.setBounds(jump.removeFromLeft(arrow));
    jumpForward.setBounds(jump.removeFromRight(arrow));
    jumpSize.setBounds(jump.reduced(2, 0));
}

void DeckView::paint(juce::Graphics& g)
{
    DEVILDJ_PAINT_TIMER("DeckView"); // P8-03
    g.setColour(kBackground);
    g.fillRoundedRectangle(getLocalBounds().toFloat(), 8.0f);

    if (keyFocus) // the keyboard's hand plays this deck (P7-01)
    {
        g.setColour(kAccent.withAlpha(0.85f));
        g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(1.0f), 8.0f, 2.0f);
    }
    const float scale = compact ? 0.78f : 1.0f; // P7-01: smaller type on the compact deck
    auto header = headerArea;
    // Deck letter badge.
    auto badge = header.removeFromLeft(compact ? 32 : 40).reduced(0, compact ? 2 : 4).toFloat();
    g.setColour(state.playing ? kAccent : kPanel.brighter(0.15f));
    g.fillRoundedRectangle(badge, 6.0f);
    g.setColour(state.playing ? juce::Colours::white : kText);
    g.setFont(juce::FontOptions(24.0f * scale, juce::Font::bold));
    g.drawText(juce::String::charToString(static_cast<juce::juce_wchar>(engine::deckLetter(deck))),
               badge.toNearestInt(), juce::Justification::centred);
    header.removeFromLeft(kMargin);

    // BPM block on the right.
    auto bpmArea = header.removeFromRight(compact ? 100 : 120);
    g.setColour(kText);
    g.setFont(juce::FontOptions(26.0f * scale, juce::Font::bold));
    // The grid's BPM once the track is analyzed (P2-13 / P2-14), else the tag's.
    g.drawText(formatBpm(state.hasGrid ? state.gridBpm : track ? track->tagBpm : 0.0, state.tempoPercent),
               bpmArea.removeFromTop(compact ? 20 : 28), juce::Justification::centredRight);
    g.setColour(state.tempoPercent == 0.0 ? kDim : kText);
    g.setFont(juce::FontOptions(13.0f * (compact ? 0.85f : 1.0f)));
    g.drawText(juce::String(state.tempoPercent >= 0.0 ? "+" : "") + juce::String(state.tempoPercent, 2) + " %  (" +
                   juce::String(juce::roundToInt(state.tempoRangePercent)) + ")",
               bpmArea, juce::Justification::centredRight);

    // Key, left of the BPM: as heard (Key Shift / tempo, P2-22).
    if (const auto key = keyText(); key.isNotEmpty())
    {
        auto keyArea = header.removeFromRight(juce::GlyphArrangement::getStringWidthInt(
                                                  juce::FontOptions(20.0f * scale, juce::Font::bold), key) + 8);
        g.setColour(kText);
        g.setFont(juce::FontOptions(20.0f * scale, juce::Font::bold));
        g.drawText(key, keyArea.removeFromTop(compact ? 20 : 28), juce::Justification::centredRight);
        g.setColour(kDim);
        g.setFont(juce::FontOptions(11.0f));
        g.drawText("KEY", keyArea, juce::Justification::centredRight);
        header.removeFromRight(kMargin);
    }

    // Title / artist.
    g.setColour(kText);
    g.setFont(juce::FontOptions(18.0f * (compact ? 0.85f : 1.0f), juce::Font::bold));
    g.drawText(preview ? previewTitle + "  (loading)"
               : track ? displayTitle(*track)
                       : juce::String("No track - Decks menu to load"),
               header.removeFromTop(compact ? 18 : 26), juce::Justification::centredLeft, true);
    g.setColour(kDim);
    g.setFont(juce::FontOptions(14.0f * (compact ? 0.85f : 1.0f)));
    g.drawText(track ? track->artist : juce::String(), header, juce::Justification::centredLeft, true);

    // Times and key lock indicator.
    auto info = infoArea;
    const double length = state.lengthSamples / sampleRate;
    const double position = state.positionSamples / sampleRate;
    // Monospaced digits so the running time doesn't jitter.
    g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), compact ? 16.0f : 19.0f, juce::Font::bold));
    g.setColour(kText);
    g.drawText(track ? formatTime(position, false) : juce::String("--:--.-"), info.removeFromLeft(110),
               juce::Justification::centredLeft);
    const bool nearEnd = track && length - position < 30.0 && state.playing;
    g.setColour(nearEnd ? kAccent : kDim);
    g.drawText(track ? formatTime(length - position, true) : juce::String(), info.removeFromLeft(110),
               juce::Justification::centredLeft);
    info.removeFromRight(168); // MEM / GRID / TAP
    juce::StringArray badges;
    if (state.master)
        badges.add("MASTER");
    if (engine.readState().quantize && state.hasGrid)
    {
        const int eighths = juce::roundToInt(engine.readState().quantizeBeats * 8.0f);
        badges.add(eighths >= 8 ? juce::String("Q") : "Q 1/" + juce::String(8 / std::max(1, eighths)));
    }
    if (state.hasGrid && state.playing)
        badges.add("BEAT " + juce::String(state.barBeat));
    if (state.metronome)
        badges.add("MET");
    if (state.gridLocked)
        badges.add("GRID LOCK");
    if (state.keyLock)
        badges.add("KEY LOCK");
    if (!badges.isEmpty())
    {
        g.setColour(kAccent);
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.drawText(badges.joinIntoString("  "), info, juce::Justification::centredRight, true);
    }
}

void DeckView::showPreview(std::shared_ptr<const analysis::Waveform> waveform, const juce::String& title)
{
    preview = std::move(waveform);
    previewTitle = title;
    previewOver = engine.readState().decks[deck].bufferId;
    repaint();
    overviewView->repaint();
}

void DeckView::clearPreview()
{
    preview.reset();
    previewTitle.clear();
    repaint();
    overviewView->repaint();
}

void DeckView::setTrackKey(int musicalKey, util::KeyNotation notation)
{
    trackKey = musicalKey;
    keyNotation = notation;
    repaint();
}

juce::String DeckView::keyText() const
{
    if (!util::isValidKey(trackKey))
        return {};
    const double tempoRate = 1.0 + state.tempoPercent / 100.0;
    const int heard = util::heardKey(trackKey, state.keyLock, state.keyShift, tempoRate);
    const int moved = state.keyLock ? state.keyShift : util::semitonesFromRate(tempoRate);
    juce::String text(util::keyName(heard, keyNotation));
    if (moved != 0)
        text << " (" << (moved > 0 ? "+" : "") << moved << ")";
    return text;
}

void DeckView::paintOverChildren(juce::Graphics& g)
{
    if (isDropHovering())
        drawDropHighlight(g, getLocalBounds().toFloat(), juce::String("Drop to load deck ") + engine::deckLetter(deck));
}

// ---- overview ----

void DeckView::setHotCuePage(int page)
{
    padPage = std::clamp(page, 0, 1);
    setPadMode(padModeNow); // the mode button shows the page
}

void DeckView::setHotCueLooks(const std::array<std::uint32_t, 16>& colours, const std::array<juce::String, 16>& labels)
{
    hotCueColours = colours;
    hotCueLabels = labels;
    refreshPads();
    overviewView->repaint();
}

juce::String DeckView::beatsText(double beats)
{
    if (beats <= 0.0)
        return "-";
    if (beats < 1.0)
        return "1/" + juce::String(juce::roundToInt(1.0 / beats));
    return juce::String(juce::roundToInt(beats));
}

void DeckView::setMemoryCues(std::vector<std::pair<double, std::uint32_t>> cues)
{
    memoryCues = std::move(cues);
    overviewView->repaint();
}

void DeckView::setPadMode(PadMode mode)
{
    padModeNow = mode;
    juce::String text = padModeName(mode);
    if (mode == PadMode::HotCue)
        text << (padPage == 0 ? " A-H" : " I-P");
    if (mode == PadMode::PadFx)
        text << " " << (padFxBank + 1);
    if (mode == PadMode::Sampler)
        text << " " << (samplerBank + 1);
    if (mode == PadMode::DrumSwap && drumSwapMulti)
        text << " +";
    modeButton.setButtonText(text);
    juce::String tip;
    switch (mode)
    {
        case PadMode::HotCue:
            tip = "Hot cue: press to set (empty pad) or jump / play from it; right-click for colour, name, delete, "
                  "sort. Shift deletes; F1 switches A-H / I-P.";
            break;
        case PadMode::BeatLoop:
            tip = "Beat loop: a loop of that many beats; the same pad again exits, another resizes it.";
            break;
        case PadMode::BeatJump:
            tip = "Beat jump: back / forward that many beats (a loop moves with it).";
            break;
        case PadMode::KeyShift:
            tip = "Key shift: the key in semitones (key lock on); Shift + pad: back to 0.";
            break;
        case PadMode::Keyboard:
            tip = "Keyboard: hot cue A played at that pitch; from pause it plays while held.";
            break;
        case PadMode::PadFx:
            tip = "Pad FX: each pad an effect preset - on while held (or latched: press on, press off); release "
                  "effects end the track when let go. Right-click a pad to edit it; Shift + pad 1 / 2: bank 1 / 2.";
            break;
        case PadMode::BeatPads:
            tip = "Beat pads: pad 1-8 plays the Beat Maker's drum track 1-8 of the pattern playing (shown); with its REC "
                  "on and playing, the hit goes into the nearest step.";
            break;
        case PadMode::BeatPatterns:
            tip = "Patterns: pad 1-8 plays the Beat Maker's pattern A-H - while it plays, from the next bar (or the "
                  "playing pattern's end, E in the Beat Maker); stopped, it starts on the next bar.";
            break;
        case PadMode::SequenceCall:
            tip = "Sequence call: pad 1-8 plays the sampler bank's sequence 1-8 (the playing one again: stop). Record "
                  "them with REC in the SAMPLER panel.";
            break;
        case PadMode::Sampler:
            tip = "Sampler: the pads play the sampler's bank (one-shot / loop: press; gate: hold); Shift + pad 1-4: "
                  "bank 1-4. Load the slots in the SAMPLER panel.";
            break;
        case PadMode::DrumSwap:
            tip = "Drum Swap: a pad plays its loop in place of the drums stem from the next bar (again: the drums "
                  "back; multi (+) layers the loops). Shift + pad: capture the drums from the bar into it. Right-click: "
                  "capture 4 / 8 / 16 / 32 beats, a Beat Maker pattern, clear, single / multi. Needs the track's stems.";
            break;
        case PadMode::Slicer:
            tip = "Slicer: the next 8 / 16 / 32 beats in 8 slices (shown on the waveform); hold a pad to roll its "
                  "slice on the grid, let go to be back where the track would be. Shift + pad 1 / 2 / 3: 8 / 16 / "
                  "32 beats.";
            break;
        default:
            tip = juce::String(padModeName(mode)) + ": comes with " + padModeComesWith(mode) + ".";
            break;
    }
    tip << " Keys: Q W E R / A S D F (deck A), U I O P / J K L ; (deck B).";
    for (auto& p : pads)
        p->setTooltip(tip);
    refreshPads();
}

void DeckView::setPadFxLooks(const std::array<juce::String, 8>& names, const std::array<std::uint32_t, 8>& colours,
                             const std::array<bool, 8>& release, int bank)
{
    padFxNames = names;
    padFxColours = colours;
    padFxRelease = release;
    padFxBank = bank;
    if (padModeNow == PadMode::PadFx)
        setPadMode(padModeNow); // the bank in the mode button
    refreshPads();
}

void DeckView::setSequenceLooks(const std::array<bool, 8>& filled, int current)
{
    sequenceFilled = filled;
    sequenceCurrent = current;
    refreshPads();
}

void DeckView::setBeatPatternLooks(int playing, int queued)
{
    if (playing == beatPlaying && queued == beatQueued)
        return;
    beatPlaying = playing;
    beatQueued = queued;
    if (padModeNow == PadMode::BeatPatterns)
        refreshPads();
}

void DeckView::setBeatPadNames(const std::array<juce::String, 8>& names, bool recording)
{
    if (names == beatPadNames && recording == beatRecording)
        return;
    beatPadNames = names;
    beatRecording = recording;
    if (padModeNow == PadMode::BeatPads)
        refreshPads();
}

void DeckView::setCueSuggestions(const std::array<juce::String, 16>& reasons)
{
    if (reasons == cueSuggestions)
        return;
    cueSuggestions = reasons;
    refreshPads();
}

void DeckView::setDrumSwapLooks(const std::array<juce::String, 8>& names, bool multi)
{
    if (names == drumSwapNames && multi == drumSwapMulti)
        return;
    drumSwapNames = names;
    drumSwapMulti = multi;
    if (padModeNow == PadMode::DrumSwap)
        setPadMode(padModeNow); // multi in the mode button
    refreshPads();
}

void DeckView::setSamplerBank(int bank)
{
    samplerBank = std::clamp(bank, 0, engine::Sampler::kBanks - 1);
    if (padModeNow == PadMode::Sampler)
        setPadMode(padModeNow);
    refreshPads();
}

void DeckView::setPadHeld(int pad, bool held)
{
    if (pad < 0 || pad > 7)
        return;
    const auto bit = static_cast<std::uint8_t>(1u << pad);
    padsHeldByKeys = static_cast<std::uint8_t>(held ? padsHeldByKeys | bit : padsHeldByKeys & ~bit);
    refreshPads();
}

void DeckView::refreshPads()
{
    modeButton.setEnabled(true);
    if (padModeNow != PadMode::HotCue)
    {
        for (int i = 0; i < 8; ++i)
        {
            auto& p = *pads[static_cast<std::size_t>(i)];
            const bool held = p.isDown() || (padsHeldByKeys & (1u << i)) != 0;
            auto look = padLook(padModeNow, i, state, held);
            if (padModeNow == PadMode::SequenceCall) // the bank's sequences (P3-15)
            {
                const auto& seq = engine.readState().sequencer;
                look.text = "SEQ " + juce::String(i + 1);
                look.colour = 0x3CC4B4;
                look.enabled = true; // an empty one can be called too (and recorded into)
                look.lit = held || (i == sequenceCurrent && seq.playing);
                if (!sequenceFilled[static_cast<std::size_t>(i)] && i != sequenceCurrent)
                    look.text = "-";
            }
            if (padModeNow == PadMode::BeatPatterns) // the Beat Maker's patterns (P4-09)
            {
                look.text = juce::String::charToString(static_cast<juce::juce_wchar>('A' + i)) + (i == beatQueued ? " NEXT" : "");
                look.colour = i == beatQueued ? 0xE8A23C : 0x3CC46A;
                look.enabled = true;
                look.lit = held || i == beatPlaying || i == beatQueued;
            }
            if (padModeNow == PadMode::BeatPads) // the Beat Maker's drum tracks (P4-11)
            {
                const auto& name = beatPadNames[static_cast<std::size_t>(i)];
                look.text = name.isEmpty() ? juce::String("-") : name;
                look.colour = beatRecording ? 0xE0483C : 0xE8A23C;
                look.enabled = name.isNotEmpty();
                look.lit = held;
            }
            if (padModeNow == PadMode::DrumSwap) // the deck's Drum Swap slots (P6-05)
            {
                const auto& name = drumSwapNames[static_cast<std::size_t>(i)];
                const auto bit = 1 << i;
                const bool queuedOn = state.swapQueued >= 0 && (state.swapQueued & bit) && !(state.swapActive & bit);
                const bool queuedOff = state.swapQueued >= 0 && !(state.swapQueued & bit) && (state.swapActive & bit);
                look.text = name.isEmpty() ? juce::String("-") : name + (queuedOn || queuedOff ? " NEXT" : "");
                look.colour = queuedOn || queuedOff ? 0xE8A23C : 0xF0A030;
                look.enabled = state.stemsLoaded; // an empty slot can still be captured into (Shift / right-click)
                look.lit = held || (state.swapActive & bit) != 0 || queuedOn;
            }
            if (padModeNow == PadMode::Sampler) // the sampler's bank
            {
                const auto& st = engine.readState().sampler[static_cast<std::size_t>(
                    samplerBank * engine::Sampler::kSlotsPerBank + i)];
                look.text = juce::String(i + 1) + (st.mode == 1 ? " LOOP" : st.mode == 2 ? " GATE" : "");
                look.colour = 0x3CC4B4;
                look.enabled = st.loaded;
                look.lit = held || st.playing;
            }
            if (padModeNow == PadMode::PadFx) // the app's presets
            {
                look.text = padFxNames[static_cast<std::size_t>(i)];
                look.colour = padFxColours[static_cast<std::size_t>(i)];
                look.enabled = state.loaded && look.text.isNotEmpty();
                look.lit = held || (padFxRelease[static_cast<std::size_t>(i)] ? false
                                                                              : (state.padFxActive & (1u << i)) != 0);
            }
            if (p.getButtonText() != look.text)
                p.setButtonText(look.text);
            const auto rgb = juce::Colour(0xff000000u | look.colour);
            const auto background = !look.enabled ? kPanel : look.lit ? rgb : kPanel.interpolatedWith(rgb, 0.22f);
            if (p.findColour(juce::TextButton::buttonColourId) != background)
            {
                p.setColour(juce::TextButton::buttonColourId, background);
                p.setColour(juce::TextButton::textColourOffId,
                            !look.enabled ? kDim : look.lit ? juce::Colours::black : rgb.brighter(0.4f));
            }
            p.setEnabled(look.enabled);
        }
        return;
    }
    for (int i = 0; i < 8; ++i)
    {
        const int slot = padPage * 8 + i;
        auto& p = *pads[static_cast<std::size_t>(i)];
        const bool set = state.loaded && state.hotCueStart[static_cast<std::size_t>(slot)] >= 0.0;
        juce::String text = juce::String::charToString(static_cast<juce::juce_wchar>('A' + slot));
        if (set && hotCueLabels[static_cast<std::size_t>(slot)].isNotEmpty())
            text << " " << hotCueLabels[static_cast<std::size_t>(slot)];
        const auto& suggested = cueSuggestions[static_cast<std::size_t>(slot)];
        const bool suggestion = !set && state.loaded && suggested.isNotEmpty(); // P6-07: press = take it
        if (suggestion)
            text << " ? " << suggested;
        if (p.getButtonText() != text)
            p.setButtonText(text);
        const auto cueColour = juce::Colour(0xff000000u | hotCueColours[static_cast<std::size_t>(slot)]);
        const auto colour = set ? cueColour : suggestion ? cueColour.withMultipliedBrightness(0.35f) : kPanel;
        if (p.findColour(juce::TextButton::buttonColourId) != colour)
        {
            p.setColour(juce::TextButton::buttonColourId, colour);
            p.setColour(juce::TextButton::textColourOffId, set ? juce::Colours::black : suggestion ? cueColour.brighter(0.5f) : kDim);
        }
        p.setEnabled(state.loaded);
    }
}

void DeckView::Overview::paint(juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    g.setColour(kPanel);
    g.fillRoundedRectangle(area, 4.0f);
    const auto& t = deckView.track;
    const auto& s = deckView.state;
    const bool loading = deckView.preview != nullptr;
    if (!loading && (t == nullptr || t->waveform.overviewPeak[0].empty() || s.lengthSamples <= 0))
        return;
    const auto& w = loading ? *deckView.preview : t->waveform;
    if (w.overviewPeak[0].empty())
        return;
    const int points = static_cast<int>(w.overviewPeak[0].size());
    const float mid = area.getCentreY();
    const float half = area.getHeight() * 0.5f - 2.0f;
    const float playedX =
        loading ? area.getX() : area.getX() + area.getWidth() * static_cast<float>(s.positionSamples / s.lengthSamples);
    const int columns = std::max(1, static_cast<int>(area.getWidth()));
    for (int c = 0; c < columns; ++c)
    {
        // Each pixel column shows the loudest overview point under it, in the 3-band colours; played = dimmed.
        const int from = c * points / columns, to = std::max(from + 1, (c + 1) * points / columns);
        float peaks[3] = {};
        for (int p = from; p < to && p < points; ++p)
            for (int b = 0; b < 3; ++b)
                peaks[b] = std::max(peaks[b], w.overviewPeak[static_cast<std::size_t>(b)][static_cast<std::size_t>(p)]);
        const float x = area.getX() + static_cast<float>(c);
        drawBandColumn(g, x, 1.0f, mid, half, peaks, x < playedX ? 0.35f : 0.95f);
    }

    if (loading)
        return; // no cue or playhead until the track is on the deck
    // The loop (P3-03): a green band over its span.
    if (s.loopActive && s.loopEnd > s.loopStart)
    {
        const float x0 = area.getX() + area.getWidth() * static_cast<float>(s.loopStart / s.lengthSamples);
        const float x1 = area.getX() + area.getWidth() * static_cast<float>(s.loopEnd / s.lengthSamples);
        g.setColour(::devildj::ui::theme::green.withAlpha(0.35f));
        g.fillRect(juce::Rectangle<float>(x0, area.getY(), std::max(2.0f, x1 - x0), area.getHeight()));
    }
    // Memory cues (P3-02): small triangles along the top.
    for (const auto& [at, rgb] : deckView.memoryCues)
    {
        const float x = area.getX() + area.getWidth() * static_cast<float>(at / s.lengthSamples);
        g.setColour(rgb != 0 ? juce::Colour(0xff000000u | rgb) : ::devildj::ui::theme::ink.withAlpha(0.85f));
        juce::Path tri;
        tri.addTriangle(x - 4.0f, area.getY(), x + 4.0f, area.getY(), x, area.getY() + 6.0f);
        g.fillPath(tri);
    }
    // Hot cue markers (P3-01): a coloured tick with its letter.
    g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
    for (int c = 0; c < 16; ++c)
    {
        const double at = s.hotCueStart[static_cast<std::size_t>(c)];
        if (at < 0.0)
            continue;
        const float x = area.getX() + area.getWidth() * static_cast<float>(at / s.lengthSamples);
        g.setColour(juce::Colour(0xff000000u | deckView.hotCueColours[static_cast<std::size_t>(c)]));
        g.fillRect(x - 0.5f, area.getY(), 1.5f, area.getHeight());
        g.fillRect(x, area.getBottom() - 10.0f, 9.0f, 10.0f);
        g.setColour(juce::Colours::black);
        g.drawText(juce::String::charToString(static_cast<juce::juce_wchar>('A' + c)),
                   juce::Rectangle<float>(x, area.getBottom() - 10.0f, 9.0f, 10.0f), juce::Justification::centred);
    }
    // Cue marker and playhead.
    const float cueX = area.getX() + area.getWidth() * static_cast<float>(s.cuePointSamples / s.lengthSamples);
    g.setColour(kCueColour);
    juce::Path marker;
    marker.addTriangle(cueX - 5.0f, area.getY(), cueX + 5.0f, area.getY(), cueX, area.getY() + 7.0f);
    g.fillPath(marker);
    g.fillRect(cueX - 0.5f, area.getY(), 1.0f, area.getHeight());
    if (s.slipping) // slip (P3-04): the shadow playhead
    {
        const float x = area.getX() + area.getWidth() * static_cast<float>(s.slipPositionSamples / s.lengthSamples);
        g.setColour(::devildj::ui::theme::amber);
        g.fillRect(x - 1.0f, area.getY(), 2.0f, area.getHeight());
    }
    g.setColour(::devildj::ui::theme::ink);
    g.fillRect(playedX - 1.0f, area.getY(), 2.0f, area.getHeight());
}

void DeckView::Overview::seekToX(float x)
{
    const auto& s = deckView.state;
    if (!s.loaded)
        return;
    deckView.engine.send(engine::Seek{deckView.deck, sampleForX(x, getLocalBounds().toFloat(), s.lengthSamples)});
}

void DeckView::Overview::mouseDown(const juce::MouseEvent& e)
{
    seekToX(e.position.x);
}

void DeckView::Overview::mouseDrag(const juce::MouseEvent& e)
{
    seekToX(e.position.x);
}

} // namespace devildj::ui
