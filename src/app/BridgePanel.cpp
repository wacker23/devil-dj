#include "BridgePanel.h"
#include "ui/Theme.h"

namespace devildj::app
{

namespace
{
const juce::Colour& kBackground = ::devildj::ui::theme::ground;
const juce::Colour& kRow = ::devildj::ui::theme::well;
const juce::Colour& kText = ::devildj::ui::theme::text;
const juce::Colour& kDim = ::devildj::ui::theme::dim;
const juce::Colour& kAccent = ::devildj::ui::theme::accent;
const juce::Colour& kGood = ::devildj::ui::theme::blue;
constexpr int kRowHeight = 104;

juce::Colour hopColour(double s)
{
    return s >= 0.75 ? kGood : s >= 0.6 ? ::devildj::ui::theme::gold : kAccent;
}
} // namespace

BridgePanel::BridgePanel(juce::String f, juce::String t, std::vector<Path> p, juce::String s)
    : from(std::move(f))
    , to(std::move(t))
    , paths(std::move(p))
    , status(std::move(s))
{
    for (int i = 0; i < static_cast<int>(paths.size()); ++i)
    {
        auto load = std::make_unique<juce::TextButton>("LOAD NEXT");
        load->setTooltip("The path's next track onto the idle deck");
        load->onClick = [this, i]
        {
            if (onLoadNext)
                onLoadNext(i);
        };
        auto save = std::make_unique<juce::TextButton>("SAVE AS PLAYLIST");
        save->setTooltip("A playlist of this path, in order");
        save->onClick = [this, i]
        {
            if (onSave)
                onSave(i);
        };
        addAndMakeVisible(*load);
        addAndMakeVisible(*save);
        loads.push_back(std::move(load));
        saves.push_back(std::move(save));
    }
    setSize(760, 90 + std::max(1, static_cast<int>(paths.size())) * (kRowHeight + 8) + 30);
}

BridgePanel::~BridgePanel() = default;

void BridgePanel::setStatus(const juce::String& text)
{
    status = text;
    repaint();
}

juce::Rectangle<int> BridgePanel::rowArea(int index) const
{
    return getLocalBounds().reduced(12).withTrimmedTop(56).withHeight(kRowHeight).translated(0, index * (kRowHeight + 8));
}

void BridgePanel::resized()
{
    for (int i = 0; i < static_cast<int>(paths.size()); ++i)
    {
        auto buttons = rowArea(i).reduced(10).removeFromBottom(26);
        saves[static_cast<std::size_t>(i)]->setBounds(buttons.removeFromRight(150));
        buttons.removeFromRight(8);
        loads[static_cast<std::size_t>(i)]->setBounds(buttons.removeFromRight(110));
    }
}

void BridgePanel::paint(juce::Graphics& g)
{
    g.fillAll(kBackground);
    auto area = getLocalBounds().reduced(12);
    g.setColour(kText);
    g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    g.drawText("Get me to: " + to, area.removeFromTop(24), juce::Justification::centredLeft, true);
    g.setFont(juce::FontOptions(13.0f));
    g.setColour(kDim);
    g.drawText("from " + from, area.removeFromTop(22), juce::Justification::centredLeft, true);
    if (paths.empty())
    {
        g.setColour(kText);
        g.drawText("No way there in up to 3 mixable steps (tempo within 8 %, keys that work). Try a track closer to it, "
                   "or bring the target in with a cut or an effect.",
                   area.withTrimmedTop(10).removeFromTop(60), juce::Justification::topLeft, true);
    }
    for (int i = 0; i < static_cast<int>(paths.size()); ++i)
    {
        const auto& p = paths[static_cast<std::size_t>(i)];
        auto row = rowArea(i);
        g.setColour(kRow);
        g.fillRoundedRectangle(row.toFloat(), 6.0f);
        row = row.reduced(10);
        g.setColour(kDim);
        const auto hops = p.scores.size();
        g.drawText(juce::String(i + 1) + ".  " + (hops == 1 ? juce::String("straight in") : juce::String(hops - 1) +
                   (hops == 2 ? " track" : " tracks") + " in between") + "   -   " +
                   juce::String(juce::roundToInt(100.0 * p.quality)) + " % on average",
                   row.removeFromTop(18), juce::Justification::centredLeft, true);
        // The tracks, each hop's score between them.
        auto line = row.removeFromTop(44);
        const int n = p.names.size();
        const int w = n > 0 ? line.getWidth() / n : line.getWidth();
        for (int k = 0; k < n; ++k)
        {
            auto box = line.removeFromLeft(w).reduced(4, 2);
            g.setColour(k == 0 || k == n - 1 ? kDim : kText);
            g.drawFittedText(p.names[k], box.withTrimmedRight(k + 1 < n ? 34 : 0), juce::Justification::centredLeft, 2);
            if (k + 1 < n)
            {
                const double s = p.scores[static_cast<std::size_t>(k)];
                g.setColour(hopColour(s));
                g.drawText(juce::String(juce::roundToInt(100.0 * s)) + " >", box.removeFromRight(34),
                           juce::Justification::centredRight);
            }
        }
    }
    g.setColour(kDim);
    g.drawText(status, getLocalBounds().reduced(12).removeFromBottom(20), juce::Justification::centredLeft, true);
}

} // namespace devildj::app
