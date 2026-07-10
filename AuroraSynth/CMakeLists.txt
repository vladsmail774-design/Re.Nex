cmake_minimum_required(VERSION 3.24)

# ============================================================================
# AuroraSynth - Professional VST3 Sampler & Synthesizer
# ============================================================================
# 
# Проект: AuroraSynth
# Версия: 1.0.0
# Платформа: Windows x64
# Стандарт: C++20
# Компилятор: Visual Studio 2022 (MSVC 19.3+)
# 
# Требования:
# - Visual Studio 2022 с C++ desktop development
# - Windows 11 SDK
# - Git (для submodule JUCE)
# ============================================================================

project(AuroraSynth 
    VERSION 1.0.0
    DESCRIPTION "Professional VST3 Sampler & Synthesizer"
    LANGUAGES CXX
    Vendor "Aurora Audio Technologies"
)

# ============================================================================
# Global Configuration
# ============================================================================

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Enable AVX2 instructions
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /arch:AVX2")

# Multi-processor compilation
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /MP")

# Unicode support
add_definitions(-DUNICODE -D_UNICODE)

# JUCE configuration
set(JUCE_WEB_BROWSER OFF CACHE BOOL "" FORCE)
set(JUCE_USE_CURL OFF CACHE BOOL "" FORCE)
set(JUCE_USE_FLAC ON CACHE BOOL "" FORCE)
set(JUCE_USE_OGGVORBIS ON CACHE BOOL "" FORCE)
set(JUCE_USE_LAME_ENCODER OFF CACHE BOOL "" FORCE)
set(JUCE_BUILD_EXTRAS OFF CACHE BOOL "" FORCE)
set(JUCE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

# ============================================================================
# Compiler Warnings & Sanitizers
# ============================================================================

include(cmake/CompilerWarnings.cmake)
include(cmake/Sanitizers.cmake)
include(cmake/PlatformConfig.cmake)

# ============================================================================
# Module Definitions
# ============================================================================

# Core library (header-only utilities)
add_library(AuroraCore INTERFACE)
target_include_directories(AuroraCore INTERFACE 
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Core
)
target_compile_features(AuroraCore INTERFACE cxx_std_20)

# DSP library (header-only templates)
add_library(AuroraDSP INTERFACE)
target_include_directories(AuroraDSP INTERFACE 
    ${CMAKE_CURRENT_SOURCE_DIR}/src/DSP
)
target_link_libraries(AuroraDSP INTERFACE AuroraCore)
target_compile_features(AuroraDSP INTERFACE cxx_std_20)

# Utils library
add_library(AuroraUtils STATIC
    src/Utils/Logger.cpp
    src/Utils/CrashReporter.cpp
    src/Utils/Diagnostics.cpp
    src/Utils/Benchmark.cpp
    src/Utils/Localizer.cpp
    src/Utils/SettingsManager.cpp
)
target_include_directories(AuroraUtils PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Utils
)
target_link_libraries(AuroraUtils PRIVATE AuroraCore)
target_compile_features(AuroraUtils PUBLIC cxx_std_20)
set_audible_warnings(AuroraUtils)

# Database library
add_library(AuroraDatabase STATIC
    src/Database/SampleDatabase.cpp
    src/Database/SQLiteBackend.cpp
    src/Database/MetadataIndex.cpp
    src/Database/PathResolver.cpp
)
target_include_directories(AuroraDatabase PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Database
)
target_link_libraries(AuroraDatabase PRIVATE AuroraCore AuroraUtils)
target_compile_features(AuroraDatabase PUBLIC cxx_std_20)
set_audible_warnings(AuroraDatabase)

# Voice Manager library
add_library(AuroraVoiceManager STATIC
    src/AudioEngine/VoiceManager/VoiceManager.cpp
    src/AudioEngine/VoiceManager/VoiceAllocator.cpp
    src/AudioEngine/VoiceManager/Voice.cpp
)
target_include_directories(AuroraVoiceManager PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/src/AudioEngine/VoiceManager
)
target_link_libraries(AuroraVoiceManager PRIVATE AuroraCore AuroraDSP)
target_compile_features(AuroraVoiceManager PUBLIC cxx_std_20)
set_audible_warnings(AuroraVoiceManager)

# Streaming library
add_library(AuroraStreaming STATIC
    src/AudioEngine/Streaming/StreamingEngine.cpp
    src/AudioEngine/Streaming/DiskStreamer.cpp
    src/AudioEngine/Streaming/SampleCache.cpp
    src/AudioEngine/Streaming/ReadAheadBuffer.cpp
)
target_include_directories(AuroraStreaming PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/src/AudioEngine/Streaming
)
target_link_libraries(AuroraStreaming PRIVATE AuroraCore AuroraUtils AuroraDatabase)
target_compile_features(AuroraStreaming PUBLIC cxx_std_20)
set_audible_warnings(AuroraStreaming)

# Sampler library
add_library(AuroraSampler STATIC
    src/AudioEngine/Sampler/SampleLayer.cpp
    src/AudioEngine/Sampler/SampleZone.cpp
    src/AudioEngine/Sampler/Instrument.cpp
    src/AudioEngine/Sampler/LoopController.cpp
)
target_include_directories(AuroraSampler PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/src/AudioEngine/Sampler
)
target_link_libraries(AuroraSampler PRIVATE AuroraCore AuroraDSP AuroraVoiceManager AuroraStreaming)
target_compile_features(AuroraSampler PUBLIC cxx_std_20)
set_audible_warnings(AuroraSampler)

# Synthesis library
add_library(AuroraSynthesis STATIC
    src/AudioEngine/Synthesis/WavetableEngine.cpp
    src/AudioEngine/Synthesis/FMEngine.cpp
    src/AudioEngine/Synthesis/GranularEngine.cpp
)
target_include_directories(AuroraSynthesis PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/src/AudioEngine/Synthesis
)
target_link_libraries(AuroraSynthesis PRIVATE AuroraCore AuroraDSP AuroraVoiceManager)
target_compile_features(AuroraSynthesis PUBLIC cxx_std_20)
set_audible_warnings(AuroraSynthesis)

# Effects library
add_library(AuroraEffects STATIC
    src/AudioEngine/Effects/EffectsEngine.cpp
    src/AudioEngine/Effects/EffectBase.cpp
    # Dynamics
    src/AudioEngine/Effects/Dynamics/Compressor.cpp
    src/AudioEngine/Effects/Dynamics/Limiter.cpp
    src/AudioEngine/Effects/Dynamics/Gate.cpp
    src/AudioEngine/Effects/Dynamics/MultibandCompressor.cpp
    # Filters
    src/AudioEngine/Effects/Filters/LowPass.cpp
    src/AudioEngine/Effects/Filters/HighPass.cpp
    src/AudioEngine/Effects/Filters/BandPass.cpp
    # TimeBased
    src/AudioEngine/Effects/TimeBased/Delay.cpp
    src/AudioEngine/Effects/TimeBased/Reverb.cpp
    src/AudioEngine/Effects/TimeBased/Convolution.cpp
    # Modulation
    src/AudioEngine/Effects/Modulation/Chorus.cpp
    src/AudioEngine/Effects/Modulation/Flanger.cpp
    src/AudioEngine/Effects/Modulation/Phaser.cpp
    src/AudioEngine/Effects/Modulation/AutoPan.cpp
    # Distortion
    src/AudioEngine/Effects/Distortion/Tube.cpp
    src/AudioEngine/Effects/Distortion/Tape.cpp
    src/AudioEngine/Effects/Distortion/Bitcrusher.cpp
    # Utility
    src/AudioEngine/Effects/Utility/StereoWidener.cpp
    src/AudioEngine/Effects/Utility/Exciter.cpp
    src/AudioEngine/Effects/Utility/TransientDesigner.cpp
    src/AudioEngine/Effects/Utility/Cabinet.cpp
)
target_include_directories(AuroraEffects PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/src/AudioEngine/Effects
)
target_link_libraries(AuroraEffects PRIVATE AuroraCore AuroraDSP)
target_compile_features(AuroraEffects PUBLIC cxx_std_20)
set_audible_warnings(AuroraEffects)

# Modulation library
add_library(AuroraModulation STATIC
    src/Modulation/ModulationMatrix.cpp
    src/Modulation/LFO.cpp
    src/Modulation/Envelope.cpp
    src/Modulation/StepSequencer.cpp
    src/Modulation/MacroEngine.cpp
    src/Modulation/Arpeggiator.cpp
)
target_include_directories(AuroraModulation PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Modulation
)
target_link_libraries(AuroraModulation PRIVATE AuroraCore AuroraDSP)
target_compile_features(AuroraModulation PUBLIC cxx_std_20)
set_audible_warnings(AuroraModulation)

# Sequencer library
add_library(AuroraSequencer STATIC
    src/Sequencer/StepSequencerEngine.cpp
    src/Sequencer/TranceGate.cpp
    src/Sequencer/PatternManager.cpp
)
target_include_directories(AuroraSequencer PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Sequencer
)
target_link_libraries(AuroraSequencer PRIVATE AuroraCore AuroraModulation)
target_compile_features(AuroraSequencer PUBLIC cxx_std_20)
set_audible_warnings(AuroraSequencer)

# Browser library
add_library(AuroraBrowser STATIC
    src/Browser/LibraryBrowser.cpp
    src/Browser/LibraryManager.cpp
    src/Browser/TagSystem.cpp
    src/Browser/SearchEngine.cpp
    src/Browser/PreviewPlayer.cpp
)
target_include_directories(AuroraBrowser PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Browser
)
target_link_libraries(AuroraBrowser PRIVATE AuroraCore AuroraDatabase AuroraUtils AuroraSampler)
target_compile_features(AuroraBrowser PUBLIC cxx_std_20)
set_audible_warnings(AuroraBrowser)

# Preset library
add_library(AuroraPreset STATIC
    src/Preset/PresetManager.cpp
    src/Preset/PresetSerializer.cpp
    src/Preset/BankManager.cpp
)
target_include_directories(AuroraPreset PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Preset
)
target_link_libraries(AuroraPreset PRIVATE AuroraCore AuroraDatabase AuroraUtils)
target_compile_features(AuroraPreset PUBLIC cxx_std_20)
set_audible_warnings(AuroraPreset)

# ============================================================================
# JUCE Integration
# ============================================================================

# Check if JUCE exists as submodule
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/libs/juce/CMakeLists.txt")
    message(FATAL_ERROR 
        "JUCE submodule not found. Please run:\n"
        "  git submodule update --init --recursive"
    )
endif()

add_subdirectory(libs/juce)

# ============================================================================
# GUI Library
# ============================================================================

juce_add_module(src/GUI)

add_library(AuroraGUI STATIC
    src/GUI/LookAndFeel/AuroraLookAndFeel.cpp
    src/GUI/Components/AuroraKnob.cpp
    src/GUI/Components/AuroraSlider.cpp
    src/GUI/Components/AuroraButton.cpp
    src/GUI/Components/AuroraWaveformDisplay.cpp
    src/GUI/Components/AuroraSpectrumAnalyzer.cpp
    src/GUI/Components/AuroraKeyboard.cpp
    src/GUI/Editors/ZoneEditor.cpp
    src/GUI/Editors/MappingEditor.cpp
    src/GUI/Editors/ModMatrixEditor.cpp
    src/GUI/Editors/EffectRackEditor.cpp
    src/GUI/PluginEditor.cpp
)
target_include_directories(AuroraGUI PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/src/GUI
)
target_link_libraries(AuroraGUI PRIVATE 
    juce::juce_gui_extra
    juce::juce_opengl
    AuroraCore
    AuroraUtils
    AuroraPreset
    AuroraBrowser
)
target_compile_features(AuroraGUI PUBLIC cxx_std_20)
set_audible_warnings(AuroraGUI)

# ============================================================================
# Main Plugin
# ============================================================================

juce_add_vst3(AuroraSynthPlugin
    COMPANY_NAME "Aurora Audio Technologies"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MFX_EFFECT FALSE
    AUTO_COPY_EXTENSIONS TRUE
)

target_sources(AuroraSynthPlugin PRIVATE
    src/Plugin/AuroraSynthProcessor.cpp
    src/Plugin/AuroraSynthController.cpp
    src/Plugin/PluginEntry.cpp
)

target_include_directories(AuroraSynthPlugin PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Plugin
)

target_link_libraries(AuroraSynthPlugin PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_dsp
    AuroraCore
    AuroraDSP
    AuroraUtils
    AuroraDatabase
    AuroraVoiceManager
    AuroraStreaming
    AuroraSampler
    AuroraSynthesis
    AuroraEffects
    AuroraModulation
    AuroraSequencer
    AuroraBrowser
    AuroraPreset
    AuroraGUI
)

target_compile_features(AuroraSynthPlugin PRIVATE cxx_std_20)
set_audible_warnings(AuroraSynthPlugin)

# Plugin versioning
target_compile_definitions(AuroraSynthPlugin PRIVATE
    JUCE_PLUGINHOST_VST3=1
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_PRODUCT_USAGE=0
    AURORA_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
    AURORA_VERSION_MINOR=${PROJECT_VERSION_MINOR}
    AURORA_VERSION_PATCH=${PROJECT_VERSION_PATCH}
)

# Set VST3 category
set_target_properties(AuroraSynthPlugin PROPERTIES
    VST3_CATEGORIES "Instrument;Sampler;Synthesizer"
)

# ============================================================================
# Tests
# ============================================================================

option(BUILD_TESTS "Build unit tests" ON)

if(BUILD_TESTS)
    include(FetchContent)
    
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG release-1.13.0
    )
    
    FetchContent_MakeAvailable(googletest)
    
    enable_testing()
    
    # Unit Tests
    add_executable(AuroraUnitTests
        tests/UnitTests/TestVoiceAllocator.cpp
        tests/UnitTests/TestResampler.cpp
        tests/UnitTests/TestModMatrix.cpp
        tests/UnitTests/TestEffectChain.cpp
    )
    
    target_link_libraries(AuroraUnitTests PRIVATE
        AuroraCore
        AuroraDSP
        AuroraVoiceManager
        AuroraModulation
        AuroraEffects
        GTest::gtest_main
    )
    
    include(GoogleTest)
    gtest_discover_tests(AuroraUnitTests)
    
    # Integration Tests
    add_executable(AuroraIntegrationTests
        tests/IntegrationTests/TestAudioGraph.cpp
        tests/IntegrationTests/TestStreamingEngine.cpp
    )
    
    target_link_libraries(AuroraIntegrationTests PRIVATE
        AuroraCore
        AuroraDSP
        AuroraVoiceManager
        AuroraStreaming
        AuroraSampler
        GTest::gtest_main
    )
    
    gtest_discover_tests(AuroraIntegrationTests)
