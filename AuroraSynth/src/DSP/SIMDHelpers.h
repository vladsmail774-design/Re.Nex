#pragma once

/**
 * @file SIMDHelpers.h
 * @brief SIMD оптимизации и AVX2 функции для высокопроизводительной обработки аудио
 * 
 * Этот модуль предоставляет абстракции для SIMD операций с автоматическим выбором
 * наилучшей доступной инструкции на этапе компиляции и рантайма.
 * 
 * @module DSP
 * @dependency Core
 */

#include <cstdint>
#include <cstring>
#include <type_traits>
#include <immintrin.h>

#include "Core/AuroraTypes.h"
#include "Core/AuroraConstants.h"

namespace Aurora::DSP
{

//==============================================================================
/**
 * @class SIMDHelpers
 * @brief Статический класс с утилитами для SIMD операций
 * 
 * Предоставляет функции для:
 * - Векторизации арифметических операций
 * - Пакетной обработки данных
 * - Оптимизированных математических функций
 * - Выравнивания памяти
 */
class SIMDHelpers final
{
public:
    SIMDHelpers() = delete;
    ~SIMDHelpers() = delete;

    //==========================================================================
    /**
     * @brief Выделение выровненной памяти
     * @param size Размер в байтах
     * @param alignment Выравнивание (должно быть степенью двойки)
     * @return Указатель на выровненную память
     */
    [[nodiscard]] static void* allocateAligned(size_t size, size_t alignment = 32) noexcept
    {
        #if defined(_MSC_VER)
            return _aligned_malloc(size, alignment);
        #else
            void* ptr = nullptr;
            if (posix_memalign(&ptr, alignment, size) != 0)
                return nullptr;
            return ptr;
        #endif
    }

    /**
     * @brief Освобождение выровненной памяти
     * @param ptr Указатель на память
     */
    static void freeAligned(void* ptr) noexcept
    {
        #if defined(_MSC_VER)
            _aligned_free(ptr);
        #else
            free(ptr);
        #endif
    }

    //==========================================================================
    // AVX2 векторные операции
    //==========================================================================

    /**
     * @brief Пакетное сложение float массивов с использованием AVX2
     * @param dest Результирующий массив
     * @param src1 Первый массив
     * @param src2 Второй массив
     * @param count Количество элементов (должно быть кратно 8)
     * 
     * Обрабатывает по 8 float за одну инструкцию (256 бит / 32 бита = 8)
     */
    static void addFloats_AVX2(float* dest, const float* src1, const float* src2, size_t count) noexcept
    {
        jassert(count % 8 == 0); // Требуется выравнивание
        
        const size_t simdCount = count / 8;
        
        for (size_t i = 0; i < simdCount; ++i)
        {
            const __m256 v1 = _mm256_loadu_ps(src1 + i * 8);
            const __m256 v2 = _mm256_loadu_ps(src2 + i * 8);
            const __m256 result = _mm256_add_ps(v1, v2);
            _mm256_storeu_ps(dest + i * 8, result);
        }
    }

    /**
     * @brief Пакетное умножение float массивов с использованием AVX2
     * @param dest Результирующий массив
     * @param src1 Первый массив
     * @param src2 Второй массив
     * @param count Количество элементов (должно быть кратно 8)
     */
    static void multiplyFloats_AVX2(float* dest, const float* src1, const float* src2, size_t count) noexcept
    {
        jassert(count % 8 == 0);
        
        const size_t simdCount = count / 8;
        
        for (size_t i = 0; i < simdCount; ++i)
        {
            const __m256 v1 = _mm256_loadu_ps(src1 + i * 8);
            const __m256 v2 = _mm256_loadu_ps(src2 + i * 8);
            const __m256 result = _mm256_mul_ps(v1, v2);
            _mm256_storeu_ps(dest + i * 8, result);
        }
    }

    /**
     * @brief Пакетное умножение массива на скаляр с использованием AVX2
     * @param dest Результирующий массив
     * @param src Исходный массив
     * @param scalar Скаляр для умножения
     * @param count Количество элементов (должно быть кратно 8)
     */
    static void multiplyByScalar_AVX2(float* dest, const float* src, float scalar, size_t count) noexcept
    {
        jassert(count % 8 == 0);
        
        const __m256 vScalar = _mm256_set1_ps(scalar);
        const size_t simdCount = count / 8;
        
        for (size_t i = 0; i < simdCount; ++i)
        {
            const __m256 v = _mm256_loadu_ps(src + i * 8);
            const __m256 result = _mm256_mul_ps(v, vScalar);
            _mm256_storeu_ps(dest + i * 8, result);
        }
    }

