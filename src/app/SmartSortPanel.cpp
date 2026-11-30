#include "SmartSortPanel.h"
#include "ui/Theme.h"

#include "library/Connection.h"
#include "library/PlaylistRepository.h"
#include "library/TrackRepository.h"
#include "matcher/Camelot.h"
#include "matcher/CandidateQuery.h"

#include <chrono>
#include <ctime>
#include <set>
#include <unordered_map>

namespace devildj::app
{

namespace
{
const juce::Colour& kBackground = ::devildj::ui::theme::ground;
const juce::Colour& kPlot = ::devildj::ui::theme::well;
const juce::Colour& kText = ::devildj::ui::theme::text;
const juce::Colour& kDim = ::devildj::ui::theme::dim;
const juce::Colour& kAccent = ::devildj::ui::theme::accent;
const juce::Colour& kEnergy = ::devildj::ui::theme::gold;
const juce::Colour& kGood = ::devildj::ui::theme::blue;
using Shape = matcher::EnergyArc::Shape;
constexpr Shape kShapes[] = {Shape::None, Shape::WarmUp, Shape::Peak, Shape::Wave, Shape::CoolDown, Shape::Custom};
} // namespace

SmartSortOutput runSmartSort(library::Connection& db, std::int64_t playlistId, const matcher::Weights& weights,
                             const matcher::SortOptions& options)
{
    const auto started = std::chrono::steady_clock::now();
    SmartSortOutput out;
    const auto ids = library::PlaylistRepository(db).trackIds(playlistId);
    const auto candidates = matcher::loadCandidates(db, matcher::Scope{playlistId}, 0, 0,
                                                    static_cast<std::int64_t>(std::time(nullptr)));
    std::unordered_map<std::int64_t, const matcher::TrackInfo*> byId;
    for (const auto& c : candidates)
        byId[c.id] = &c;
    std::vector<matcher::TrackInfo> tracks;
    std::vector<std::int64_t> others;
    std::set<std::int64_t> taken;
    for (const auto id : ids)
    {
        const auto it = byId.find(id);
        if (it != byId.end() && taken.insert(id).second)
            tracks.push_back(*it->second);
        else
            others.push_back(id);
    }
    if (tracks.size() < 2)
    {
        out.error = "Smart Sort needs at least 2 analyzed tracks (BPM and key) in the playlist";
        return out;
    }
    const auto problem = matcher::buildProblem(tracks, weights);
    out.result = matcher::smartSort(problem, options, started);
    library::TrackRepository repo(db);
    for (const int k : out.result.order)
    {
        const auto& t = tracks[static_cast<std::size_t>(k)];
        SmartSortOutput::Row row;
        row.id = t.id;
        row.energy = t.energy;
        row.key = t.key;
        if (const auto info = repo.get(t.id))
        {
            row.title = juce::String::fromUTF8(info->title.c_str());
            row.artist = juce::String::fromUTF8(info->artist.c_str());
        }
        out.rows.push_back(row);
        out.trackIds.push_back(t.id);
    }
    out.trackIds.insert(out.trackIds.end(), others.begin(), others.end());
    out.unsorted = static_cast<int>(others.size());
    out.seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
    return out;
}

// ---- FlowView ----

void FlowView::setArc(const matcher::EnergyArc& arc)
{
    currentArc = arc;
    repaint();
}

void FlowView::setResult(const SmartSortOutput* o)
{
    output = o;
    weakest.clear();
    if (output != nullptr)
        weakest = matcher::weakestTransitions(output->result,
                                              std::max(3, static_cast<int>(output->result.transitions.size()) / 10));
    repaint();
}

juce::Rectangle<float> FlowView::plot() const
{
    return getLocalBounds().toFloat().reduced(8.0f).withTrimmedBottom(70.0f);
}

void FlowView::paint(juce::Graphics& g)
{
    g.fillAll(kPlot);
    const auto p = plot();
    g.setColour(::devildj::ui::theme::ink.withAlpha(0.08f));
    for (int i = 1; i < 10; ++i)
        g.drawHorizontalLine(static_cast<int>(p.getY() + p.getHeight() * i / 10.0f), p.getX(), p.getRight());
    const auto y = [&](double energy) { return p.getBottom() - static_cast<float>(std::clamp(energy, 0.0, 1.0)) * p.getHeight(); };

    // The arc.
    if (currentArc.shape != Shape::None)
    {
        juce::Path arcPath;
        for (int i = 0; i <= 100; ++i)
        {
            const float x = p.getX() + p.getWidth() * static_cast<float>(i) / 100.0f;
            const float yy = y(currentArc.at(i / 100.0));
            i == 0 ? arcPath.startNewSubPath(x, yy) : arcPath.lineTo(x, yy);
        }
        g.setColour(kDim);
        g.strokePath(arcPath, juce::PathStrokeType(2.0f));
        if (currentArc.shape == Shape::Custom)
            for (std::size_t i = 0; i < currentArc.custom.size(); ++i)
                g.fillEllipse(juce::Rectangle<float>(8.0f, 8.0f).withCentre(
                    {p.getX() + p.getWidth() * static_cast<float>(i) / static_cast<float>(currentArc.custom.size() - 1),
                     y(currentArc.custom[i])}));
    }
    g.setFont(juce::FontOptions(12.0f));
    if (output == nullptr || output->rows.empty())
    {
        g.setColour(kDim);
        g.drawText("The energy plan (drag on it to draw your own). SORT to order the playlist along it.", p.reduced(8.0f),
                   juce::Justification::topLeft, true);
        return;
    }
    const auto& rows = output->rows;
    const int n = static_cast<int>(rows.size());
    const auto x = [&](int k) { return p.getX() + (n > 1 ? p.getWidth() * static_cast<float>(k) / static_cast<float>(n - 1) : p.getWidth() / 2); };

    // The energy along the order.
    juce::Path line;
    bool started = false;
    for (int k = 0; k < n; ++k)
        if (const auto& e = rows[static_cast<std::size_t>(k)].energy)
        {
            started ? line.lineTo(x(k), y(*e)) : line.startNewSubPath(x(k), y(*e));
            started = true;
        }
    g.setColour(kEnergy);
    g.strokePath(line, juce::PathStrokeType(1.5f));
    if (n <= 120)
        for (int k = 0; k < n; ++k)
            if (const auto& e = rows[static_cast<std::size_t>(k)].energy)
                g.fillEllipse(juce::Rectangle<float>(5.0f, 5.0f).withCentre({x(k), y(*e)}));

    // The keys and one bar per transition.
    auto bars = getLocalBounds().toFloat().reduced(8.0f).withTop(p.getBottom() + 22.0f);
    const auto& t = output->result.transitions;
    for (int k = 0; k + 1 < n && k < static_cast<int>(t.size()); ++k)
    {
        const bool weak = std::find(weakest.begin(), weakest.end(), k) != weakest.end();
        const float h = std::clamp(static_cast<float>(t[static_cast<std::size_t>(k)]), 0.02f, 1.0f) * bars.getHeight();
        const float x0 = x(k), x1 = x(k + 1);
        g.setColour(weak ? kAccent : kGood.withAlpha(0.7f));
        g.fillRect(juce::Rectangle<float>(x0 + 1.0f, bars.getBottom() - h, std::max(1.0f, x1 - x0 - 2.0f), h));
    }
    if (static_cast<float>(n) * 26.0f < p.getWidth())
    {
        g.setColour(kText);
        for (int k = 0; k < n; ++k)
            g.drawText(juce::String(matcher::camelotCode(rows[static_cast<std::size_t>(k)].key)),
                       juce::Rectangle<float>(x(k) - 14.0f, p.getBottom() + 4.0f, 28.0f, 14.0f), juce::Justification::centred);
    }
}

void FlowView::drawAt(juce::Point<float> at)
{
    const auto p = plot();
    if (p.getWidth() <= 0.0f || p.getHeight() <= 0.0f)
        return;
    if (currentArc.shape != Shape::Custom)
    {
        const auto from = currentArc.shape == Shape::None ? matcher::EnergyArc::preset(Shape::WarmUp) : currentArc;
        currentArc.custom = from.sampled(matcher::EnergyArc::kCustomPoints);
        currentArc.shape = Shape::Custom;
    }
    const double fx = std::clamp((at.x - p.getX()) / p.getWidth(), 0.0f, 1.0f);
    const double fy = std::clamp((p.getBottom() - at.y) / p.getHeight(), 0.0f, 1.0f);
    const auto i = static_cast<std::size_t>(std::lround(fx * (matcher::EnergyArc::kCustomPoints - 1)));
    currentArc.custom[i] = fy;
    repaint();
    if (onArcDrawn)
        onArcDrawn(currentArc);
}

void FlowView::mouseDown(const juce::MouseEvent& e)
{
    if (plot().contains(e.position))
        drawAt(e.position);
}

void FlowView::mouseDrag(const juce::MouseEvent& e)
{
    if (plot().contains(e.mouseDownPosition))
        drawAt(e.position);
}

// ---- SmartSortPanel ----

SmartSortPanel::SmartSortPanel(juce::String playlistName, int trackCount)
    : name(std::move(playlistName))
    , count(trackCount)
{
    for (const auto s : kShapes)
        arcChoice.addItem(matcher::EnergyArc::name(s), static_cast<int>(s) + 1);
    arcChoice.setSelectedId(static_cast<int>(Shape::WarmUp) + 1, juce::dontSendNotification);
    arcChoice.onChange = [this]
    {
        const auto shape = static_cast<Shape>(std::max(0, arcChoice.getSelectedId() - 1));
        if (shape != Shape::Custom || flowView.arc().shape != Shape::Custom)
            flowView.setArc(matcher::EnergyArc::preset(shape));
    };
    flowView.setArc(matcher::EnergyArc::preset(Shape::WarmUp));
    flowView.onArcDrawn = [this](const matcher::EnergyArc&)
    { arcChoice.setSelectedId(static_cast<int>(Shape::Custom) + 1, juce::dontSendNotification); };
    keepFirst.setColour(juce::ToggleButton::textColourId, kText);
    sort.setTooltip("Order the playlist: the best transitions along the energy plan (a couple of seconds)");
    sort.onClick = [this]
    {
        if (!onSort)
            return;
        sort.setEnabled(false);
        setStatus("Sorting...");
        onSort(options());
    };
    save.setTooltip("A new playlist in this order (\"... (Smart Sort)\"); the original stays as it is");
    save.setColour(juce::TextButton::buttonColourId, kAccent.darker(0.4f));
    save.setEnabled(false);
    save.onClick = [this]
    {
        if (output && onSave)
            onSave(*output);
    };
    weakList.setMultiLine(true);
    weakList.setReadOnly(true);
    weakList.setColour(juce::TextEditor::backgroundColourId, kPlot);
    weakList.setColour(juce::TextEditor::textColourId, kText);
    weakList.setColour(juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    for (auto* c : std::initializer_list<juce::Component*>{&arcChoice, &keepFirst, &sort, &save, &flowView, &weakList})
        addAndMakeVisible(*c);
    setSize(900, 560);
}

SmartSortPanel::~SmartSortPanel() = default;

matcher::SortOptions SmartSortPanel::options() const
{
    matcher::SortOptions o;
    o.arc = flowView.arc();
    o.keepFirst = keepFirst.getToggleState();
    return o;
}

void SmartSortPanel::setStatus(const juce::String& text)
{
    status = text;
    repaint();
}

void SmartSortPanel::setResult(SmartSortOutput o)
{
    output = std::move(o);
    sort.setEnabled(true);
    const auto& r = *output;
    if (r.error.isNotEmpty())
    {
        flowView.setResult(nullptr);
        save.setEnabled(false);
        weakList.setText({});
        setStatus(r.error);
        return;
    }
    flowView.setResult(&r);
    save.setEnabled(true);
    juce::String weak = "Weakest transitions (red in the flow):\n";
    const auto label = [&](std::size_t k)
    {
        const auto& row = r.rows[k];
        const auto title = row.title.isNotEmpty() ? row.title : juce::String("#") + juce::String(row.id);
        return (row.artist.isNotEmpty() ? row.artist + " - " : juce::String()) + title;
    };
    for (const int k : matcher::weakestTransitions(r.result, 8))
        weak << juce::String(k + 1) << " -> " << juce::String(k + 2) << "   "
             << juce::String(r.result.transitions[static_cast<std::size_t>(k)], 2) << "   " << label(static_cast<std::size_t>(k))
             << "  ->  " << label(static_cast<std::size_t>(k) + 1) << "\n";
    weakList.setText(weak, false);
    juce::String text = "Sorted " + juce::String(r.rows.size()) + " tracks in " + juce::String(r.seconds, 1) + " s";
    if (r.unsorted > 0)
        text << " - " << r.unsorted << " not analyzed (or twice in the list) stay at the end";
    setStatus(text);
}

void SmartSortPanel::resized()
{
    auto area = getLocalBounds().reduced(12);
    area.removeFromTop(26);
    auto row = area.removeFromTop(28);
    arcChoice.setBounds(row.removeFromLeft(260));
    row.removeFromLeft(10);
    keepFirst.setBounds(row.removeFromLeft(200));
    sort.setBounds(row.removeFromLeft(90));
    save.setBounds(row.removeFromRight(190));
    area.removeFromTop(8);
    area.removeFromBottom(24); // status
    weakList.setBounds(area.removeFromBottom(130));
    area.removeFromBottom(8);
    flowView.setBounds(area);
}

void SmartSortPanel::paint(juce::Graphics& g)
{
    g.fillAll(kBackground);
    auto area = getLocalBounds().reduced(12);
    g.setColour(kText);
    g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    g.drawText("Smart Sort: " + name + " (" + juce::String(count) + " tracks)", area.removeFromTop(26),
               juce::Justification::centredLeft, true);
    g.setFont(juce::FontOptions(13.0f));
    g.setColour(kDim);
    g.drawText(status, area.removeFromBottom(22), juce::Justification::centredLeft, true);
}

} // namespace devildj::app
