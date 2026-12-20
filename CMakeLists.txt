cmake_minimum_required(VERSION 3.22)

project(TheBigBoy VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Universal binary (Apple Silicon + Intel) for Logic Pro
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)

# JUCE: use a local checkout if JUCE_DIR is given, otherwise download it
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.9
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(BIGBOY_FORMATS AU VST3)
else()
    set(BIGBOY_FORMATS VST3 Standalone)
endif()

juce_add_plugin(TheBigBoy
    COMPANY_NAME "Bleak Audio"
    BUNDLE_ID "com.bleakaudio.thebigboy"
    PLUGIN_MANUFACTURER_CODE Blka
    PLUGIN_CODE Bgby
    FORMATS ${BIGBOY_FORMATS}
    PRODUCT_NAME "The Big Boy"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Distortion)

juce_add_binary_data(BigBoyData SOURCES
    Resources/Fonts/BarlowCondensed-Medium.ttf
    Resources/Fonts/BarlowCondensed-SemiBold.ttf
    Resources/BleakAudioWordmark.png
    Resources/BleakAudioLogo.png)

target_sources(TheBigBoy PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/PresetManager.cpp)

target_compile_definitions(TheBigBoy PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(TheBigBoy
    PRIVATE
        BigBoyData
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
