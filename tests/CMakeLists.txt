# One Catch2 test executable; sources mirror the src/ module folders.
# Catch2WithMain supplies main(). Tests are registered with ctest per TEST_CASE.

include(Catch)

juce_add_console_app(DevilDJTests
    PRODUCT_NAME "DevilDJTests")

target_sources(DevilDJTests PRIVATE
    analysis/AnalysisServiceTests.cpp
    analysis/InferenceSessionTests.cpp
    analysis/BeatThisTests.cpp
    analysis/StemSeparatorTests.cpp
    analysis/PhraseDetectorTests.cpp
    analysis/AnalysisSmokeTests.cpp
    analysis/BeatTrackerTests.cpp
    analysis/KeyDetectorTests.cpp
    analysis/LoudnessTests.cpp
    analysis/TestSignalTests.cpp
    analysis/TrackFeaturesTests.cpp
    analysis/WaveformBuilderTests.cpp
    analysis/WaveformCacheTests.cpp
    app/AppSmokeTests.cpp
    app/AudioSettingsTests.cpp
    app/HotCueStoreTests.cpp
    app/LibraryBackupTests.cpp
    app/LibraryRecoveryTests.cpp
    app/MemoryCueTests.cpp
    app/PadFxTests.cpp
    app/CaptureTests.cpp
    app/AutomixTests.cpp
    app/BeatMakerChannelTests.cpp
    app/BeatRenderTests.cpp
    app/SampleBankTests.cpp
    app/TransitionPresetTests.cpp
    app/AutoTransitionTests.cpp
    app/SavedTransitionTests.cpp
    app/SpotifyAuthTests.cpp
    app/SpotifyImportTests.cpp
    app/CodeSoundBankTests.cpp
    app/CodeDeckChannelTests.cpp
    app/CodeBuffersTests.cpp
    app/StemServiceTests.cpp
    app/StemDeckLoaderTests.cpp
    app/DrumSwapBankTests.cpp
    app/PhraseEditTests.cpp
    app/TrackEditTests.cpp
    app/OnboardingTests.cpp
    app/LanguageTests.cpp
    app/FrameMeterTests.cpp
    app/PerfLibraryTests.cpp
    app/MidiClockTests.cpp
    app/SmartCueTests.cpp
    app/TouchpadCheckTests.cpp
    app/VocalPresenceTests.cpp
    app/ChoiceLogTests.cpp
    app/CodeRenderTests.cpp
    app/LayoutTests.cpp
    app/SettingsTests.cpp
    app/SoakTestTests.cpp
    beatmaker/BeatMakerSmokeTests.cpp
    beatmaker/ProjectFileTests.cpp
    beatmaker/RecordTests.cpp
    beatmaker/SequencerTests.cpp
    beatmaker/SwitchTests.cpp
    codebeat/CodeBeatSmokeTests.cpp
    codebeat/CodeEvaluatorTests.cpp
    codebeat/CodeDeckProducerTests.cpp
    codebeat/PreTokenizerTests.cpp
    codebeat/JsRuntimeTests.cpp
    dsp/DriftBufferTests.cpp
    dsp/DrumSynthTests.cpp
    dsp/FeedbackReducerTests.cpp
    dsp/SynthTests.cpp
    dsp/FxTests.cpp
    dsp/BeatFxTests.cpp
    dsp/ColorFxTests.cpp
    dsp/ReleaseFxTests.cpp
    dsp/DspSmokeTests.cpp
    dsp/ResamplerTests.cpp
    dsp/SincResamplerTests.cpp
    engine/AudioDeviceServiceTests.cpp
    engine/DecoderFuzzTests.cpp
    engine/VoicesTests.cpp
    engine/TransitionCurveTests.cpp
    engine/TransitionFxTests.cpp
    engine/AudioEngineDeckTests.cpp
    engine/AudioEngineRoutingTests.cpp
    engine/AudioEngineTests.cpp
    engine/BeatJumpTests.cpp
    engine/DeckKeyLockTests.cpp
    engine/DeckScratchTests.cpp
    engine/ChannelStripTests.cpp
    engine/CueDeviceTests.cpp
    engine/MetronomeTests.cpp
    engine/MixerMasterTests.cpp
    engine/HeadphoneCueTests.cpp
    engine/HotCueTests.cpp
    engine/LoopTests.cpp
    engine/FourDeckTests.cpp
    engine/MicTests.cpp
    engine/StemPlaybackTests.cpp
    engine/DrumSwapTests.cpp
    engine/SlipTests.cpp
    engine/ReverseTests.cpp
    engine/SlicerTests.cpp
    engine/SamplerTests.cpp
    engine/SequencerTests.cpp
    engine/RecorderTests.cpp
    engine/TransitionTests.cpp
    engine/KeyShiftTests.cpp
    engine/MasterClockTests.cpp
    engine/DeckTempoTests.cpp
    engine/DeckTests.cpp
    engine/EngineSmokeTests.cpp
    engine/Mp3GaplessTests.cpp
    engine/OutputRouterTests.cpp
    engine/QuantizeTests.cpp
    engine/SyncTests.cpp
    engine/TrackDecoderTests.cpp
    engine/TrackLoaderTests.cpp
    library/DatabaseTests.cpp
    library/ForeignLibraryTests.cpp
    library/ImporterTests.cpp
    library/LibrarySmokeTests.cpp
    library/MissingFilesTests.cpp
    library/PlaylistFilesTests.cpp
    library/SmartRulesTests.cpp
    library/HistoryTests.cpp
    library/RepositoryTests.cpp
    library/TagReaderTests.cpp
    matcher/MatcherSmokeTests.cpp
    matcher/MatcherTests.cpp
    matcher/MatcherV2Tests.cpp
    matcher/SmartSortTests.cpp
    matcher/BridgeTests.cpp
    matcher/RankerTests.cpp
    matcher/EvaluationTests.cpp
    ui/UiSmokeTests.cpp
    ui/DeckViewTests.cpp
    ui/PadModeTests.cpp
    ui/FileBrowserTests.cpp
    ui/KeyboardControllerTests.cpp
    ui/MidiMapTests.cpp
    ui/CodeEditorTests.cpp
    ui/CodeHelpTests.cpp
    ui/KeymapEditorTests.cpp
    ui/NextTrackPanelTests.cpp
    ui/StepGridTests.cpp
    ui/PianoRollTests.cpp
    ui/UndoTests.cpp
    ui/TransitionEditorTests.cpp
    ui/KeymapOverlayTests.cpp
    ui/LibraryBrowserTests.cpp
    ui/MixerViewTests.cpp
    ui/PlaylistBrowserTests.cpp
    ui/SearchFilterTests.cpp
    ui/SmartPlaylistTests.cpp
    ui/TagsRatingsTests.cpp
    ui/TouchTests.cpp
    ui/WaveformViewTests.cpp
    ui/StemStripTests.cpp
    ui/CareViewTests.cpp
    util/BeatgridTests.cpp
    util/CrashHandlerTests.cpp
    util/FractionTests.cpp
    util/GarbageQueueTests.cpp
    util/LogTests.cpp
    util/RealtimeGuardTests.cpp
    util/ResultTests.cpp
    util/SpscQueueTests.cpp
    util/ThreadPriorityTests.cpp
    util/TripleBufferTests.cpp
    util/UtilSmokeTests.cpp)

