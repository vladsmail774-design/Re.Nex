// ============================================================================
// AuroraTypes.h - Базовые типы данных для AuroraSynth
// ============================================================================
// 
// Этот файл содержит определения базовых типов, используемых во всём проекте.
// Все типы имеют фиксированный размер для обеспечения кроссплатформенной
// совместимости и предсказуемого поведения.
//
// @file AuroraTypes.h
// @module Core
// @version 1.0.0
// ============================================================================

#pragma once

#include <cstdint>
#include <cstddef>
#include <limits>
#include <type_traits>
#include <concepts>

namespace aurora {

// ============================================================================
// Базовые целочисленные типы с фиксированным размером
// ============================================================================

using int8 = std::int8_t;
using int16 = std::int16_t;
using int32 = std::int32_t;
using int64 = std::int64_t;

using uint8 = std::uint8_t;
using uint16 = std::uint16_t;
using uint32 = std::uint32_t;
using uint64 = std::uint64_t;

// ============================================================================
// Типы с плавающей точкой
// ============================================================================

using float32 = float;
using float64 = double;

// Основной тип для аудио обработки (64-bit для максимальной точности)
using Sample = float64;

// ============================================================================
// Специализированные аудио типы
// ============================================================================

/**
 * @brief Тип для представления MIDI нот (0-127)
 */
using MidiNote = uint8;

/**
 * @brief Тип для представления MIDI velocity (0-127)
 */
using MidiVelocity = uint8;

/**
 * @brief Тип для представления MIDI контроллеров (0-127)
 */
using MidiController = uint8;

/**
 * @brief Тип для представления частоты дискретизации
 */
using SampleRate = float64;

/**
 * @brief Тип для представления времени в секундах
 */
using TimeSeconds = float64;

/**
 * @brief Тип для представления времени в миллисекундах
 */
using TimeMilliseconds = float32;

/**
 * @brief Тип для представления темпа (BPM)
 */
using Tempo = float32;

/**
 * @brief Тип для представления музыкального интервала в центах
 */
using Cents = float32;

/**
 * @brief Тип для представления коэффициента усиления (линейный)
 */
using Gain = float32;

/**
 * @brief Тип для представления коэффициента усиления (dB)
 */
using GainDB = float32;

/**
 * @brief Тип для представления частоты в Герцах
 */
using Frequency = float32;

/**
 * @brief Тип для представления фазы (0.0 - 1.0)
 */
using Phase = float32;

/**
 * @brief Тип для представления номера сэмпла в буфере
 */
using SampleIndex = uint64;

/**
 * @brief Тип для представления размера буфера
 */
using BufferSize = uint32;

/**
 * @brief Тип для представления количества голосов
 */
using VoiceCount = uint16;

/**
 * @brief Тип для представления ID голоса
 */
using VoiceId = uint16;

/**
 * @brief Тип для представления ID слоя
 */
using LayerId = uint16;

/**
 * @brief Тип для представления ID зоны
 */
using ZoneId = uint16;

/**
 * @brief Тип для представления ID инструмента
 */
using InstrumentId = uint32;

/**
 * @brief Тип для представления ID пресета
 */
using PresetId = uint32;

/**
 * @brief Тип для представления ID эффекта
 */
using EffectId = uint16;

/**
 * @brief Тип для представления ID параметра
 */
using ParameterId = uint32;

// ============================================================================
// Константы
// ============================================================================

/**
 * @brief Максимальное количество полифонических голосов
 */
constexpr VoiceCount MAX_VOICES = 256;

/**
 * @brief Максимальное количество слоёв на зону
 */
constexpr LayerId MAX_LAYERS_PER_ZONE = 128;

/**
 * @brief Максимальное количество зон на инструмент
 */
constexpr ZoneId MAX_ZONES_PER_INSTRUMENT = 1024;

/**
 * @brief Минимальная частота дискретизации
 */
constexpr SampleRate MIN_SAMPLE_RATE = 44100.0;

/**
 * @brief Максимальная частота дискретизации
 */
constexpr SampleRate MAX_SAMPLE_RATE = 384000.0;

/**
 * @brief Стандартная частота дискретизации
 */
constexpr SampleRate STANDARD_SAMPLE_RATE = 48000.0;

/**
 * @brief Минимальный размер буфера
 */
constexpr BufferSize MIN_BUFFER_SIZE = 32;

/**
 * @brief Максимальный размер буфера
 */
constexpr BufferSize MAX_BUFFER_SIZE = 8192;

/**
 * @brief MIDI нота A4 (440 Hz)
 */
constexpr MidiNote MIDI_A4 = 69;

/**
 * @brief MIDI нота C4 (middle C)
 */
constexpr MidiNote MIDI_C4 = 60;

/**
 * @brief MIDI нота C-1 (самая низкая)
 */
constexpr MidiNote MIDI_C_MINUS_1 = 0;

/**
 * @brief MIDI нота G9 (самая высокая)
 */
constexpr MidiNote MIDI_G9 = 127;

/**
 * @brief Количество MIDI нот
 */
constexpr MidiNote MIDI_NOTE_COUNT = 128;

/**
 * @brief Максимальное значение velocity
 */
constexpr MidiVelocity MAX_VELOCITY = 127;

/**
 * @brief Минимальное значение velocity
 */
constexpr MidiVelocity MIN_VELOCITY = 0;

/**
 * @brief Порог слышимости в dB
 */
constexpr GainDB THRESHOLD_OF_HEARING_DB = -96.0f;

/**
 * @brief Максимальный уровень в dB (0 dBFS)
 */
constexpr GainDB MAX_LEVEL_DB = 0.0f;

/**
 * @brief Пи с высокой точностью
 */
constexpr float64 PI = 3.14159265358979323846;

/**
 * @brief Два Пи
 */
constexpr float64 TWO_PI = 2.0 * PI;

/**
 * @brief Пи / 2
 */
constexpr float64 PI_HALF = PI / 2.0;

/**
 * @brief Эпсилон для сравнения float
 */
constexpr float32 FLOAT_EPSILON = 1.192092896e-07F;

/**
 * @brief Эпсилон для сравнения double
 */
constexpr float64 DOUBLE_EPSILON = 2.2204460492503131e-16;

// ============================================================================
// Концепции C++20 для проверки типов
// ============================================================================

/**
 * @brief Концепт для проверки числовых типов
 */
template<typename T>
concept Numeric = std::is_arithmetic_v<T>;

/**
 * @brief Концепт для проверки типов с плавающей точкой
 */
template<typename T>
concept FloatingPoint = std::is_floating_point_v<T>;

/**
 * @brief Концепт для проверки целочисленных типов
 */
template<typename T>
concept Integer = std::is_integral_v<T>;

/**
 * @brief Концепт для проверки подписанных целочисленных типов
 */
template<typename T>
concept SignedInteger = std::is_signed_v<T> && std::is_integral_v<T>;

/**
 * @brief Концепт для проверки неподписанных целочисленных типов
 */
template<typename T>
concept UnsignedInteger = std::is_unsigned_v<T> && std::is_integral_v<T>;

/**
 * @brief Концепт для проверки audio sample типа
 */
template<typename T>
concept SampleType = std::is_same_v<T, float32> || std::is_same_v<T, float64>;

// ============================================================================
// Вспомогательные функции конвертации
// ============================================================================

/**
 * @brief Конвертация MIDI ноты в частоту (Hz)
 * 
 * @param note MIDI нота (0-127)
 * @return Frequency Частота в Герцах
 */
[[nodiscard]] constexpr Frequency midiNoteToFrequency(MidiNote note) noexcept
{
    return static_cast<Frequency>(440.0 * std::pow(2.0, (static_cast<int>(note) - 69) / 12.0));
}

/**
 * @brief Конвертация частоты в MIDI ноту
 * 
 * @param frequency Частота в Герцах
 * @return MidiNote MIDI нота (округлённая)
 */
[[nodiscard]] constexpr MidiNote frequencyToMidiNote(Frequency frequency) noexcept
{
    if (frequency <= 0.0f)
        return 0;
    
    return static_cast<MidiNote>(std::clamp(
        static_cast<int>(69 + 12 * std::log2(frequency / 440.0)),
        0,
        127
    ));
}

/**
 * @brief Конвертация gain из dB в линейный
 * 
 * @param dbGain Gain в децибелах
 * @return Gain Линейный коэффициент усиления
 */
[[nodiscard]] constexpr Gain dbToLinear(GainDB dbGain) noexcept
{
    return static_cast<Gain>(std::pow(10.0f, dbGain / 20.0f));
}

/**
 * @brief Конвертация gain из линейного в dB
 * 
 * @param linearGain Линейный коэффициент усиления
 * @return GainDB Gain в децибелах
 */
[[nodiscard]] constexpr GainDB linearToDb(Gain linearGain) noexcept
{
    if (linearGain <= 0.0f)
        return THRESHOLD_OF_HEARING_DB;
    
    return static_cast<GainDB>(20.0f * std::log10(linearGain));
}

/**
 * @brief Конвертация миллисекунд в секунды
 * 
 * @param ms Время в миллисекундах
 * @return TimeSeconds Время в секундах
 */
[[nodiscard]] constexpr TimeSeconds msToSeconds(TimeMilliseconds ms) noexcept
{
    return static_cast<TimeSeconds>(ms) / 1000.0;
}

/**
 * @brief Конвертация секунд в миллисекунды
 * 
 * @param seconds Время в секундах
 * @return TimeMilliseconds Время в миллисекундах
 */
[[nodiscard]] constexpr TimeMilliseconds secondsToMs(TimeSeconds seconds) noexcept
{
    return static_cast<TimeMilliseconds>(seconds * 1000.0);
}

/**
 * @brief Вычисление количества сэмплов из времени
 * 
 * @param timeSeconds Время в секундах
 * @param sampleRate Частота дискретизации
 * @return BufferSize Количество сэмплов
 */
[[nodiscard]] constexpr BufferSize secondsToSamples(TimeSeconds timeSeconds, SampleRate sampleRate) noexcept
{
    return static_cast<BufferSize>(timeSeconds * sampleRate);
}

/**
 * @brief Вычисление времени из количества сэмплов
 * 
 * @param numSamples Количество сэмплов
 * @param sampleRate Частота дискретизации
 * @return TimeSeconds Время в секундах
 */
[[nodiscard]] constexpr TimeSeconds samplesToSeconds(BufferSize numSamples, SampleRate sampleRate) noexcept
{
    return static_cast<TimeSeconds>(numSamples) / sampleRate;
}

} // namespace aurora