    /**
     * @brief Пакетное сложение double массивов с использованием AVX2
     * @param dest Результирующий массив
     * @param src1 Первый массив
     * @param src2 Второй массив
     * @param count Количество элементов (должно быть кратно 4)
     * 
     * Обрабатывает по 4 double за одну инструкцию (256 бит / 64 бита = 4)
     */
    static void addDoubles_AVX2(double* dest, const double* src1, const double* src2, size_t count) noexcept
    {
        jassert(count % 4 == 0);
        
        const size_t simdCount = count / 4;
        
        for (size_t i = 0; i < simdCount; ++i)
        {
            const __m256d v1 = _mm256_loadu_pd(src1 + i * 4);
            const __m256d v2 = _mm256_loadu_pd(src2 + i * 4);
            const __m256d result = _mm256_add_pd(v1, v2);
            _mm256_storeu_pd(dest + i * 4, result);
        }
    }

    /**
     * @brief Пакетное умножение double массивов с использованием AVX2
     * @param dest Результирующий массив
     * @param src1 Первый массив
     * @param src2 Второй массив
     * @param count Количество элементов (должно быть кратно 4)
     */
    static void multiplyDoubles_AVX2(double* dest, const double* src1, const double* src2, size_t count) noexcept
    {
        jassert(count % 4 == 0);
        
        const size_t simdCount = count / 4;
        
        for (size_t i = 0; i < simdCount; ++i)
        {
            const __m256d v1 = _mm256_loadu_pd(src1 + i * 4);
            const __m256d v2 = _mm256_loadu_pd(src2 + i * 4);
            const __m256d result = _mm256_mul_pd(v1, v2);
            _mm256_storeu_pd(dest + i * 4, result);
        }
    }

    //==========================================================================
    // Векторные математические функции
    //==========================================================================

    /**
     * @brief Быстрое приближенное вычисление обратного квадратного корня (RSQRT)
     * @param values Массив значений
     * @param count Количество элементов
     * 
     * Использует инструкцию VRSQTPS для быстрого вычисления
     * Точность: ~11 бит, подходит для нормализации векторов
     */
    static void rsqrtApprox_AVX2(float* values, size_t count) noexcept
    {
        const size_t simdCount = count - (count % 8);
        
        for (size_t i = 0; i < simdCount; i += 8)
        {
            const __m256 v = _mm256_loadu_ps(values + i);
            const __m256 rsqrt = _mm256_rsqrt_ps(v);
            _mm256_storeu_ps(values + i, rsqrt);
        }
        
        // Оставшиеся элементы обрабатываем скалярно
        for (size_t i = simdCount; i < count; ++i)
        {
            values[i] = 1.0f / std::sqrt(values[i]);
        }
    }

    /**
     * @brief Пакетное вычисление абсолютных значений
     * @param dest Результирующий массив
     * @param src Исходный массив
     * @param count Количество элементов (должно быть кратно 8)
     */
    static void absFloats_AVX2(float* dest, const float* src, size_t count) noexcept
    {
        jassert(count % 8 == 0);
        
        const __m256 signMask = _mm256_set1_ps(-0.0f);
        const size_t simdCount = count / 8;
        
        for (size_t i = 0; i < simdCount; ++i)
        {
            const __m256 v = _mm256_loadu_ps(src + i * 8);
            const __m256 result = _mm256_andnot_ps(signMask, v);
            _mm256_storeu_ps(dest + i * 8, result);
        }
    }

    /**
     * @brief Пакетное вычисление минимума
     * @param dest Результирующий массив
     * @param src1 Первый массив
     * @param src2 Второй массив
     * @param count Количество элементов (должно быть кратно 8)
     */
    static void minFloats_AVX2(float* dest, const float* src1, const float* src2, size_t count) noexcept
    {
        jassert(count % 8 == 0);
        
        const size_t simdCount = count / 8;
        
        for (size_t i = 0; i < simdCount; ++i)
        {
            const __m256 v1 = _mm256_loadu_ps(src1 + i * 8);
            const __m256 v2 = _mm256_loadu_ps(src2 + i * 8);
            const __m256 result = _mm256_min_ps(v1, v2);
            _mm256_storeu_ps(dest + i * 8, result);
        }
    }

