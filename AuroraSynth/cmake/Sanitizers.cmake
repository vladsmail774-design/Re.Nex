# ============================================================================
# Sanitizers Configuration
# ============================================================================
# Настройки санитайзеров для отладки и тестирования
# ============================================================================

option(ENABLE_ASAN "Enable Address Sanitizer" OFF)
option(ENABLE_USAN "Enable Undefined Behavior Sanitizer" OFF)
option(ENABLE_TSAN "Enable Thread Sanitizer" OFF)

function(enable_sanitizers target)
    if(MSVC)
        # MSVC has limited sanitizer support compared to Clang/GCC
        # Enable Address Sanitizer for MSVC (available in VS 2019+)
        if(ENABLE_ASAN)
            target_compile_options(${target} PRIVATE 
                $<$<CONFIG:Debug>:/fsanitize=address>
            )
            message(STATUS "Address Sanitizer enabled for ${target}")
        endif()
        
        # Enable /RTC for runtime checks in Debug
        target_compile_options(${target} PRIVATE
            $<$<CONFIG:Debug>:/RTC1>
        )
    else()
        message(WARNING "Full sanitizer support requires MSVC on Windows")
        
        # Fallback for Clang/GCC (for development on other platforms)
        if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
            if(ENABLE_ASAN)
                target_compile_options(${target} PRIVATE -fsanitize=address)
                target_link_options(${target} PRIVATE -fsanitize=address)
            endif()
            
            if(ENABLE_USAN)
                target_compile_options(${target} PRIVATE -fsanitize=undefined)
                target_link_options(${target} PRIVATE -fsanitize=undefined)
            endif()
            
            if(ENABLE_TSAN)
                target_compile_options(${target} PRIVATE -fsanitize=thread)
                target_link_options(${target} PRIVATE -fsanitize=thread)
            endif()
        endif()
    endif()
endfunction()

# ============================================================================
# Runtime Checks Configuration
# ============================================================================

function(enable_runtime_checks target)
    if(MSVC)
        # Enable security checks
        target_compile_options(${target} PRIVATE /GS)
        
        # Enable control flow guard
        target_compile_options(${target} PRIVATE /guard:cf)
        
        # Buffer security check
        target_compile_definitions(${target} PRIVATE 
            _CRT_SECURE_NO_WARNINGS
            _CRT_NONSTDC_NO_DEPRECATE
        )
    endif()
endfunction()