// ============================================================================
// Макросы для выравнивания памяти (AVX2 требует 32 байта)
// ============================================================================

#define AURORA_ALIGNAS(n) alignas(n)
#define AURORA_CACHELINE_SIZE 64
#define AURORA_CACHELINE_ALIGNED alignas(AURORA_CACHELINE_SIZE)

// SIMD выравнивание для AVX2
#define AURORA_SIMD_ALIGN AURORA_ALIGNAS(32)

// ============================================================================
// Макросы для принудительного встраивания функций
// ============================================================================

#ifdef _MSC_VER
    #define AURORA_FORCE_INLINE __forceinline
    #define AURORA_NOINLINE __declspec(noinline)
#else
    #define AURORA_FORCE_INLINE inline __attribute__((always_inline))
    #define AURORA_NOINLINE __attribute__((noinline))
#endif

// ============================================================================
// Макросы для экспорта/импорта символов
// ============================================================================

#ifdef AURORA_BUILD_DLL
    #ifdef _MSC_VER
        #define AURORA_API __declspec(dllexport)
    #else
        #define AURORA_API __attribute__((visibility("default")))
    #endif
#else
    #ifdef _MSC_VER
        #define AURORA_API __declspec(dllimport)
    #else
        #define AURORA_API
    #endif
#endif

