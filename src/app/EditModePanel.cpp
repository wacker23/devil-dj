#include "EditModePanel.h"
#include "ui/Theme.h"

#include <algorithm>
#include <cmath>

namespace devildj::app
{

namespace
{
const juce::Colour& kBackground = ::devildj::ui::theme::ground;
const juce::Colour& kText = ::devildj::ui::theme::text;
const juce::Colour& kDim = ::devildj::ui::theme::dim;
const juce::Colour& kAccent = ::devildj::ui::theme::accent;
constexpr int kPeakBlock = 512;
constexpr int kMaxUndo = 100;

juce::Colour pieceColour(long long sourceStart, long long sourceLength, float brightness)
{
    const float where = sourceLength > 0 ? static_cast<float>(sourceStart) / static_cast<float>(sourceLength) : 0.0f;
    return juce::Colour::fromHSV(0.85f * where, 0.55f, brightness, 1.0f);
}
} // namespace

EditModePanel::EditModePanel(std::shared_ptr<const engine::TrackBuffer> t, util::Beatgrid g,
                             library::StoredPhrases phrases, juce::String n)
    : track(std::move(t))
    , grid(g)
    , name(std::move(n))
{
    sourceLength = track != nullptr ? track->numSamples() : 0;
    current = TrackEdit::whole(sourceLength);
    sections = paletteSections(phrases, grid, track != nullptr ? track->sampleRate : 0.0, sourceLength);

    if (track != nullptr && sourceLength > 0)
    {
        const int channels = track->audio.getNumChannels();
        peaks.resize(static_cast<std::size_t>((sourceLength + kPeakBlock - 1) / kPeakBlock));
        for (std::size_t b = 0; b < peaks.size(); ++b)
        {
            const int start = static_cast<int>(b) * kPeakBlock;
            const int count = std::min(kPeakBlock, static_cast<int>(sourceLength) - start);
            float peak = 0.0f;
            for (int c = 0; c < channels; ++c)
                peak = std::max(peak, track->audio.getMagnitude(c, start, count));
            peaks[b] = peak;
        }
    }

    cutButton.onClick = [this] { cut(); };
    copyButton.onClick = [this] { copy(); };
    pasteButton.onClick = [this] { paste(); };
    deleteButton.onClick = [this] { remove(); };
    undoButton.onClick = [this] { undo(); };
    redoButton.onClick = [this] { redo(); };
    introButton.onClick = [this] { extend(false); };
    outroButton.onClick = [this] { extend(true); };
    renderButton.onClick = [this] { render(); };
    cutButton.setTooltip("Cut the selected bars (Ctrl+X)");
    copyButton.setTooltip("Copy the selected bars (Ctrl+C)");
    pasteButton.setTooltip("Put the copied bars in at the cursor, or in place of the selection (Ctrl+V)");
    deleteButton.setTooltip("Delete the selected bars (Delete)");
    introButton.setTooltip("Play the first bars (from the first downbeat) once more");
    outroButton.setTooltip("Play the last complete bars once more");
    renderButton.setTooltip("Render the edit to a new WAV file and add it to the library");
    renderButton.setColour(juce::TextButton::buttonColourId, kAccent.darker(0.4f));
    for (auto* b : {&cutButton, &copyButton, &pasteButton, &deleteButton, &undoButton, &redoButton, &introButton,
                    &outroButton, &renderButton})
    {
        b->setWantsKeyboardFocus(false);
        addAndMakeVisible(*b);
    }
    for (const int n2 : {1, 2, 4, 8, 16, 32})
        barsBox.addItem(juce::String(n2) + (n2 == 1 ? " bar" : " bars"), n2);
    barsBox.setSelectedId(8, juce::dontSendNotification);
    barsBox.setTooltip("How many bars INTRO + / OUTRO + repeat");
    barsBox.setWantsKeyboardFocus(false);
    addAndMakeVisible(barsBox);

    const double rate = track != nullptr ? track->sampleRate : 0.0;
    for (int i = 0; i < static_cast<int>(sections.size()); ++i)
    {
        const auto& s = sections[static_cast<std::size_t>(i)];
        const auto count = static_cast<int>(downbeats(grid, s.start, s.end).size());
        auto b = std::make_unique<juce::TextButton>(juce::String(i + 1) + " . " + juce::String(count));
        b->setColour(juce::TextButton::buttonColourId, pieceColour(s.start, sourceLength, 0.45f));
        b->setTooltip("Section " + juce::String(i + 1) + ": " + timeText(s.start) + " - " + timeText(s.end) + ", " +
                      juce::String(count) + " bars (" + juce::String(rate > 0.0 ? s.length() / rate : 0.0, 1) +
                      " s) - click to put it in at the cursor");
        b->setWantsKeyboardFocus(false);
        b->onClick = [this, i] { insertSection(i); };
        addAndMakeVisible(*b);
        sectionButtons.push_back(std::move(b));
    }
    setWantsKeyboardFocus(true);
    changed();
    setSize(1000, 360);
}

EditModePanel::~EditModePanel() = default;

int EditModePanel::bars() const noexcept
{
    return std::max(1, barsBox.getSelectedId());
}

void EditModePanel::setBars(int n)
{
    barsBox.setSelectedId(n, juce::dontSendNotification);
}

void EditModePanel::select(long long from, long long to)
{
    if (from > to)
        std::swap(from, to);
    selFrom = snapToBar(lines, from);
    selTo = snapToBar(lines, to);
    repaint();
}

void EditModePanel::apply(TrackEdit next)
{
    if (next == current)
        return;
    undoStack.push_back(std::move(current));
    if (static_cast<int>(undoStack.size()) > kMaxUndo)
        undoStack.erase(undoStack.begin());
    redoStack.clear();
    current = std::move(next);
    changed();
}

void EditModePanel::changed()
{
    lines = barLines(current, grid);
    const auto n = current.length();
    selFrom = snapToBar(lines, std::clamp(selFrom, 0LL, n));
    selTo = snapToBar(lines, std::clamp(selTo, selFrom, n));
    undoButton.setEnabled(!undoStack.empty());
    redoButton.setEnabled(!redoStack.empty());
    pasteButton.setEnabled(!clipboard.empty());
    renderButton.setEnabled(n > 0);
    repaint();
}

void EditModePanel::cut()
{
    if (selTo <= selFrom)
        return setStatus("Select some bars first (drag on the timeline)");
    clipboard = extract(current, selFrom, selTo);
    const auto at = selFrom;
    apply(erased(current, selFrom, selTo));
    select(at, at);
    changed();
}

void EditModePanel::copy()
{
    if (selTo <= selFrom)
        return setStatus("Select some bars first (drag on the timeline)");
    clipboard = extract(current, selFrom, selTo);
    setStatus("Copied " + timeText(selTo - selFrom));
    changed();
}

void EditModePanel::paste()
{
    if (clipboard.empty())
        return;
    long long added = 0;
    for (const auto& p : clipboard)
        added += p.length();
    const auto at = selFrom;
    apply(inserted(erased(current, selFrom, selTo), at, clipboard));
    select(at, at + added);
}

void EditModePanel::remove()
{
    if (selTo <= selFrom)
        return;
    const auto at = selFrom;
    apply(erased(current, selFrom, selTo));
    select(at, at);
}

void EditModePanel::undo()
{
    if (undoStack.empty())
        return;
    redoStack.push_back(std::move(current));
    current = std::move(undoStack.back());
    undoStack.pop_back();
    changed();
}

void EditModePanel::redo()
{
    if (redoStack.empty())
        return;
    undoStack.push_back(std::move(current));
    current = std::move(redoStack.back());
    redoStack.pop_back();
    changed();
}

void EditModePanel::extend(bool outro)
{
    auto next = outro ? extendOutro(current, grid, bars()) : extendIntro(current, grid, bars());
    if (next == current)
        return setStatus("The edit doesn't have " + juce::String(bars()) + " complete bars to repeat");
    apply(std::move(next));
}

void EditModePanel::insertSection(int index)
{
    if (index < 0 || index >= static_cast<int>(sections.size()))
        return;
    const auto& s = sections[static_cast<std::size_t>(index)];
    const auto at = selFrom;
    apply(inserted(erased(current, selFrom, selTo), at, {s}));
    select(at, at + s.length());
}

void EditModePanel::render()
{
    if (current.length() > 0 && onRender)
        onRender(current);
}

void EditModePanel::setStatus(const juce::String& text)
{
    status = text;
    repaint();
}

juce::String EditModePanel::timeText(long long samples) const
{
    const double rate = track != nullptr && track->sampleRate > 0.0 ? track->sampleRate : 48000.0;
    const double seconds = static_cast<double>(samples) / rate;
    const int minutes = static_cast<int>(seconds / 60.0);
    return juce::String(minutes) + ":" + juce::String(seconds - 60.0 * minutes, 1).paddedLeft('0', 4);
}

juce::Rectangle<int> EditModePanel::timelineArea() const
{
    return getLocalBounds().reduced(12).withTrimmedTop(26).withHeight(170);
}

long long EditModePanel::positionAt(int x) const
{
    const auto area = timelineArea();
    const auto n = current.length();
    if (area.getWidth() <= 0 || n <= 0)
        return 0;
    const double t = std::clamp(static_cast<double>(x - area.getX()) / area.getWidth(), 0.0, 1.0);
    return std::llround(t * static_cast<double>(n));
}

int EditModePanel::xAt(long long out) const
{
    const auto area = timelineArea();
    const auto n = current.length();
    if (n <= 0)
        return area.getX();
    return area.getX() + static_cast<int>(std::lround(static_cast<double>(out) / static_cast<double>(n) * area.getWidth()));
}

void EditModePanel::mouseDown(const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    if (!timelineArea().contains(e.getPosition()))
        return;
    dragAnchor = positionAt(e.x);
    select(dragAnchor, dragAnchor);
}

void EditModePanel::mouseDrag(const juce::MouseEvent& e)
{
    if (!timelineArea().contains(e.getMouseDownPosition()))
        return;
    select(dragAnchor, positionAt(e.x));
}

bool EditModePanel::keyPressed(const juce::KeyPress& key)
{
    const auto mods = key.getModifiers();
    const auto code = juce::CharacterFunctions::toUpperCase(static_cast<juce::juce_wchar>(key.getKeyCode()));
    if (mods.isCommandDown())
    {
        if (code == 'X')
            return cut(), true;
        if (code == 'C')
            return copy(), true;
        if (code == 'V')
            return paste(), true;
        if (code == 'Z' && mods.isShiftDown())
            return redo(), true;
        if (code == 'Z')
            return undo(), true;
        if (code == 'Y')
            return redo(), true;
    }
    if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey)
        return remove(), true;
    if (key.isKeyCode(juce::KeyPress::leftKey) || key.isKeyCode(juce::KeyPress::rightKey))
    {
        // The cursor (or the selection's end, with Shift) one bar line left / right.
        const bool right = key.isKeyCode(juce::KeyPress::rightKey);
        const long long from = mods.isShiftDown() ? selTo : selFrom;
        auto it = std::lower_bound(lines.begin(), lines.end(), from);
        long long to = from;
        if (right && it != lines.end())
            to = (*it == from && it + 1 != lines.end()) ? *(it + 1) : *it;
        else if (!right && it != lines.begin())
            to = *(it - 1);
        if (mods.isShiftDown())
            select(selFrom, to);
        else
            select(to, to);
        return true;
    }
    return false;
}