    /**
     * @brief Пакетное вычисление максимума
     * @param dest Результирующий массив
     * @param src1 Первый массив
     * @param src2 Второй массив
     * @param count Количество элементов (должно быть кратно 8)
     */
    static void maxFloats_AVX2(float* dest, const float* src1, const float* src2, size_t count) noexcept
    {
        jassert(count % 8 == 0);
        
        const size_t simdCount = count / 8;
        
        for (size_t i = 0; i < simdCount; ++i)
        {
            const __m256 v1 = _mm256_loadu_ps(src1 + i * 8);
            const __m256 v2 = _mm256_loadu_ps(src2 + i * 8);
            const __m256 result = _mm256_max_ps(v1, v2);
            _mm256_storeu_ps(dest + i * 8, result);
        }
    }

    /**
     * @brief Пакетное ограничение значений диапазоном (clamp)
     * @param dest Результирующий массив
     * @param src Исходный массив
     * @param minVal Минимальное значение
     * @param maxVal Максимальное значение
     * @param count Количество элементов (должно быть кратно 8)
     */
    static void clampFloats_AVX2(float* dest, const float* src, float minVal, float maxVal, size_t count) noexcept
    {
        jassert(count % 8 == 0);
        jassert(minVal <= maxVal);
        
        const __m256 vMin = _mm256_set1_ps(minVal);
        const __m256 vMax = _mm256_set1_ps(maxVal);
        const size_t simdCount = count / 8;
        
        for (size_t i = 0; i < simdCount; ++i)
        {
            const __m256 v = _mm256_loadu_ps(src + i * 8);
            const __m256 clamped = _mm256_min_ps(_mm256_max_ps(v, vMin), vMax);
            _mm256_storeu_ps(dest + i * 8, clamped);
        }
    }

    //==========================================================================
    // Проверка поддержки CPU
    //==========================================================================

    /**
     * @brief Проверка поддержки AVX2 процессором
     * @return true если AVX2 поддерживается
     */
    [[nodiscard]] static bool hasAVX2() noexcept
    {
        int cpuInfo[4];
        #if defined(_MSC_VER)
            __cpuid(cpuInfo, 7);
            return (cpuInfo[1] & (1 << 5)) != 0; // EBX bit 5
        #else
            __cpuid_count(7, 0, cpuInfo[0], cpuInfo[1], cpuInfo[2], cpuInfo[3]);
            return (cpuInfo[1] & (1 << 5)) != 0;
        #endif
    }

    /**
     * @brief Проверка поддержки AVX процессором
     * @return true если AVX поддерживается
     */
    [[nodiscard]] static bool hasAVX() noexcept
    {
        int cpuInfo[4];
        #if defined(_MSC_VER)
            __cpuidex(cpuInfo, 1, 0);
            return (cpuInfo[2] & (1 << 28)) != 0; // ECX bit 28
        #else
            __cpuid_count(1, 0, cpuInfo[0], cpuInfo[1], cpuInfo[2], cpuInfo[3]);
            return (cpuInfo[2] & (1 << 28)) != 0;
        #endif
    }

    /**
     * @brief Проверка поддержки FMA (Fused Multiply-Add)
     * @return true если FMA поддерживается
     */
    [[nodiscard]] static bool hasFMA() noexcept
    {
        int cpuInfo[4];
        #if defined(_MSC_VER)
            __cpuidex(cpuInfo, 1, 0);
            return (cpuInfo[2] & (1 << 12)) != 0; // ECX bit 12
        #else
            __cpuid_count(1, 0, cpuInfo[0], cpuInfo[1], cpuInfo[2], cpuInfo[3]);
            return (cpuInfo[2] & (1 << 12)) != 0;
        #endif
    }

private:
    //==========================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SIMDHelpers)
};

//==============================================================================
/**
 * @class VectorizedOperations
 * @brief Шаблонный класс для векторизованных операций с автоматическим выбором реализации
 * 
 * Автоматически выбирает между скалярной и SIMD реализацией в зависимости
 * от размера данных и поддержки инструкций процессором.
 */
template<typename FloatType>
class VectorizedOperations
{
public:
    using Float = FloatType;
    static constexpr bool isDouble = std::is_same_v<FloatType, double>;
    static constexpr size_t simdWidth = isDouble ? 4 : 8; // AVX2: 4 doubles или 8 floats

