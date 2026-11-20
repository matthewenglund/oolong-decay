cmake_minimum_required(VERSION 3.22)

# Apple Silicon only (both Macs are M-series); runs on macOS 12 and newer
set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "")

project(DuoForty VERSION 0.1.0)

add_subdirectory(JUCE)

set(DUOFORTY_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Voice.cpp
    Source/Effects.cpp
    Source/Presets.cpp)

juce_add_plugin(DuoForty
    COMPANY_NAME "Matt Englund"
    BUNDLE_ID com.mattenglund.duoforty
    PLUGIN_MANUFACTURER_CODE Mtng
    PLUGIN_CODE Dfty
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "Duo Forty"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    VST3_CATEGORIES Instrument Synth
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(DuoForty)
target_sources(DuoForty PRIVATE ${DUOFORTY_SOURCES})
target_compile_features(DuoForty PRIVATE cxx_std_17)

target_compile_definitions(DuoForty PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(DuoForty
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Offline stress test + CPU benchmark (not shipped): cmake --build build --target StressTest
juce_add_console_app(StressTest PRODUCT_NAME "StressTest")
juce_generate_juce_header(StressTest)
target_sources(StressTest PRIVATE Tests/StressTest.cpp ${DUOFORTY_SOURCES})
target_compile_features(StressTest PRIVATE cxx_std_17)
target_compile_definitions(StressTest PRIVATE
    JucePlugin_Name="Duo Forty"
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0)
target_link_libraries(StressTest
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags)