void EditModePanel::resized()
{
    auto area = getLocalBounds().reduced(12);
    area.removeFromTop(26 + 170 + 26);
    auto row = area.removeFromTop(30);
    for (auto* b : {&cutButton, &copyButton, &pasteButton, &deleteButton})
        b->setBounds(row.removeFromLeft(74).reduced(2, 0));
    row.removeFromLeft(10);
    for (auto* b : {&undoButton, &redoButton})
        b->setBounds(row.removeFromLeft(66).reduced(2, 0));
    row.removeFromLeft(10);
    introButton.setBounds(row.removeFromLeft(80).reduced(2, 0));
    outroButton.setBounds(row.removeFromLeft(80).reduced(2, 0));
    barsBox.setBounds(row.removeFromLeft(90).reduced(2, 2));
    renderButton.setBounds(row.removeFromRight(170).reduced(2, 0));
    area.removeFromTop(10 + 20); // "Sections" header
    const int w = 62, h = 28;
    int x = area.getX(), y = area.getY();
    for (auto& b : sectionButtons)
    {
        if (x + w > area.getRight())
        {
            x = area.getX();
            y += h + 4;
        }
        b->setBounds(x, y, w - 4, h);
        x += w;
    }
}

void EditModePanel::paint(juce::Graphics& g)
{
    g.fillAll(kBackground);
    auto area = getLocalBounds().reduced(12);
    g.setColour(kText);
    g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    g.drawText("Edit: " + name, area.removeFromTop(26), juce::Justification::centredLeft, true);

    const auto tl = timelineArea();
    g.setColour(::devildj::ui::theme::well);
    g.fillRect(tl);
    const auto n = current.length();
    // The pieces, tinted by their place in the track.
    long long offset = 0;
    for (const auto& p : current.pieces)
    {
        const int x0 = xAt(offset), x1 = xAt(offset + p.length());
        g.setColour(pieceColour(p.start, sourceLength, 0.32f));
        g.fillRect(x0, tl.getY(), std::max(1, x1 - x0), tl.getHeight());
        offset += p.length();
    }
    // The waveform.
    if (n > 0 && !peaks.empty())
    {
        const float mid = static_cast<float>(tl.getCentreY()), half = tl.getHeight() * 0.45f;
        g.setColour(kText.withAlpha(0.75f));
        for (int x = tl.getX(); x < tl.getRight(); ++x)
        {
            const auto a = positionAt(x), b = std::max(a + 1, positionAt(x + 1));
            float peak = 0.0f;
            for (const auto& p : extract(current, a, b))
            {
                const auto from = static_cast<std::size_t>(std::max(0LL, p.start) / kPeakBlock);
                const auto to = std::min(peaks.size(), static_cast<std::size_t>((p.end + kPeakBlock - 1) / kPeakBlock));
                for (auto i = from; i < to; ++i)
                    peak = std::max(peak, peaks[i]);
            }
            const float hgt = std::min(1.0f, peak) * half;
            g.drawVerticalLine(x, mid - hgt, mid + hgt);
        }
    }
    // Bar lines (each fourth one brighter), the piece starts (cuts) brightest.
    const bool dense = lines.size() > static_cast<std::size_t>(tl.getWidth() / 4);
    for (std::size_t i = 0; i < lines.size(); ++i)
    {
        if (dense && i % 4 != 0)
            continue;
        g.setColour(::devildj::ui::theme::ink.withAlpha(i % 4 == 0 ? 0.22f : 0.1f));
        g.drawVerticalLine(xAt(lines[i]), static_cast<float>(tl.getY()), static_cast<float>(tl.getBottom()));
    }
    g.setColour(::devildj::ui::theme::ink);
    for (int i = 1; i < static_cast<int>(current.pieces.size()); ++i)
        g.fillRect(xAt(current.pieceStart(i)) - 1, tl.getY(), 2, tl.getHeight());
    // The selection / cursor.
    if (selTo > selFrom)
    {
        g.setColour(::devildj::ui::theme::gold.withAlpha(0.25f));
        g.fillRect(juce::Rectangle<int>::leftTopRightBottom(xAt(selFrom), tl.getY(), xAt(selTo), tl.getBottom()));
    }
    g.setColour(::devildj::ui::theme::gold);
    g.fillRect(xAt(selFrom) - 1, tl.getY(), 2, tl.getHeight());
    g.setColour(kDim);
    g.drawRect(tl);

    // The info line.
    auto info = area.withTrimmedTop(170).removeFromTop(26);
    // Complete bars: neighbouring bar lines inside [from, to] at least 90 % of a bar apart (not the lead-in or the
    // tail after the last downbeat).
    const double rate = track != nullptr ? track->sampleRate : 0.0;
    const double bar = grid.firstBpm() > 0.0 ? util::Beatgrid::kBeatsPerBar * 60.0 / grid.firstBpm() * rate : 0.0;
    const auto barsIn = [this, bar](long long from, long long to)
    {
        int count = 0;
        for (std::size_t i = 0; i + 1 < lines.size(); ++i)
            count += lines[i] >= from && lines[i + 1] <= to &&
                             static_cast<double>(lines[i + 1] - lines[i]) >= 0.9 * bar
                         ? 1
                         : 0;
        return count;
    };
    juce::String text = "Edit " + timeText(n) + ", " + juce::String(barsIn(0, n)) + " bars (the track: " +
                        timeText(sourceLength) + ")";
    if (selTo > selFrom)
        text << "   Selected: " << timeText(selFrom) << " - " << timeText(selTo) << ", " << barsIn(selFrom, selTo)
             << " bars";
    else
        text << "   Cursor: " << timeText(selFrom);
    if (grid.empty())
        text = "This track has no beatgrid yet - analyze it (or tap the tempo) to edit it on its bars";
    g.setColour(kText);
    g.setFont(juce::FontOptions(13.0f));
    g.drawText(text, info, juce::Justification::centredLeft, true);
    g.setColour(kDim);
    g.drawText(status, info, juce::Justification::centredRight, true);

    auto header = getLocalBounds().reduced(12);
    header = header.withTop(cutButton.getBottom() + 10).withHeight(20);
    g.drawText(sections.empty() ? juce::String("Sections: none (the track needs a beatgrid)")
                                : "Sections of the track (the numbers: section . bars) - click one to put it in at the cursor",
               header, juce::Justification::centredLeft, true);
}

} // namespace devildj::app
