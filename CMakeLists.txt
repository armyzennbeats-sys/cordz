cmake_minimum_required(VERSION 3.22)

project(Cordz VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CORDZ_JUCE_DIR "" CACHE PATH "Path to a local JUCE checkout")
if(CORDZ_JUCE_DIR)
    add_subdirectory(${CORDZ_JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.7
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(CORDZ_FORMATS VST3 AU Standalone)
else()
    set(CORDZ_FORMATS VST3 Standalone)
endif()

juce_add_plugin(Cordz
    PRODUCT_NAME "Cordz"
    COMPANY_NAME "World Is Bond"
    BUNDLE_ID "com.lowroll.cordz"
    PLUGIN_MANUFACTURER_CODE Lwrl
    PLUGIN_CODE Cdz1
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    ICON_BIG Resources/app_icon.png
    FORMATS ${CORDZ_FORMATS})

juce_add_binary_data(CordzAssets
    HEADER_NAME BinaryData.h
    NAMESPACE BinaryData
    SOURCES Resources/wordmark.png Resources/icon.png)

target_sources(Cordz PRIVATE
    Source/Sounds.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(Cordz PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_VST3_EMULATE_MIDI_CC_WITH_PARAMETERS=0)

target_link_libraries(Cordz
    PRIVATE
        CordzAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
