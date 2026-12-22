cmake_minimum_required(VERSION 3.22)

project(TheSculptor VERSION 0.3.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.12
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(TheSculptor
    COMPANY_NAME "TheSculptor Audio"
    PLUGIN_MANUFACTURER_CODE Scla
    PLUGIN_CODE Sclp
    FORMATS VST3 Standalone AU
    PRODUCT_NAME "The Sculptor"
    BUNDLE_ID com.ufxaudio.thesculptor
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "The Sculptor needs your audio input to process it."
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx EQ)

target_sources(TheSculptor PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/dsp/SculptDsp.h
    Source/dsp/IrLibrary.h
    Source/UserPresets.h)

target_compile_definitions(TheSculptor PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(TheSculptor
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# JUCE-free DSP test (no framework needed)
enable_testing()
add_executable(SculptorDspTest tests/DspTest.cpp)
target_include_directories(SculptorDspTest PRIVATE Source/dsp)
add_test(NAME SculptorDspTest COMMAND SculptorDspTest)
