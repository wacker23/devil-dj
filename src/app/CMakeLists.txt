# app_core: app code that tests also use. INTERFACE library = compiled into each executable that links it
# (JUCE modules can only be compiled once per executable; see src/engine/CMakeLists.txt).
# P8-05: the Korean UI strings (JUCE LocalisedStrings format), embedded.
juce_add_binary_data(devildj_lang
    HEADER_NAME DevilDJLang.h
    NAMESPACE DevilDJLang
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/lang/ko.txt")

add_library(devildj_app_core INTERFACE)
add_library(devildj::app_core ALIAS devildj_app_core)
target_sources(devildj_app_core INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/AudioSettingsWindow.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/AudioSettingsWindow.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/AppMenu.cpp" # P8-05: here, so the tests can build the menus too
    "${CMAKE_CURRENT_SOURCE_DIR}/AppMenu.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Language.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Language.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/LibraryBackup.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Automix.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Automix.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/HotCueStore.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/MicSettingsPanel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/MicSettingsPanel.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/MidiClock.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/MidiClock.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/MidiClockPanel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/MidiClockPanel.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/MidiService.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/MidiService.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/MainLayout.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/MainLayout.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/PadFxPresets.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/RecordingSheets.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/RecordingSheets.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/SequenceStore.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/SequenceStore.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/PadFxPresets.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/HotCueStore.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/LibraryBackup.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/AutoTransition.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/AutoTransition.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/TransitionStore.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/TransitionStore.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/TouchpadCheck.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/TouchpadCheck.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/TransitionPresets.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/TransitionPresets.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/PlaylistMatch.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/PlaylistMatch.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/SpotifyApi.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/SpotifyApi.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/SpotifyImport.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/SpotifyImport.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/SpotifyImportWindow.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/SpotifyImportWindow.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/SpotifyAuth.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/SpotifyAuth.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/SecretBox.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/SecretBox.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/SampleBank.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/SampleBank.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/BeatRender.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/BeatRender.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/CodeBuffers.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/CodeRender.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/CodeRender.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/CodeBuffers.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/CodeSoundBank.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/CodeSoundBank.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/CodeDeckProducer.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/CodeDeckProducer.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/BeatMakerProducer.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/BeatMakerProducer.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/LoopExport.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/LoopExport.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/MemoryCues.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/MemoryCues.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/PlayTracker.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/PlayTracker.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Settings.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/SoakTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/ChoiceTracker.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/ChoiceTracker.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/SmartCues.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/VocalPresence.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/VocalPresence.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/SmartCues.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/DataDir.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/FrameMeter.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/EditModePanel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/EditModePanel.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/TrackEdit.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/TrackEdit.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/BridgePanel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/BridgePanel.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/StartupTimer.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/SmartSortPanel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/SmartSortPanel.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/OnboardingWizard.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/OnboardingWizard.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/PhraseEdit.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/PhraseEdit.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/DrumSwapBank.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/DrumSwapBank.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/StemDeckLoader.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/StemDeckLoader.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/StemService.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/StemService.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/SoakTest.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Settings.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/SettingsKeys.h")
target_include_directories(devildj_app_core INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(devildj_app_core INTERFACE juce::juce_data_structures juce::juce_gui_basics juce::juce_cryptography
                                                juce::juce_audio_devices
                                                $<$<PLATFORM_ID:Windows>:crypt32> devildj::engine
                                                devildj::library devildj::matcher
                                                devildj::codebeat devildj_lang)

juce_add_gui_app(DevilDJ
    PRODUCT_NAME "Devil-DJ"
    COMPANY_NAME "Devil-DJ"
    VERSION ${PROJECT_VERSION})

target_sources(DevilDJ PRIVATE
    Main.cpp
    MainComponent.cpp
    MainComponent.h
    MainWindow.cpp
    MainWindow.h
    $<$<PLATFORM_ID:Windows>:${CMAKE_CURRENT_SOURCE_DIR}/DevilDJ.rc>) # the program icon (devil_dj.ico)

target_compile_definitions(DevilDJ PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:DevilDJ,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:DevilDJ,JUCE_VERSION>")

devildj_copy_inference_dlls(DevilDJ) # onnxruntime.dll and DirectML.dll next to the program (P6-01)

target_link_libraries(DevilDJ
    PRIVATE
        devildj::app_core
        devildj::engine
        devildj::ui
        juce::juce_gui_basics
        juce::juce_audio_utils
        TagLib::tag
        devildj::util
        devildj::compile_options
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)
