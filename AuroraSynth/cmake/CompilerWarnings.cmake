# ============================================================================
# Compiler Warnings Configuration
# ============================================================================
# Настройки предупреждений компилятора для максимального качества кода
# ============================================================================

function(set_audible_warnings target)
    if(MSVC)
        # Warning level 4 (highest for production code)
        target_compile_options(${target} PRIVATE /W4)
        
        # Treat warnings as errors in Debug builds
        target_compile_options(${target} PRIVATE $<$<CONFIG:Debug>:/WX>)
        
        # Specific warning configurations
        target_compile_options(${target} PRIVATE
            # Disable unused local function warnings (common in JUCE)
            /wd4505
            
            # Disable padding warnings for SIMD structures
            /wd4324
            
            # Enable additional useful warnings
            /w14640  # thread unsafe static member initialization
            /w14826  # conversion from 'type1' to 'type2' is sign-extended
            /w14905  # wide string literal cast to 'LPSTR'
            /w14906  # string literal cast to 'LPWSTR'
            /w14928  # illegal copy-initialization
        )
        
        # Enable conformance mode
        target_compile_options(${target} PRIVATE
            /permissive-
            /Zc:__cplusplus
            /Zc:inline
            /Zc:wchar_t
            /Zc:forScope
            /Zc:auto
        )
        
        # Enable enhanced debugging information
        target_compile_options(${target} PRIVATE
            $<$<CONFIG:Debug>:/Zi>
            $<$<CONFIG:Release>:/Zi>
        )
        
        # Enable intrinsic functions for performance
        target_compile_options(${target} PRIVATE /Oi)
        
        # Enable function-level linking
        target_compile_options(${target} PRIVATE /Gy)
        
        # Enable whole program optimization in Release
        target_compile_options(${target} PRIVATE 
            $<$<CONFIG:Release>:/GL>
        )
        
    else()
        message(WARNING "AuroraSynth is optimized for MSVC on Windows")
    endif()
endfunction()

# ============================================================================
# AVX2 Optimization Helper
# ============================================================================

function(enable_avx2_optimization target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /arch:AVX2)
        
        # Define macro for runtime detection
        target_compile_definitions(${target} PRIVATE AURORA_HAS_AVX2=1)
    endif()
endfunction()
