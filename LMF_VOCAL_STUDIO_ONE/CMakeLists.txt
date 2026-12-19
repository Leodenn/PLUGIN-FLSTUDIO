cmake_minimum_required(VERSION 3.22)

project(LMFVocalStudioOne VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/MP /utf-8)
endif()

# ------------------------------------------------------------------------------
# JUCE 9.0.7 integration (prefers local/cached JUCE folder, falls back to FetchContent)
# ------------------------------------------------------------------------------
set(JUCE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/JUCE" CACHE PATH "Path to JUCE 9.0.7 source directory")

if(EXISTS "${JUCE_PATH}/CMakeLists.txt")
    message(STATUS "Using local JUCE from: ${JUCE_PATH}")
    add_subdirectory("${JUCE_PATH}" JUCE EXCLUDE_FROM_ALL)
else()
    message(STATUS "Fetching JUCE 9.0.7 from GitHub...")
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.7
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

# ------------------------------------------------------------------------------
# RNNoise v0.2 - BSD-3-Clause neural noise suppression
# ------------------------------------------------------------------------------
option(LMF_ENABLE_RNNOISE "Enable RNNoise neural noise suppression" ON)
if(LMF_ENABLE_RNNOISE)
    include(FetchContent)
    FetchContent_Declare(
        RNNOISE
        GIT_REPOSITORY https://github.com/xiph/rnnoise.git
        GIT_TAG v0.1.1
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(RNNOISE)

    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/rnnoise-config")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/rnnoise-config/config.h"
"#define HAVE_STDINT_H 1\n")
    if(MSVC)
        file(READ "${rnnoise_SOURCE_DIR}/src/celt_lpc.c" RNNOISE_CELT_LPC)
        string(REPLACE "opus_val16 xx[n];" "opus_val16 xx[512];" RNNOISE_CELT_LPC "${RNNOISE_CELT_LPC}")
        file(WRITE "${rnnoise_SOURCE_DIR}/src/celt_lpc.c" "${RNNOISE_CELT_LPC}")

        file(READ "${rnnoise_SOURCE_DIR}/src/pitch.c" RNNOISE_PITCH)
        string(REPLACE "opus_val16 x_lp4[len>>2];" "opus_val16 x_lp4[512];" RNNOISE_PITCH "${RNNOISE_PITCH}")
        string(REPLACE "opus_val16 y_lp4[lag>>2];" "opus_val16 y_lp4[512];" RNNOISE_PITCH "${RNNOISE_PITCH}")
        string(REPLACE "opus_val32 xcorr[max_pitch>>1];" "opus_val32 xcorr[512];" RNNOISE_PITCH "${RNNOISE_PITCH}")
        string(REPLACE "opus_val32 yy_lookup[maxperiod+1];" "opus_val32 yy_lookup[1025];" RNNOISE_PITCH "${RNNOISE_PITCH}")
        file(WRITE "${rnnoise_SOURCE_DIR}/src/pitch.c" "${RNNOISE_PITCH}")
    endif()

    add_library(lmfrnnoise STATIC
        "${rnnoise_SOURCE_DIR}/src/denoise.c"
        "${rnnoise_SOURCE_DIR}/src/kiss_fft.c"
        "${rnnoise_SOURCE_DIR}/src/celt_lpc.c"
        "${rnnoise_SOURCE_DIR}/src/rnn.c"
        "${rnnoise_SOURCE_DIR}/src/rnn_data.c"
        "${rnnoise_SOURCE_DIR}/src/rnn_reader.c"
        "${rnnoise_SOURCE_DIR}/src/pitch.c"
    )
    target_include_directories(lmfrnnoise PUBLIC
        "${rnnoise_SOURCE_DIR}/include"
        "${rnnoise_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_BINARY_DIR}/rnnoise-config"
    )
    target_compile_definitions(lmfrnnoise PRIVATE HAVE_CONFIG_H=1)
    if(MSVC)
        target_compile_definitions(lmfrnnoise PRIVATE _USE_MATH_DEFINES)
    endif()
    set_target_properties(lmfrnnoise PROPERTIES POSITION_INDEPENDENT_CODE ON)
endif()

# ------------------------------------------------------------------------------
# Pure C++17 Real-Time DSP Core Library (no JUCE dependency for fast testing)
# ------------------------------------------------------------------------------
set(DSP_SOURCES
    Source/DSP/NoiseGate.cpp
    Source/DSP/NoiseReduction.cpp
    Source/DSP/Equalizer.cpp
    Source/DSP/Compressor.cpp
    Source/DSP/DeEsser.cpp
    Source/DSP/Reverb.cpp
    Source/DSP/Delay.cpp
    Source/DSP/StereoProcessor.cpp
    Source/DSP/OutputProcessor.cpp
    Source/DSP/DynamicEqualizer.cpp
    Source/DSP/ProEffects.cpp
    Source/DSP/TruePeakLimiter.cpp
    Source/DSP/VocalCalibration.cpp
    Source/DSP/RNNoiseProcessor.cpp
)

set(DSP_HEADERS
    Source/DSP/DSPUtils.h
    Source/DSP/NoiseGate.h
    Source/DSP/NoiseReduction.h
    Source/DSP/Equalizer.h
    Source/DSP/Compressor.h
    Source/DSP/DeEsser.h
    Source/DSP/Reverb.h
    Source/DSP/Delay.h
    Source/DSP/StereoProcessor.h
    Source/DSP/OutputProcessor.h
    Source/DSP/DynamicEqualizer.h
    Source/DSP/ProEffects.h
    Source/DSP/TruePeakLimiter.h
    Source/DSP/VocalCalibration.h
    Source/DSP/RNNoiseProcessor.h
)

add_library(LMFDspCore STATIC ${DSP_SOURCES} ${DSP_HEADERS})
target_include_directories(LMFDspCore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Source")
target_compile_features(LMFDspCore PUBLIC cxx_std_17)
if(LMF_ENABLE_RNNOISE)
    target_link_libraries(LMFDspCore PUBLIC lmfrnnoise)
endif()

if(MSVC)
    target_compile_options(LMFDspCore PRIVATE /W4 /WX- /fp:precise)
else()
    target_compile_options(LMFDspCore PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ------------------------------------------------------------------------------
# LMF RECORD'S - VOCAL STUDIO ONE (VST3 + Standalone Plugin)
# ------------------------------------------------------------------------------
juce_add_plugin(LMFVocalStudioOne
    COMPANY_NAME "LMF RECORDS"
    COMPANY_COPYRIGHT "Copyright (C) 2026 LMF RECORDS (AGPL-3.0)"
    PRODUCT_NAME "LMF Vocal Studio One"
    PLUGIN_MANUFACTURER_CODE Lmfr
    PLUGIN_CODE Vso1
    FORMATS VST3 Standalone
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES "Fx" "Dynamics" "EQ"
    VST3_CAN_REPLACE_VST2 FALSE
)

set_target_properties(LMFVocalStudioOne PROPERTIES OUTPUT_NAME "LMFVocalStudioOne_SharedCode")

juce_generate_juce_header(LMFVocalStudioOne)

set(PLUGIN_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/Presets/PresetManager.cpp
    Source/Presets/PresetManager.h
    Source/UI/LookAndFeel.cpp
    Source/UI/LookAndFeel.h
    Source/UI/ModulePanel.cpp
    Source/UI/ModulePanel.h
    Source/UI/MeterComponent.cpp
    Source/UI/MeterComponent.h
    Source/UI/KnobComponent.cpp
    Source/UI/KnobComponent.h
    Source/UI/EqCurveComponent.cpp
    Source/UI/EqCurveComponent.h
    Source/UI/WaveformComponent.cpp
    Source/UI/WaveformComponent.h
)

target_sources(LMFVocalStudioOne PRIVATE ${PLUGIN_SOURCES})

target_include_directories(LMFVocalStudioOne
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Source"
)

target_compile_definitions(LMFVocalStudioOne
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(LMFVocalStudioOne
    PRIVATE
        LMFDspCore
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

# ------------------------------------------------------------------------------
# Automated Testing & Performance Benchmark Suite
# ------------------------------------------------------------------------------
option(LMF_BUILD_TESTS "Build automated DSP and Plugin tests" ON)

if(LMF_BUILD_TESTS)
    enable_testing()

    add_executable(LMFDSPTests Tests/DSPTests.cpp)
    target_link_libraries(LMFDSPTests PRIVATE LMFDspCore)
    target_compile_features(LMFDSPTests PRIVATE cxx_std_17)
    add_test(NAME LMF_DSP_Unit_And_Benchmark_Tests COMMAND LMFDSPTests)

    add_executable(LMFPluginTests
        Tests/PluginTests.cpp
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/Presets/PresetManager.cpp
        Source/Presets/PresetManager.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/UI/LookAndFeel.cpp
        Source/UI/LookAndFeel.h
        Source/UI/ModulePanel.cpp
        Source/UI/ModulePanel.h
        Source/UI/MeterComponent.cpp
        Source/UI/MeterComponent.h
        Source/UI/KnobComponent.cpp
        Source/UI/KnobComponent.h
        Source/UI/EqCurveComponent.cpp
        Source/UI/EqCurveComponent.h
        Source/UI/WaveformComponent.cpp
        Source/UI/WaveformComponent.h
    )
    target_include_directories(LMFPluginTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")
    target_compile_definitions(LMFPluginTests
        PRIVATE
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
            JUCE_VST3_CAN_REPLACE_VST2=0
            JUCE_DISPLAY_SPLASH_SCREEN=0
            JUCE_STANDALONE_APPLICATION=0
            JucePlugin_Name="LMF Vocal Studio One"
            JucePlugin_Manufacturer="LMF RECORDS"
            JucePlugin_ManufacturerCode=0x4c6d6672
            JucePlugin_PluginCode=0x56736f31
            JucePlugin_IsSynth=0
            JucePlugin_WantsMidiInput=0
            JucePlugin_ProducesMidiOutput=0
            JucePlugin_IsMidiEffect=0
            JucePlugin_EditorRequiresKeyboardFocus=0
            JucePlugin_Version=0x10000
            JucePlugin_VersionString="1.0.0"
    )
    target_link_libraries(LMFPluginTests
        PRIVATE
            LMFDspCore
            juce::juce_audio_processors
            juce::juce_audio_utils
            juce::juce_dsp
            juce::juce_gui_extra
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags
    )
    add_test(NAME LMF_JUCE_Plugin_Integration_Tests COMMAND LMFPluginTests)
endif()