// Для статических библиотек
#undef AURORA_API
#define AURORA_API

// ============================================================================
// Макросы для предотвращения копирования
// ============================================================================

#define AURORA_DISABLE_COPY(Class) \
    Class(const Class&) = delete; \
    Class& operator=(const Class&) = delete;

#define AURORA_DEFAULT_COPY(Class) \
    Class(const Class&) = default; \
    Class& operator=(const Class&) = default;

// ============================================================================
// Макросы для перемещения
// ============================================================================

#define AURORA_DEFAULT_MOVE(Class) \
    Class(Class&&) noexcept = default; \
    Class& operator=(Class&&) noexcept = default;

#define AURORA_DISABLE_MOVE(Class) \
    Class(Class&&) noexcept = delete; \
    Class& operator=(Class&&) noexcept = delete;

// ============================================================================
// Комбинированные макросы
// ============================================================================

#define AURORA_NONCOPYABLE(Class) \
    AURORA_DISABLE_COPY(Class)

#define AURORA_MOVABLE(Class) \
    AURORA_DEFAULT_COPY(Class) \
    AURORA_DEFAULT_MOVE(Class)

#define AURORA_UNIQUE(Class) \
    AURORA_DISABLE_COPY(Class) \
    AURORA_DEFAULT_MOVE(Class)
