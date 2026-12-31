cmake_minimum_required(VERSION 3.22)

project(DROPKICK VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

option(DROPKICK_BUILD_TESTS "Build the offline DSP test, demo render and UI snapshot" OFF)

set(DROPKICK_FORMATS AU VST3 Standalone)
if(NOT APPLE)
    set(DROPKICK_FORMATS VST3 Standalone)
endif()

juce_add_plugin(DROPKICK
    COMPANY_NAME                "manners! DSP"
    BUNDLE_ID                   com.mannersdsp.dropkick
    PLUGIN_MANUFACTURER_CODE    Mnrs
    PLUGIN_CODE                 Drpk
    PRODUCT_NAME                "DROPKICK"
    DESCRIPTION                 "Octaver"
    FORMATS                     ${DROPKICK_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    AU_MAIN_TYPE                kAudioUnitType_Effect
    VST3_CATEGORIES             Fx Pitch-Shift Distortion)

# The manners! face: the house fonts (Inter for the case, Share Tech Mono for what is on the glass).
juce_add_binary_data(DROPKICK_Assets SOURCES
    Resources/Inter-Regular.ttf
    Resources/Inter-SemiBold.ttf
    Resources/Inter-Bold.ttf
    Resources/ShareTechMono-Regular.ttf)

set(MANNERS_SOURCES
    Source/manners/MannersFace.cpp
    Source/manners/MannersMenu.cpp
    Source/manners/MannersPresets.cpp)

target_sources(DROPKICK PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    ${MANNERS_SOURCES})

target_compile_definitions(DROPKICK PUBLIC
    DROPKICK_VERSION="${PROJECT_VERSION}"
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(DROPKICK
    PRIVATE
        DROPKICK_Assets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(DROPKICK_BUILD_TESTS)
    # Engine-only checks: no JUCE, no GUI, runs on the CI machine.
    add_executable(DROPKICK_Test Tests/EngineTest.cpp)
    target_include_directories(DROPKICK_Test PRIVATE Source)

    # Full plugin: renders a demo WAV and a PNG of the editor.
    juce_add_console_app(DROPKICK_Tool PRODUCT_NAME "DROPKICK_Tool")
    target_sources(DROPKICK_Tool PRIVATE
        Tests/Tool.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        ${MANNERS_SOURCES})
    target_include_directories(DROPKICK_Tool PRIVATE Source)
    target_compile_definitions(DROPKICK_Tool PRIVATE DROPKICK_VERSION="${PROJECT_VERSION}" JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(DROPKICK_Tool PRIVATE
        DROPKICK_Assets
        juce::juce_audio_processors
        juce::juce_audio_formats
        juce::juce_dsp
        juce::juce_recommended_config_flags)
endif()
