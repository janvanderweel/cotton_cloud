cmake_minimum_required(VERSION 3.15)

project(Cotton_Cloud VERSION 0.6.0)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "MinSizeRel" "RelWithDebInfo")
endif()

# Path to a JUCE checkout. Override with -DJUCE_DIR=/path/to/JUCE.
set(JUCE_DIR "/Applications/JUCE" CACHE PATH "Path to the JUCE source tree")
add_subdirectory("${JUCE_DIR}" JUCE)

# Development builds copy the plugin into the user's plugin folders. The
# installer script turns this off.
option(COPY_PLUGIN_AFTER_BUILD "Copy the plugins into the system folders after building" ON)

juce_add_plugin(Cotton_Cloud
    COMPANY_NAME "byleew"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    PLUGIN_MANUFACTURER_CODE Juce
    PLUGIN_CODE Dsty
    FORMATS Standalone AU VST3
    COPY_PLUGIN_AFTER_BUILD ${COPY_PLUGIN_AFTER_BUILD}
    PRODUCT_NAME "Cotton Cloud")

juce_generate_juce_header(Cotton_Cloud)

target_sources(Cotton_Cloud
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/MidiLearn.cpp
        Source/MidiLearn.h
        Source/Parameters.cpp
        Source/Parameters.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/DustyLookAndFeel.cpp
        Source/DustyLookAndFeel.h
        Source/WaveSelector.cpp
        Source/WaveSelector.h
        Source/PresetManager.cpp
        Source/PresetManager.h
        Source/SynthVoice.cpp
        Source/SynthVoice.h
        Source/MixModulation.h
        Source/TapeMemory.h
        Source/SynthSound.h)

target_compile_definitions(Cotton_Cloud
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Cotton_Cloud
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Unit tests: build the Cotton_Cloud_Tests target and run it.
# Built from source with the standalone-app defaults, so no plugin formats
# are produced and nothing is copied into the system plugin folders.
juce_add_console_app(Cotton_Cloud_Tests PRODUCT_NAME "Dusty Tests")

juce_generate_juce_header(Cotton_Cloud_Tests)

target_sources(Cotton_Cloud_Tests
    PRIVATE
        Tests/Main.cpp
        Source/MidiLearn.cpp
        Source/Parameters.cpp
        Source/PresetManager.cpp
        Source/SynthVoice.cpp)

target_compile_definitions(Cotton_Cloud_Tests
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0)

target_link_libraries(Cotton_Cloud_Tests
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