    /**
     * @brief Сложение двух массивов
     */
    static void add(Float* dest, const Float* src1, const Float* src2, size_t count) noexcept
    {
        if constexpr (std::is_same_v<FloatType, float>)
        {
            if (count >= simdWidth && SIMDHelpers::hasAVX2())
            {
                const size_t simdCount = count - (count % simdWidth);
                SIMDHelpers::addFloats_AVX2(dest, src1, src2, simdCount);
                
                // Оставшиеся элементы
                for (size_t i = simdCount; i < count; ++i)
                    dest[i] = src1[i] + src2[i];
                return;
            }
        }
        else if constexpr (std::is_same_v<FloatType, double>)
        {
            if (count >= simdWidth && SIMDHelpers::hasAVX2())
            {
                const size_t simdCount = count - (count % simdWidth);
                SIMDHelpers::addDoubles_AVX2(dest, src1, src2, simdCount);
                
                for (size_t i = simdCount; i < count; ++i)
                    dest[i] = src1[i] + src2[i];
                return;
            }
        }
        
        // Скалярная реализация по умолчанию
        for (size_t i = 0; i < count; ++i)
            dest[i] = src1[i] + src2[i];
    }

    /**
     * @brief Умножение двух массивов
     */
    static void multiply(Float* dest, const Float* src1, const Float* src2, size_t count) noexcept
    {
        if constexpr (std::is_same_v<FloatType, float>)
        {
            if (count >= simdWidth && SIMDHelpers::hasAVX2())
            {
                const size_t simdCount = count - (count % simdWidth);
                SIMDHelpers::multiplyFloats_AVX2(dest, src1, src2, simdCount);
                
                for (size_t i = simdCount; i < count; ++i)
                    dest[i] = src1[i] * src2[i];
                return;
            }
        }
        else if constexpr (std::is_same_v<FloatType, double>)
        {
            if (count >= simdWidth && SIMDHelpers::hasAVX2())
            {
                const size_t simdCount = count - (count % simdWidth);
                SIMDHelpers::multiplyDoubles_AVX2(dest, src1, src2, simdCount);
                
                for (size_t i = simdCount; i < count; ++i)
                    dest[i] = src1[i] * src2[i];
                return;
            }
        }
        
        for (size_t i = 0; i < count; ++i)
            dest[i] = src1[i] * src2[i];
    }

    /**
     * @brief Умножение массива на скаляр
     */
    static void multiplyByScalar(Float* dest, const Float* src, Float scalar, size_t count) noexcept
    {
        if constexpr (std::is_same_v<FloatType, float>)
        {
            if (count >= simdWidth && SIMDHelpers::hasAVX2())
            {
                const size_t simdCount = count - (count % simdWidth);
                SIMDHelpers::multiplyByScalar_AVX2(dest, src, scalar, simdCount);
                
                for (size_t i = simdCount; i < count; ++i)
                    dest[i] = src[i] * scalar;
                return;
            }
        }
        
        for (size_t i = 0; i < count; ++i)
            dest[i] = src[i] * scalar;
    }

    /**
     * @brief Ограничение значений диапазоном
     */
    static void clamp(Float* dest, const Float* src, Float minVal, Float maxVal, size_t count) noexcept
    {
        if constexpr (std::is_same_v<FloatType, float>)
        {
            if (count >= simdWidth && SIMDHelpers::hasAVX2())
            {
                const size_t simdCount = count - (count % simdWidth);
                SIMDHelpers::clampFloats_AVX2(dest, src, minVal, maxVal, simdCount);
                
                for (size_t i = simdCount; i < count; ++i)
                    dest[i] = juce::jlimit(minVal, maxVal, src[i]);
                return;
            }
        }
        
        for (size_t i = 0; i < count; ++i)
            dest[i] = juce::jlimit(minVal, maxVal, src[i]);
    }
};

} // namespace Aurora::DSP
