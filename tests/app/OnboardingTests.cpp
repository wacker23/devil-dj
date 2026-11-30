// P8-02: the first-run setup guide - its steps, the music import, the starter keys from the keymap in use.

#include "app/Language.h"
#include "app/OnboardingWizard.h"
#include "ui/Actions.h"

#include <catch2/catch_test_macros.hpp>

using namespace devildj;
using app::OnboardingWizard;
using Step = OnboardingWizard::Step;

TEST_CASE("Setup guide: the starter keys come from the keymap in use", "[app][onboarding]")
{
    const auto keys = OnboardingWizard::starterKeys(ui::defaultKeymap());
    REQUIRE(keys.size() >= 12);
    const auto has = [&](const std::string& what)
    {
        return std::any_of(keys.begin(), keys.end(), [&](const auto& k) { return k.second.toStdString() == what; });
    };
    CHECK(has(ui::commandName(ui::deckCommand(0, ui::DeckAction::Play))));
    CHECK(has(ui::commandName(ui::deckCommand(1, ui::DeckAction::Play))));
    CHECK(has(ui::commandName(ui::globalCommand(ui::GlobalAction::KeymapOverlay))));
    for (const auto& [chord, name] : keys)
    {
        CHECK(chord.isNotEmpty());
        CHECK(name.isNotEmpty());
    }
    // A user keymap: what it binds is what the guide says.
    auto custom = ui::defaultKeymap();
    for (auto& b : custom)
        if (b.command == ui::deckCommand(0, ui::DeckAction::Play))
            b.chord = *ui::parseChord("F5");
    const auto changed = OnboardingWizard::starterKeys(custom);
    const auto play = std::find_if(changed.begin(), changed.end(), [](const auto& k)
                                   { return k.second.toStdString() == ui::commandName(ui::deckCommand(0, ui::DeckAction::Play)); });
    REQUIRE(play != changed.end());
    CHECK(play->first == "F5");
    CHECK(OnboardingWizard::starterKeys({}).empty());
}

TEST_CASE("Setup guide: NEXT / BACK through the steps, the pages they show, SKIP and finish", "[app][onboarding]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    std::vector<juce::File> imported;
    int chooser = 0, finished = 0;
    OnboardingWizard::Hooks hooks;
    hooks.makeAudioSettings = [] { auto c = std::make_unique<juce::Component>(); c->setSize(860, 610); return c; };
    hooks.importFolder = [&](const juce::File& f) { imported.push_back(f); };
    hooks.chooseFolder = [&] { ++chooser; };
    hooks.libraryStatus = [] { return juce::String("The library is empty"); };
    hooks.bindings = ui::defaultKeymap();
    hooks.onFinished = [&] { ++finished; };
    OnboardingWizard w(hooks);

    CHECK(w.step() == Step::Welcome);
    CHECK(!w.backButton().isEnabled());
    REQUIRE(w.audioPage() != nullptr);
    CHECK(!w.audioPage()->isVisible());

    w.nextButton().onClick();
    CHECK(w.step() == Step::Sound);
    CHECK(w.audioPage()->isVisible());
    CHECK(w.audioPage()->getHeight() >= 600); // the whole audio settings page fits

    w.nextButton().onClick();
    CHECK(w.step() == Step::Music);
    CHECK(!w.audioPage()->isVisible());
    CHECK(w.addMusicButton().isVisible());
    w.addMusicButton().onClick();
    REQUIRE(imported.size() == 1);
    CHECK(imported[0] == OnboardingWizard::defaultMusicFolder());
    w.chooseMusicButton().onClick();
    CHECK(chooser == 1);

    w.backButton().onClick();
    CHECK(w.step() == Step::Sound);
    w.nextButton().onClick();
    w.nextButton().onClick();
    CHECK(w.step() == Step::Keys);
    CHECK(!w.addMusicButton().isVisible());
    w.nextButton().onClick();
    CHECK(w.step() == Step::Done);
    CHECK(!w.skipButton().isVisible());
    CHECK(finished == 0);
    w.nextButton().onClick(); // START PLAYING
    CHECK(finished == 1);

    w.show(Step::Sound);
    w.skipButton().onClick();
    CHECK(finished == 2);
}

TEST_CASE("Setup guide: without an audio page", "[app][onboarding]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    OnboardingWizard w({});
    w.next();
    CHECK(w.step() == Step::Sound);
    CHECK(w.audioPage() == nullptr);
    w.finish(); // no hook: nothing happens
}

// Hidden (run by name): each step drawn to DEVILDJ_SNAPSHOT_DIR/onboarding-<n>.png.
TEST_CASE("Setup guide: snapshots", "[.][snapshot]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto dir = juce::File(juce::SystemStats::getEnvironmentVariable("DEVILDJ_SNAPSHOT_DIR", ""));
    // P8-05: DEVILDJ_LANGUAGE=ko draws it in Korean.
    const bool korean = juce::SystemStats::getEnvironmentVariable("DEVILDJ_LANGUAGE", "") == "ko";
    if (korean)
        app::applyLanguage(app::Language::Korean);
    OnboardingWizard::Hooks hooks;
    hooks.makeAudioSettings = []
    {
        struct Page final : juce::Component
        {
            void paint(juce::Graphics& g) override
            {
                g.setColour(juce::Colours::grey);
                g.drawRect(getLocalBounds());
                g.drawText("(the audio settings page)", getLocalBounds(), juce::Justification::centred);
            }
        };
        auto c = std::make_unique<Page>();
        c->setSize(860, 610);
        return std::unique_ptr<juce::Component>(std::move(c));
    };
    hooks.libraryStatus = [] { return juce::String("The library has 1,234 tracks - analyzing 12 of 300"); };
    hooks.bindings = ui::defaultKeymap();
    OnboardingWizard w(hooks);
    if (dir == juce::File())
        return;
    for (int s = 0; s < OnboardingWizard::kSteps; ++s)
    {
        w.show(static_cast<Step>(s));
        const auto image = w.createComponentSnapshot(w.getLocalBounds());
        const auto file = dir.getChildFile((korean ? "onboarding-ko-" : "onboarding-") + juce::String(s + 1) + ".png");
        file.deleteFile();
        juce::FileOutputStream out(file);
        juce::PNGImageFormat().writeImageToStream(image, out);
    }
    app::applyLanguage(app::Language::English);
}
