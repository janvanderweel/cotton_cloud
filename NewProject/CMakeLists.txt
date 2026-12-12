cmake_minimum_required(VERSION 3.15)

project(Dusty_Synth VERSION 0.4.0)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "MinSizeRel" "RelWithDebInfo")
endif()

# Add JUCE from the system path
# We assume standard installation path. If this fails, we might need to ask the user.
add_subdirectory("/Applications/JUCE" JUCE) 

juce_add_plugin(Dusty_Synth
    COMPANY_NAME "Antigravity"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    PLUGIN_MANUFACTURER_CODE Juce
    PLUGIN_CODE Dsty
    FORMATS Standalone AU VST3
    COPY_PLUGIN_AFTER_BUILD TRUE
    PRODUCT_NAME "Cotton Cloud")

juce_generate_juce_header(Dusty_Synth)

target_sources(Dusty_Synth
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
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
        Source/SynthSound.h)

target_compile_definitions(Dusty_Synth
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Dusty_Synth
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
