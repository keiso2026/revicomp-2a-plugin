cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
project(ReviComp2A VERSION 1.0.1)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.10 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(ReviComp2A
    COMPANY_NAME "keiso"
    COMPANY_COPYRIGHT "Copyright (c) 2026 keiso"
    BUNDLE_ID "com.keiso.revicomp2a"
    PLUGIN_MANUFACTURER_CODE Keis
    PLUGIN_CODE RC2A
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "ReviComp 2A"
    DESCRIPTION "Optical levelling amplifier in the style of a classic LA-2A-type hardware compressor (fixed 10 ms attack, two-stage history-dependent release, gentle tube-style saturation)"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Dynamics
    AU_MAIN_TYPE kAudioUnitType_Effect)
juce_generate_juce_header(ReviComp2A)
target_sources(ReviComp2A PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/ParameterSnapshot.h Source/OptoDSP.h)
target_compile_definitions(ReviComp2A PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ReviComp2A PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
option(REVICOMP2A_BUILD_TESTS "Build the ReviComp 2A DSP test harness" OFF)
if(REVICOMP2A_BUILD_TESTS)
    juce_add_console_app(ReviComp2ATest PRODUCT_NAME "ReviComp2ATest" VERSION 1.0.1)
    juce_generate_juce_header(ReviComp2ATest)
    target_sources(ReviComp2ATest PRIVATE Test/TestMain.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/ParameterSnapshot.h Source/OptoDSP.h)
    target_compile_definitions(ReviComp2ATest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="ReviComp 2A" JucePlugin_Desc="Optical levelling amplifier" JucePlugin_Manufacturer="keiso" JucePlugin_ManufacturerCode=0x4b656973 JucePlugin_PluginCode=0x52433241 JucePlugin_VersionString="1.0.1")
    target_link_libraries(ReviComp2ATest PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()