endif()

# ============================================================================
# Installation
# ============================================================================

include(GNUInstallDirs)

install(TARGETS AuroraSynthPlugin
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}/VST3
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}/VST3
)

# Install common files
install(FILES README.md LICENSE DESTINATION ${CMAKE_INSTALL_DOCDIR})
install(DIRECTORY resources/presets DESTINATION ${CMAKE_INSTALL_DATADIR}/AuroraSynth)

# ============================================================================
# Documentation Generation
# ============================================================================

find_package(Doxygen QUIET)

if(DOXYGEN_FOUND)
    set(DOXYGEN_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/docs)
    set(DOXYGEN_GENERATE_HTML YES)
    set(DOXYGEN_GENERATE_MAN NO)
    
    doxygen_add_docs(AuroraDocs
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        COMMENT "Generating API documentation with Doxygen"
    )
endif()

# ============================================================================
# Summary
# ============================================================================

message(STATUS "")
message(STATUS "========================================")
message(STATUS "AuroraSynth Build Configuration")
message(STATUS "========================================")
message(STATUS "Version: ${PROJECT_VERSION}")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "System: ${CMAKE_SYSTEM_NAME} ${CMAKE_SYSTEM_PROCESSOR}")
message(STATUS "Build Tests: ${BUILD_TESTS}")
message(STATUS "========================================")
message(STATUS "")
