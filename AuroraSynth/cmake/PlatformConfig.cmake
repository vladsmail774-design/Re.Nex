# ============================================================================
# Platform Configuration
# ============================================================================
# Специфичные настройки для Windows x64 платформы
# ============================================================================

# Verify platform
if(NOT WIN32)
    message(WARNING 
        "AuroraSynth is optimized for Windows x64.\n"
        "Current platform: ${CMAKE_SYSTEM_NAME}"
    )
endif()

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR 
        "AuroraSynth requires 64-bit architecture.\n"
        "Please use a 64-bit compiler and build system."
    )
endif()

# ============================================================================
# Windows SDK Requirements
# ============================================================================

set(MINIMUM_WINDOWS_SDK_VERSION 10.0.22000.0)  # Windows 11

if(WIN32)
    # Check Windows SDK version
    if(DEFINED WindowsSDKVersion)
        if(WindowsSDKVersion VERSION_LESS MINIMUM_WINDOWS_SDK_VERSION)
            message(WARNING 
                "Windows SDK version ${WindowsSDKVersion} is detected.\n"
                "Minimum required: ${MINIMUM_WINDOWS_SDK_VERSION}\n"
                "Some features may not be available."
            )
        endif()
    endif()
    
    # Define Windows version macros
    add_compile_definitions(
        _WIN32_WINNT=0x0A00  # Windows 10/11
        WINVER=0x0A00
        NTDDI_VERSION=0x0A00000B
    )
endif()

# ============================================================================
# High DPI Support
# ============================================================================

if(WIN32)
    # Enable High DPI awareness
    add_compile_definitions(
        AURORA_HIGH_DPI=1
        DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2=1
    )
endif()

# ============================================================================
# Unicode Configuration
# ============================================================================

# Force Unicode build
add_compile_definitions(
    UNICODE
    _UNICODE
    AURORA_UNICODE=1
)

# Set execution character set to UTF-8
if(MSVC)
    add_compile_options(/utf-8)
endif()

# ============================================================================
# Memory Alignment for AVX2
# ============================================================================

# Ensure 32-byte alignment for AVX2 data structures
add_compile_definitions(
    AURORA_ALIGNAVX2=alignas(32)
)

# ============================================================================
# Thread Configuration
# ============================================================================

# Enable hardware concurrency detection
add_compile_definitions(
    AURORA_MULTITHREAD=1
)

# ============================================================================
# Performance Optimizations
# ============================================================================

if(MSVC)
    # Release build optimizations
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /O2 /Ob2 /Ot /Oy")
    
    # Enable link-time code generation for Release
    set(CMAKE_EXE_LINKER_FLAGS_RELEASE "${CMAKE_EXE_LINKER_FLAGS_RELEASE} /LTCG")
    set(CMAKE_SHARED_LINKER_FLAGS_RELEASE "${CMAKE_SHARED_LINKER_FLAGS_RELEASE} /LTCG")
    
    # Disable incremental linking in Release
    set(CMAKE_EXE_LINKER_FLAGS_RELEASE "${CMAKE_EXE_LINKER_FLAGS_RELEASE} /INCREMENTAL:NO")
    
    # Debug build settings
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} /Od /Zi")
    
    # RelWithDebInfo - optimized with debug info
    set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS_RELWITHDEBINFO} /O2 /Zi")
endif()

# ============================================================================
# Stack Size Configuration
# ============================================================================

# Set stack size to 8MB for complex processing
if(MSVC)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} /STACK:8388608")
    set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} /STACK:8388608")
endif()

# ============================================================================
# Import Library Configuration
# ============================================================================

# Generate import libraries for all targets
set(CMAKE_IMPORT_LIBRARY_SUFFIX .lib)

# ============================================================================
# Runtime Library Selection
# ============================================================================

# Use static runtime library for standalone distribution
option(AURORA_STATIC_RUNTIME "Link statically to C++ runtime" OFF)

if(AURORA_STATIC_RUNTIME)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
else()
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL$<$<CONFIG:Debug>:Debug>")
endif()

# ============================================================================
# Version Information
# ============================================================================

# Embed version information in binaries
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/VersionInfo.rc.in
    ${CMAKE_CURRENT_BINARY_DIR}/VersionInfo.rc
    @ONLY
)

# ============================================================================
# Output Directories
# ============================================================================

# Organize output directories
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# VST3 plugin output directory
set(VST3_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/plugins/VST3)

# ============================================================================
# Precompiled Headers (Optional)
# ============================================================================

option(USE_PRECOMPILED_HEADERS "Use precompiled headers for faster builds" ON)

if(USE_PRECOMPILED_HEADERS AND MSVC)
    # PCH can be enabled per-target for faster compilation
    message(STATUS "Precompiled headers enabled")
endif()

# ============================================================================
# Parallel Build Configuration
# ============================================================================

# Enable parallel builds by default
if(NOT CMAKE_BUILD_PARALLEL_LEVEL)
    include(ProcessorCount)
    ProcessorCount(NUM_CORES)
    if(NUM_CORES GREATER 0)
        set(CMAKE_BUILD_PARALLEL_LEVEL ${NUM_CORES})
    endif()
endif()

message(STATUS "Parallel build level: ${CMAKE_BUILD_PARALLEL_LEVEL}")

# ============================================================================
# Summary
# ============================================================================

message(STATUS "")
message(STATUS "Platform Configuration:")
message(STATUS "  System: ${CMAKE_SYSTEM_NAME} ${CMAKE_SYSTEM_PROCESSOR}")
message(STATUS "  Architecture: ${CMAKE_SIZEOF_VOID_P}-bit")
message(STATUS "  Static Runtime: ${AURORA_STATIC_RUNTIME}")
message(STATUS "  Precompiled Headers: ${USE_PRECOMPILED_HEADERS}")
message(STATUS "")
