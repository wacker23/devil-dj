#include "OnboardingWizard.h"
#include "ui/Theme.h"

#include "ui/Actions.h"

namespace devildj::app
{

namespace
{
// P8-05: the names starterKeys() shows (ui::commandName's), for the translation table.
[[maybe_unused]] const char* const kStarterNames[] = {
    NEEDS_TRANS("Deck A: Load track"), NEEDS_TRANS("Deck A: Play / pause"), NEEDS_TRANS("Deck A: Cue (hold to preview)"),
    NEEDS_TRANS("Deck A: Sync on/off"), NEEDS_TRANS("Deck A: Pad 1"), NEEDS_TRANS("Deck B: Load track"),
    NEEDS_TRANS("Deck B: Play / pause"), NEEDS_TRANS("Deck B: Cue (hold to preview)"), NEEDS_TRANS("Deck B: Sync on/off"),
    NEEDS_TRANS("Deck B: Pad 1"), NEEDS_TRANS("Crossfader left (hold to glide)"), NEEDS_TRANS("Crossfader right (hold to glide)"),
    NEEDS_TRANS("Browser: up"), NEEDS_TRANS("Browser: down"), NEEDS_TRANS("Browser: search"),
    NEEDS_TRANS("Switch bottom panel"), NEEDS_TRANS("Show keymap (hold)")};
const juce::Colour& kBackground = ::devildj::ui::theme::ground;
const juce::Colour& kText = ::devildj::ui::theme::text;
const juce::Colour& kDim = ::devildj::ui::theme::dim;
const juce::Colour& kAccent = ::devildj::ui::theme::accent;
constexpr int kWidth = 900, kHeight = 760;

} // namespace

OnboardingWizard::OnboardingWizard(Hooks h)
    : hooks(std::move(h))
{
    starters = starterKeys(hooks.bindings);
    keymap.setBindings(hooks.bindings);
    keymap.setInterceptsMouseClicks(false, false);
    addChildComponent(keymap);
    if (hooks.makeAudioSettings)
        audio = hooks.makeAudioSettings();
    if (audio != nullptr)
        addChildComponent(*audio);

    const auto folder = defaultMusicFolder();
    addMusic.setButtonText(TRANS("Add") + " " + folder.getFullPathName());
    addMusic.setTooltip(TRANS("Every audio file in it (and its subfolders) goes into the library and is analyzed in the background"));
    addMusic.onClick = [this, folder]
    {
        if (hooks.importFolder)
            hooks.importFolder(folder);
        musicStatus = TRANS("Adding") + " " + folder.getFullPathName() + " - " +
                      TRANS("you can carry on; it continues in the background.");
        repaint();
    };
    chooseMusic.onClick = [this]
    {
        if (hooks.chooseFolder)
            hooks.chooseFolder();
    };
    for (auto* b : {&addMusic, &chooseMusic})
        addChildComponent(*b);

    backBtn.setButtonText(TRANS("BACK"));
    skipBtn.setButtonText(TRANS("SKIP SETUP"));
    chooseMusic.setButtonText(TRANS("Choose another folder..."));
    backBtn.onClick = [this] { back(); };
    nextBtn.onClick = [this] { next(); };
    skipBtn.onClick = [this] { finish(); };
    nextBtn.setColour(juce::TextButton::buttonColourId, kAccent.darker(0.4f));
    for (auto* b : {&backBtn, &nextBtn, &skipBtn})
        addAndMakeVisible(*b);

    statusTimer = std::make_unique<juce::TimedCallback>(
        [this]
        {
            if (current == Step::Music)
                repaint();
        });
    statusTimer->startTimerHz(2);
    setSize(kWidth, kHeight);
    show(Step::Welcome);
}

OnboardingWizard::~OnboardingWizard() = default;

juce::File OnboardingWizard::defaultMusicFolder()
{
    return juce::File::getSpecialLocation(juce::File::userMusicDirectory);
}

std::vector<std::pair<juce::String, juce::String>> OnboardingWizard::starterKeys(const std::vector<ui::KeyBinding>& bindings)
{
    using DA = ui::DeckAction;
    using GA = ui::GlobalAction;
    std::vector<ui::CommandId> wanted;
    for (const int deck : {0, 1})
        for (const auto a : {DA::Load, DA::Play, DA::Cue, DA::Sync, DA::Pad1})
            wanted.push_back(ui::deckCommand(deck, a));
    for (const auto a : {GA::CrossfaderLeft, GA::CrossfaderRight, GA::BrowserUp, GA::BrowserDown, GA::BrowserSearch,
                         GA::SwitchPanel, GA::KeymapOverlay})
        wanted.push_back(ui::globalCommand(a));
    std::vector<std::pair<juce::String, juce::String>> out;
    for (const auto id : wanted)
    {
        const auto it = std::find_if(bindings.begin(), bindings.end(), [id](const ui::KeyBinding& b)
                                     { return b.command == id && b.context == ui::KeyContext::Main; });
        if (it != bindings.end())
            out.push_back({juce::String(ui::describeChord(it->chord)), juce::translate(juce::String(ui::commandName(id)))});
    }
    return out;
}

void OnboardingWizard::show(Step s)
{
    current = s;
    refresh();
}

void OnboardingWizard::next()
{
    if (current == Step::Done)
        return finish();
    show(static_cast<Step>(static_cast<int>(current) + 1));
}

void OnboardingWizard::back()
{
    if (current != Step::Welcome)
        show(static_cast<Step>(static_cast<int>(current) - 1));
}

void OnboardingWizard::finish()
{
    if (hooks.onFinished)
        hooks.onFinished();
}

void OnboardingWizard::refresh()
{
    if (audio != nullptr)
        audio->setVisible(current == Step::Sound);
    keymap.setVisible(current == Step::Keys);
    addMusic.setVisible(current == Step::Music);
    chooseMusic.setVisible(current == Step::Music);
    backBtn.setEnabled(current != Step::Welcome);
    skipBtn.setVisible(current != Step::Done);
    nextBtn.setButtonText(current == Step::Done ? TRANS("START PLAYING") : TRANS("NEXT"));
    resized();
    repaint();
}

juce::Rectangle<int> OnboardingWizard::pageArea() const
{
    return getLocalBounds().reduced(16).withTrimmedTop(66).withTrimmedBottom(50);
}

void OnboardingWizard::resized()
{
    auto nav = getLocalBounds().reduced(16).removeFromBottom(34);
    skipBtn.setBounds(nav.removeFromLeft(130));
    nextBtn.setBounds(nav.removeFromRight(150));
    nav.removeFromRight(8);
    backBtn.setBounds(nav.removeFromRight(100));
    auto page = pageArea();
    if (audio != nullptr)
        audio->setBounds(page.withSizeKeepingCentre(std::min(page.getWidth(), audio->getWidth() > 0 ? audio->getWidth() : page.getWidth()),
                                                    page.getHeight()));
    // Keys: the keyboard on top, the starter list under it.
    auto keys = page.withTrimmedTop(30);
    const float aspect = ui::KeymapOverlay::kLayoutHeight / ui::KeymapOverlay::kLayoutWidth;
    keymap.setBounds(keys.removeFromTop(static_cast<int>(keys.getWidth() * aspect) + 10));
    auto music = page.withTrimmedTop(130);
    addMusic.setBounds(music.removeFromTop(36).withWidth(std::min(page.getWidth(), 620)));
    music.removeFromTop(10);
    chooseMusic.setBounds(music.removeFromTop(32).withWidth(240));
}

void OnboardingWizard::paint(juce::Graphics& g)
{
    g.fillAll(kBackground);
    auto area = getLocalBounds().reduced(16);
    // The steps along the top.
    auto steps = area.removeFromTop(30);
    const int w = steps.getWidth() / kSteps;
    g.setFont(juce::FontOptions(14.0f));
    for (int i = 0; i < kSteps; ++i)
    {
        const bool now = i == static_cast<int>(current), done = i < static_cast<int>(current);
        auto cell = steps.removeFromLeft(w).reduced(4, 0);
        g.setColour(now ? kAccent : done ? kText.withAlpha(0.6f) : kDim.withAlpha(0.5f));
        g.fillRect(cell.removeFromBottom(3));
        g.setColour(now ? kText : kDim);
        const juce::String names[] = {TRANS("Welcome"), TRANS("Sound"), TRANS("Music"), TRANS("Keys"), TRANS("Done")};
        g.drawText(juce::String(i + 1) + "  " + names[i], cell, juce::Justification::centredLeft);
    }
    auto page = pageArea();
    const auto title = [&](const juce::String& t)
    {
        g.setColour(kText);
        g.setFont(juce::FontOptions(22.0f, juce::Font::bold));
        g.drawText(t, page.removeFromTop(34), juce::Justification::centredLeft);
        g.setFont(juce::FontOptions(15.0f));
    };
    const auto text = [&](const juce::String& t, int height)
    {
        g.setColour(kText.withAlpha(0.85f));
        g.drawFittedText(t, page.removeFromTop(height), juce::Justification::topLeft, std::max(1, height / 17), 1.0f);
    };
    switch (current)
    {
        case Step::Welcome:
            title(TRANS("Welcome to Devil-DJ"));
            text(TRANS("Two to four decks, a mixer, effects, a sampler, a Beat Maker and a live-coding Code deck - "
                 "all playable from the keyboard, the mouse or a touchscreen. No controller needed (but MIDI Learn "
                 "maps one if you have it)."),
                 60);
            text(TRANS("Three quick steps get you playing:\n"
                 "    2  Sound - where the music goes, and how you hear the next track in your headphones\n"
                 "    3  Music - add your music folder to the library\n"
                 "    4  Keys - the keys that play the decks\n\n"
                 "Everything here can be changed later (Options > Audio settings, Decks > Add music folder, Options > Edit keymap), "
                 "and Options > Setup guide brings this back."),
                 180);
            break;
        case Step::Sound:
            if (audio == nullptr)
            {
                title(TRANS("Sound"));
                text(TRANS("The audio settings aren't available here; open Options > Audio settings later."), 40);
            }
            break;
        case Step::Music:
            title(TRANS("Add your music"));
            text(TRANS("Devil-DJ keeps a library of your tracks: their BPM, beatgrid, key and energy, found once in the "
                 "background, so loading is instant and the decks can sync. Your files stay where they are."),
                 60);
            page = page.withTop(chooseMusic.getBottom() + 12);
            g.setColour(kDim);
            g.drawFittedText(musicStatus.isNotEmpty() ? musicStatus
                                                      : TRANS("You can also drag folders or files onto the library later."),
                             page.removeFromTop(40), juce::Justification::topLeft, 2);
            if (hooks.libraryStatus)
            {
                g.setColour(kText);
                g.drawText(hooks.libraryStatus(), page.removeFromTop(24), juce::Justification::centredLeft, true);
            }
            break;
        case Step::Keys:
        {
            g.setColour(kText);
            g.setFont(juce::FontOptions(15.0f));
            g.drawText(TRANS("Deck A is on your left hand (red), deck B on your right (blue). Hold Ctrl+/ any time to see this map."),
                       page.removeFromTop(26), juce::Justification::centredLeft, true);
            auto list = page.withTop(keymap.getBottom() + 8);
            const int half = (static_cast<int>(starters.size()) + 1) / 2;
            auto left = list.removeFromLeft(list.getWidth() / 2), right = list;
            g.setFont(juce::FontOptions(14.0f));
            for (int i = 0; i < static_cast<int>(starters.size()); ++i)
            {
                auto& col = i < half ? left : right;
                auto row = col.removeFromTop(21);
                g.setColour(kAccent.brighter(0.3f));
                g.drawText(starters[static_cast<std::size_t>(i)].first, row.removeFromLeft(110), juce::Justification::centredLeft);
                g.setColour(kText);
                g.drawText(starters[static_cast<std::size_t>(i)].second, row, juce::Justification::centredLeft, true);
            }
            break;
        }
        case Step::Done:
            title(TRANS("You're set"));
            text(TRANS("Load a track onto each deck (select it in the library, then its Load key), press Play, and bring the "
                 "other one in with the crossfader. SYNC matches the tempos; the Next Track panel suggests what fits."),
                 60);
            text(TRANS("Worth a look later:\n"
                 "    Options > MIDI Learn - map a controller\n"
                 "    Options > Microphone - talk over the music\n"
                 "    Ctrl+Tab - the Beat Maker, the transition editor and the Code deck\n"
                 "    Options > Setup guide - this guide again"),
                 120);
            break;
    }
}

} // namespace devildj::app
