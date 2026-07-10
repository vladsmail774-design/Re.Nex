# AuroraSynth Effects Engine Module
# CMakeLists.txt for effects library

add_library(AuroraEffects STATIC
    AuroraEffectBase.h
    AuroraCompressor.h
    AuroraEQ.h
    AuroraModulation.h
    AuroraDistortion.h
    AuroraSpatial.h
    AuroraEffectRack.h
)

target_include_directories(AuroraEffects PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/src/core
    ${CMAKE_SOURCE_DIR}/src/dsp
)

target_link_libraries(AuroraEffects PUBLIC
    AuroraCore
    AuroraDSP
    JUCE::JUCE
)

target_compile_features(AuroraEffects PUBLIC cxx_std_20)

# AVX2 оптимизация
if(MSVC)
    target_compile_options(AuroraEffects PRIVATE /arch:AVX2)
else()
    target_compile_options(AuroraEffects PRIVATE -mavx2)
endif()

# Unit Tests
if(BUILD_TESTS)
    add_executable(EffectsEngineTests
        tests/effects/EffectsEngineTests.cpp
    )
    
    target_link_libraries(EffectsEngineTests PRIVATE
        AuroraEffects
        GTest::gtest_main
    )
    
    gtest_discover_tests(EffectsEngineTests)
endif()