target_include_directories(DevilDJTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

set(DEVILDJ_TEST_DATA_DIR "${CMAKE_CURRENT_SOURCE_DIR}/data/generated")

target_compile_definitions(DevilDJTests PRIVATE
    DEVILDJ_TEST_DATA_DIR="${DEVILDJ_TEST_DATA_DIR}"
    DEVILDJ_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0)

target_link_libraries(DevilDJTests PRIVATE
    Catch2::Catch2WithMain
    devildj::app_core
    devildj::engine
    devildj::ui
    devildj::analysis
    devildj::library
    devildj::matcher
    devildj::beatmaker
    devildj::codebeat
    TagLib::tag
    juce::juce_core
    juce::juce_data_structures
    juce::juce_audio_formats
    unofficial::sqlite3::sqlite3
    xxHash::xxhash
    devildj::util
    devildj::dsp
    devildj::compile_options
    juce::juce_recommended_config_flags)

devildj_copy_inference_dlls(DevilDJTests) # P6-01

catch_discover_tests(DevilDJTests
    DISCOVERY_MODE PRE_TEST
    PROPERTIES TIMEOUT 120 FIXTURES_REQUIRED test_signals)

# Python tool tests (P0-07): the licence check itself, and the checker's own unit tests.
find_package(Python3 3.11 COMPONENTS Interpreter REQUIRED)

# P0-13: generate the synthetic test signals before any C++ test runs (skipped when up to date).
# Needs numpy + soundfile: python -m pip install numpy soundfile
add_test(NAME tools.gen_test_signals
    COMMAND Python3::Interpreter "${PROJECT_SOURCE_DIR}/tools/gen_test_signals.py" --out "${DEVILDJ_TEST_DATA_DIR}")
set_tests_properties(tools.gen_test_signals PROPERTIES FIXTURES_SETUP test_signals TIMEOUT 300)

set(devildj_license_args --repo "${PROJECT_SOURCE_DIR}")
if(DEFINED VCPKG_INSTALLED_DIR AND DEFINED VCPKG_TARGET_TRIPLET)
    list(APPEND devildj_license_args --vcpkg-installed "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}")
endif()

# P8-05: every TRANS() string has its Korean entry.
add_test(NAME tools.check_translations
    COMMAND Python3::Interpreter "${PROJECT_SOURCE_DIR}/tools/check_translations.py")

add_test(NAME tools.check_licenses
    COMMAND Python3::Interpreter "${PROJECT_SOURCE_DIR}/tools/check_licenses.py" ${devildj_license_args})

add_test(NAME tools.check_licenses.unittests
    COMMAND Python3::Interpreter -m unittest discover -s "${PROJECT_SOURCE_DIR}/tools/tests" -v)

# Code Beat pattern language (P5-01): the JS tests under node, when Node.js is installed (it is optional for building).
find_program(DEVILDJ_NODE node)
if(DEVILDJ_NODE)
    add_test(NAME js.codebeat
        COMMAND "${DEVILDJ_NODE}" --test
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}/js/codebeat")
else()
    message(STATUS "Node.js not found: the js.codebeat tests are skipped")
endif()
