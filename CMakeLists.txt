cmake_minimum_required(VERSION 3.22)

project(SPAZE VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(APPLE)
    # Binari universal: funciona a Macs Apple Silicon i Intel
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    endif()
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
endif()

# ---------------------------------------------------------------------------
# JUCE: fa servir una còpia local si es passa -DJUCE_DIR=..., si no la descarrega
# ---------------------------------------------------------------------------
if(DEFINED JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(SPAZE_FORMATS AU VST3)
else()
    set(SPAZE_FORMATS VST3 Standalone)
endif()

juce_add_binary_data(SpazeAssets
    NAMESPACE SpazeAssets
    SOURCES
        assets/fonts/KronaOne-Regular.ttf
        assets/fonts/Michroma-Regular.ttf
        assets/fonts/ShareTechMono-Regular.ttf
        assets/fonts/DSEG14Classic-Italic.ttf)

set(SPAZE_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Presets.cpp
    Source/gui/VintageLookAndFeel.cpp
    Source/gui/Visualizers.cpp)

juce_add_plugin(SPAZE
    COMPANY_NAME              "ZNKY"
    COMPANY_WEBSITE           ""
    PLUGIN_MANUFACTURER_CODE  Znky
    PLUGIN_CODE               Spze
    FORMATS                   ${SPAZE_FORMATS}
    PRODUCT_NAME              "SPAZE"
    DESCRIPTION               "Delay + Reverb"
    BUNDLE_ID                 com.znky.spaze
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD   FALSE
    AU_MAIN_TYPE              kAudioUnitType_Effect
    VST3_CATEGORIES           Fx Delay Reverb)

target_sources(SPAZE PRIVATE ${SPAZE_SOURCES})

set(SPAZE_DEFS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_compile_definitions(SPAZE PUBLIC ${SPAZE_DEFS})

target_link_libraries(SPAZE
    PRIVATE
        SpazeAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Proves (opcional): render offline del DSP i captures de la interfície
# ---------------------------------------------------------------------------
option(SPAZE_BUILD_TESTS "Compila l'eina de proves" OFF)
if(SPAZE_BUILD_TESTS)
    juce_add_console_app(SpazeTest PRODUCT_NAME "SpazeTest")
    target_sources(SpazeTest PRIVATE Tests/TestMain.cpp ${SPAZE_SOURCES})
    target_include_directories(SpazeTest PRIVATE Source)
    target_compile_definitions(SpazeTest PRIVATE ${SPAZE_DEFS} SPAZE_TEST_BUILD=1)
    target_link_libraries(SpazeTest PRIVATE
        SpazeAssets juce::juce_audio_utils juce::juce_dsp
        juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()
