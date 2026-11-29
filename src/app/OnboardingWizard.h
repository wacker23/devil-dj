#pragma once

#include "ui/KeyboardController.h"
#include "ui/KeymapOverlay.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <vector>

namespace devildj::app
{

// The first-run wizard (P8-02): Welcome -> Sound (the audio settings page: sound card, headphone mode, test
// tones) -> Music (add a folder to the library) -> Keys (the live keymap and the dozen keys to start with) -> Done.
// BACK / NEXT, SKIP closes it at any step. Shown once on a fresh install; Options > Setup guide opens it again.
class OnboardingWizard final : public juce::Component
{
public:
    enum class Step
    {
        Welcome,
        Sound,
        Music,
        Keys,
        Done,
    };
    static constexpr int kSteps = 5;

    struct Hooks
    {
        std::function<std::unique_ptr<juce::Component>()> makeAudioSettings; // the Sound step's page
        std::function<void(const juce::File& folder)> importFolder;          // starts an import in the background
        std::function<void()> chooseFolder;                                   // a folder chooser, then importFolder
        std::function<juce::String()> libraryStatus;                          // "1,234 tracks, analyzing 12 of 300"
        std::vector<ui::KeyBinding> bindings;                                 // the keymap in use
        std::function<void()> onFinished;                                     // NEXT on Done, or SKIP
    };

    explicit OnboardingWizard(Hooks hooks);
    ~OnboardingWizard() override;

    Step step() const noexcept { return current; }
    void show(Step s);
    void next();
    void back();
    void finish();

    // The keys a new user needs first, from the keymap in use: "Space - Deck A: Play / pause".
    static std::vector<std::pair<juce::String, juce::String>> starterKeys(const std::vector<ui::KeyBinding>& bindings);
    static juce::File defaultMusicFolder();

    juce::TextButton& nextButton() noexcept { return nextBtn; }
    juce::TextButton& backButton() noexcept { return backBtn; }
    juce::TextButton& skipButton() noexcept { return skipBtn; }
    juce::TextButton& addMusicButton() noexcept { return addMusic; }
    juce::TextButton& chooseMusicButton() noexcept { return chooseMusic; }
    juce::Component* audioPage() noexcept { return audio.get(); }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void refresh();
    juce::Rectangle<int> pageArea() const;

    Hooks hooks;
    Step current = Step::Welcome;
    std::unique_ptr<juce::Component> audio;
    ui::KeymapOverlay keymap;
    std::vector<std::pair<juce::String, juce::String>> starters;
    juce::TextButton backBtn{"BACK"}, nextBtn{"NEXT"}, skipBtn{"SKIP SETUP"};
    juce::TextButton addMusic, chooseMusic{"Choose another folder..."};
    juce::String musicStatus;
    std::unique_ptr<juce::TimedCallback> statusTimer;
};

} // namespace devildj::app
