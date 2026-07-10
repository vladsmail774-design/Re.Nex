// ============================================================================
// AuroraConstants.h - Глобальные константы проекта AuroraSynth
// ============================================================================
// 
// Этот файл содержит глобальные константы, используемые во всём проекте.
// Включает константы для аудио обработки, MIDI, GUI и системные параметры.
//
// @file AuroraConstants.h
// @module Core
// @version 1.0.0
// ============================================================================

#pragma once

#include "AuroraTypes.h"
#include <cmath>

namespace aurora::constants {

// ============================================================================
// Версия продукта
// ============================================================================

constexpr int VERSION_MAJOR = 1;
constexpr int VERSION_MINOR = 0;
constexpr int VERSION_PATCH = 0;
constexpr const char* VERSION_STRING = "1.0.0";
constexpr const char* PRODUCT_NAME = "AuroraSynth";
constexpr const char* COMPANY_NAME = "Aurora Audio Technologies";
constexpr const char* PLUGIN_NAME = "AuroraSynth";

// ============================================================================
// VST3 Идентификаторы
// ============================================================================

// Уникальный ID плагина (должен быть сгенерирован и заменён на реальный)
// Формат: XXXXXXXX-XXXX-XXXX-XXXX-XXXXXXXXXXXX
constexpr const char* VST3_PLUGIN_ID = "{A8B9C7D6-E5F4-3210-9876-543210FEDCBA}";

// Категории VST3
constexpr const char* VST3_CATEGORIES = "Instrument;Sampler;Synthesizer;FM Synthesis;Granular";

// ============================================================================
// Аудио Константы
// ============================================================================

/**
 * @brief Стандартный размер буфера для обработки
 */
constexpr BufferSize DEFAULT_BUFFER_SIZE = 512;

/**
 * @brief Размер буфера для oversampling x2
 */
constexpr BufferSize OVERSAMPLE_2X_FACTOR = 2;

/**
 * @brief Размер буфера для oversampling x4
 */
constexpr BufferSize OVERSAMPLE_4X_FACTOR = 4;

/**
 * @brief Размер буфера для oversampling x8
 */
constexpr BufferSize OVERSAMPLE_8X_FACTOR = 8;

/**
 * @brief Максимальное время envelope (в секундах)
 */
constexpr TimeSeconds MAX_ENVELOPE_TIME = 60.0;

/**
 * @brief Минимальное время envelope (в миллисекундах)
 */
constexpr TimeMilliseconds MIN_ENVELOPE_TIME = 1.0f;

/**
 * @brief Время затухания по умолчанию (release)
 */
constexpr TimeMilliseconds DEFAULT_RELEASE_TIME = 100.0f;

/**
 * @brief Частота дискретизации по умолчанию
 */
constexpr SampleRate DEFAULT_SAMPLE_RATE = 48000.0;

/**
 * @brief Порог тишины для voice termination
 */
constexpr Sample SILENCE_THRESHOLD = 1e-8;

/**
 * @brief Количество сэмплов для fade in/out при voice stealing
 */
constexpr BufferSize VOICE_STEAL_FADE_SAMPLES = 64;

/**
 * @brief Максимальное время задержки (delay) в миллисекундах
 */
constexpr TimeMilliseconds MAX_DELAY_TIME_MS = 5000.0f;

/**
 * @brief Минимальное время задержки в миллисекундах
 */
constexpr TimeMilliseconds MIN_DELAY_TIME_MS = 0.1f;

// ============================================================================
// MIDI Константы
// ============================================================================

/**
 * @brief MIDI канал по умолчанию (0-based)
 */
constexpr uint8 DEFAULT_MIDI_CHANNEL = 0;

/**
 * @brief Количество MIDI каналов
 */
constexpr uint8 MIDI_CHANNEL_COUNT = 16;

/**
 * @brief Значение для всех каналов (omni)
 */
constexpr uint8 MIDI_OMNI_CHANNEL = 0xFF;

/**
 * @brief Standard tuning reference frequency (A4)
 */
constexpr Frequency A4_FREQUENCY = 440.0f;

/**
 * @brief Количество центов в полутонах
 */
constexpr Cents CENTS_PER_SEMITONE = 100.0f;

/**
 * @brief Количество центов в октаве
 */
constexpr Cents CENTS_PER_OCTAVE = 1200.0f;

/**
 * @brief Default velocity для превью
 */
constexpr MidiVelocity DEFAULT_PREVIEW_VELOCITY = 100;

/**
 * @brief Minimum velocity для trigger note on
 */
constexpr MidiVelocity VELOCITY_THRESHOLD = 1;

// ============================================================================
// Sampler Константы
// ============================================================================

/**
 * @brief Максимальное количество групп на инструмент
 */
constexpr uint16 MAX_GROUPS_PER_INSTRUMENT = 256;

/**
 * @brief Максимальное количество round robin вариаций
 */
constexpr uint8 MAX_ROUND_ROBIN_VARIATIONS = 32;

/**
 * @brief Максимальное количество velocity слоев
 */
constexpr uint8 MAX_VELOCITY_LAYERS = 16;

/**
 * @brief Размер preload буфера для streaming (в байтах)
 */
constexpr size_t PRELOAD_BUFFER_SIZE = 65536;  // 64 KB

/**
 * @brief Размер read-ahead буфера (в байтах)
 */
constexpr size_t READ_AHEAD_BUFFER_SIZE = 262144;  // 256 KB

/**
 * @brief Максимальное время loop crossfade (в миллисекундах)
 */
constexpr TimeMilliseconds MAX_LOOP_CROSSFADE_MS = 100.0f;

/**
 * @brief Минимальная длина loop (в сэмплах)
 */
constexpr BufferSize MIN_LOOP_LENGTH = 256;

/**
 * @brief По умолчанию root note для семплов
 */
constexpr MidiNote DEFAULT_ROOT_NOTE = MIDI_C4;

/**
 * @brief По умолчанию ключ переключения (key switch) отключен
 */
constexpr MidiNote NO_KEY_SWITCH = 0xFF;

// ============================================================================
// DSP Константы
// ============================================================================

/**
 * @brief Порядок FIR фильтра по умолчанию для ресемплинга
 */
constexpr int DEFAULT_RESAMPLER_FILTER_ORDER = 64;

/**
 * @brief Максимальный порядок FIR фильтра
 */
constexpr int MAX_RESAMPLER_FILTER_ORDER = 512;

/**
 * @brief Parameter для Kaiser-Bessel окна (beta)
 */
constexpr float64 KAISER_BETA_DEFAULT = 8.0;

/**
 * @brief Минимальная частота cutoff для фильтров
 */
constexpr Frequency MIN_FILTER_CUTOFF = 20.0f;

/**
 * @brief Максимальная частота cutoff для фильтров
 */
constexpr Frequency MAX_FILTER_CUTOFF = 20000.0f;

/**
 * @brief Q фактор по умолчанию
 */
constexpr float32 DEFAULT_FILTER_Q = 0.707f;  // Butterworth

/**
 * @brief Минимальный Q фактор
 */
constexpr float32 MIN_FILTER_Q = 0.1f;

/**
 * @brief Максимальный Q фактор
 */
constexpr float32 MAX_FILTER_Q = 50.0f;

/**
 * @brief По умолчанию тип фильтра (low pass)
 */
enum class FilterType : uint8 {
    LowPass,
    HighPass,
    BandPass,
    Notch,
    AllPass,
    Peak,
    LowShelf,
    HighShelf
};

constexpr FilterType DEFAULT_FILTER_TYPE = FilterType::LowPass;

// ============================================================================
// LFO Константы
// ============================================================================

/**
 * @brief Минимальная частота LFO
 */
constexpr Frequency MIN_LFO_FREQUENCY = 0.01f;

/**
 * @brief Максимальная частота LFO
 */
constexpr Frequency MAX_LFO_FREQUENCY = 1000.0f;

/**
 * @brief Частота LFO по умолчанию
 */
constexpr Frequency DEFAULT_LFO_FREQUENCY = 1.0f;

/**
 * @brief Типы LFO волн
 */
enum class LFWaveform : uint8 {
    Sine,
    Triangle,
    Sawtooth,
    Square,
    Random,
    SampleAndHold,
    User
};

constexpr LFWaveform DEFAULT_LFO_WAVEFORM = LFWaveform::Sine;

/**
 * @brief Синхронизация LFO с темпом
 */
enum class LFOSync : uint8 {
    Free,
    Quarter,
    Eighth,
    Sixteenth,
    ThirtySecond,
    Whole,
    Half,
    DottedQuarter,
    DottedEighth,
    TripletQuarter,
    TripletEighth
};

constexpr LFOSync DEFAULT_LFO_SYNC = LFOSync::Free;

// ============================================================================
// Envelope Константы
// ============================================================================

/**
 * @brief Минимальное время attack
 */
constexpr TimeMilliseconds MIN_ATTACK_TIME = 1.0f;

/**
 * @brief Максимальное время attack
 */
constexpr TimeMilliseconds MAX_ATTACK_TIME = 10000.0f;

/**
 * @brief Время attack по умолчанию
 */
constexpr TimeMilliseconds DEFAULT_ATTACK_TIME = 10.0f;

/**
 * @brief Минимальное время decay
 */
constexpr TimeMilliseconds MIN_DECAY_TIME = 1.0f;

/**
 * @brief Максимальное время decay
 */
constexpr TimeMilliseconds MAX_DECAY_TIME = 10000.0f;

/**
 * @brief Время decay по умолчанию
 */
constexpr TimeMilliseconds DEFAULT_DECAY_TIME = 100.0f;

/**
 * @brief Уровень sustain по умолчанию (0-1)
 */
constexpr Gain DEFAULT_SUSTAIN_LEVEL = 0.7f;

/**
 * @brief Минимальное время release
 */
constexpr TimeMilliseconds MIN_RELEASE_TIME = 1.0f;

/**
 * @brief Максимальное время release
 */
constexpr TimeMilliseconds MAX_RELEASE_TIME = 10000.0f;

// ============================================================================
// Effects Константы
// ============================================================================

/**
 * @brief Максимальное количество слотов эффектов
 */
constexpr uint8 MAX_EFFECT_SLOTS = 8;

/**
 * @brief Максимальное количество insert эффектов
 */
constexpr uint8 MAX_INSERT_EFFECTS = 6;

/**
 * @brief Максимальное количество send эффектов
 */
constexpr uint8 MAX_SEND_EFFECTS = 4;

/**
 * @brief Default dry/wet mix
 */
constexpr Gain DEFAULT_DRY_WET_MIX = 0.5f;

/**
 * @brief Минимальное время reverb decay
 */
constexpr TimeMilliseconds MIN_REVERB_DECAY = 100.0f;

/**
 * @brief Максимальное время reverb decay
 */
constexpr TimeMilliseconds MAX_REVERB_DECAY = 30000.0f;  // 30 seconds

/**
 * @brief Reverb decay по умолчанию
 */
constexpr TimeMilliseconds DEFAULT_REVERB_DECAY = 1500.0f;

/**
 * @brief Room size по умолчанию (0-1)
 */
constexpr float32 DEFAULT_ROOM_SIZE = 0.5f;

/**
 * @brief Threshold компрессора по умолчанию (dB)
 */
constexpr GainDB DEFAULT_COMPRESSOR_THRESHOLD = -20.0f;

/**
 * @brief Ratio компрессора по умолчанию
 */
constexpr float32 DEFAULT_COMPRESSOR_RATIO = 4.0f;

/**
 * @brief Attack компрессора по умолчанию (ms)
 */
constexpr TimeMilliseconds DEFAULT_COMPRESSOR_ATTACK = 10.0f;

/**
 * @brief Release компрессора по умолчанию (ms)
 */
constexpr TimeMilliseconds DEFAULT_COMPRESSOR_RELEASE = 100.0f;

/**
 * @brief Knee компрессора по умолчанию (dB)
 */
constexpr GainDB DEFAULT_COMPRESSOR_KNEE = 6.0f;

/**
 * @brief Makeup gain по умолчанию (dB)
 */
constexpr GainDB DEFAULT_MAKEUP_GAIN = 0.0f;

// ============================================================================
// Modulation Matrix Константы
// ============================================================================

/**
 * @brief Максимальное количество источников модуляции
 */
constexpr uint8 MAX_MOD_SOURCES = 32;

/**
 * @brief Максимальное количество назначений модуляции
 */
constexpr uint8 MAX_MOD_DESTINATIONS = 64;

/**
 * @brief Максимальное количество маршрутов модуляции
 */
constexpr uint8 MAX_MOD_ROUTES = 128;

/**
 * @brief Минимальная глубина модуляции
 */
constexpr float32 MIN_MOD_DEPTH = -1.0f;

/**
 * @brief Максимальная глубина модуляции
 */
constexpr float32 MAX_MOD_DEPTH = 1.0f;

/**
 * @brief Глубина модуляции по умолчанию
 */
constexpr float32 DEFAULT_MOD_DEPTH = 0.0f;

// ============================================================================
// Arpeggiator Константы
// ============================================================================

/**
 * @brief Максимальное количество октав арпеджиатора
 */
constexpr uint8 MAX_ARP_OCTAVES = 4;

/**
 * @brief Количество октав по умолчанию
 */
constexpr uint8 DEFAULT_ARP_OCTAVES = 2;

/**
 * @brief Режимы арпеджиатора
 */
enum class ArpMode : uint8 {
    Up,
    Down,
    UpDown,
    DownUp,
    Random,
    Chord,
    Manual
};

constexpr ArpMode DEFAULT_ARP_MODE = ArpMode::Up;

/**
 * @brief Разрешение арпеджиатора (в долях)
 */
enum class ArpResolution : uint8 {
    Sixteenth = 0,
    SixteenthTriplet,
    ThirtySecond,
    Eighth,
    EighthTriplet,
    Quarter,
    QuarterTriplet,
    Half,
    Whole
};

constexpr ArpResolution DEFAULT_ARP_RESOLUTION = ArpResolution::Sixteenth;

// ============================================================================
// Step Sequencer Константы
// ============================================================================

/**
 * @brief Максимальное количество шагов
 */
constexpr uint8 MAX_STEP_SEQUENCE_LENGTH = 64;

/**
 * @brief Количество шагов по умолчанию
 */
constexpr uint8 DEFAULT_STEP_SEQUENCE_LENGTH = 16;

/**
 * @brief Минимальная длина гейта (в процентах)
 */
constexpr float32 MIN_GATE_LENGTH = 0.01f;

/**
 * @brief Максимальная длина гейта (в процентах)
 */
constexpr float32 MAX_GATE_LENGTH = 1.0f;

/**
 * @brief Длина гейта по умолчанию
 */
constexpr float32 DEFAULT_GATE_LENGTH = 0.75f;

// ============================================================================
// Macro Контролы
// ============================================================================

/**
 * @brief Максимальное количество макросов
 */
constexpr uint8 MAX_MACRO_CONTROLS = 8;

/**
 * @brief Минимальное значение макроса
 */
constexpr float32 MIN_MACRO_VALUE = 0.0f;

/**
 * @brief Максимальное значение макроса
 */
constexpr float32 MAX_MACRO_VALUE = 1.0f;

// ============================================================================
// GUI Константы
// ============================================================================

/**
 * @brief Минимальная ширина окна плагина
 */
constexpr int MIN_WINDOW_WIDTH = 1024;

/**
 * @brief Минимальная высота окна плагина
 */
constexpr int MIN_WINDOW_HEIGHT = 768;

/**
 * @brief Ширина окна по умолчанию
 */
constexpr int DEFAULT_WINDOW_WIDTH = 1280;

/**
 * @brief Высота окна по умолчанию
 */
constexpr int DEFAULT_WINDOW_HEIGHT = 900;

/**
 * @brief DPI масштаб по умолчанию
 */
constexpr float32 DEFAULT_DPI_SCALE = 1.0f;

/**
 * @brief Минимальный DPI масштаб
 */
constexpr float32 MIN_DPI_SCALE = 0.5f;

/**
 * @brief Максимальный DPI масштаб
 */
constexpr float32 MAX_DPI_SCALE = 2.0f;

/**
 * @brief Размер шрифта по умолчанию
 */
constexpr float32 DEFAULT_FONT_SIZE = 14.0f;

/**
 * @brief Размер шрифта для заголовков
 */
constexpr float32 HEADING_FONT_SIZE = 18.0f;

/**
 * @brief Размер шрифта для маленьких элементов
 */
constexpr float32 SMALL_FONT_SIZE = 10.0f;

/**
 * @brief Длительность анимации по умолчанию (ms)
 */
constexpr TimeMilliseconds DEFAULT_ANIMATION_DURATION = 150.0f;

/**
 * @brief Частота обновления GUI (Hz)
 */
constexpr uint32 GUI_REFRESH_RATE = 60;

// ============================================================================
// Database Константы
// ============================================================================

/**
 * @brief Имя файла базы данных
 */
constexpr const char* DATABASE_FILENAME = "aurora_samples.db";

/**
 * @brief Версия схемы базы данных
 */
constexpr int DATABASE_SCHEMA_VERSION = 1;

/**
 * @brief Максимальная длина пути
 */
constexpr size_t MAX_PATH_LENGTH = 4096;

/**
 * @brief Максимальная длина имени файла
 */
constexpr size_t MAX_FILENAME_LENGTH = 256;

/**
 * @brief Максимальная длина тега
 */
constexpr size_t MAX_TAG_LENGTH = 64;

/**
 * @brief Количество тегов максимум на сэмпл
 */
constexpr uint8 MAX_TAGS_PER_SAMPLE = 20;

/**
 * @brief Интервал авто-сохранения (секунды)
 */
constexpr uint32 AUTO_SAVE_INTERVAL_SECONDS = 300;  // 5 minutes

// ============================================================================
// Preset Константы
// ============================================================================

/**
 * @brief Максимальное количество пресетов в банке
 */
constexpr uint16 MAX_PRESETS_PER_BANK = 128;

/**
 * @brief Максимальное количество банков
 */
constexpr uint16 MAX_BANKS = 16;

/**
 * @brief Расширение файла пресета
 */
constexpr const char* PRESET_FILE_EXTENSION = ".aurorapreset";

/**
 * @brief Расширение файла банка
 */
constexpr const char* BANK_FILE_EXTENSION = ".aurorabank";

/**
 * @brief Версия формата пресета
 */
constexpr int PRESET_FORMAT_VERSION = 1;

// ============================================================================
// Logging Константы
// ============================================================================

/**
 * @brief Уровни логирования
 */
enum class LogLevel : uint8 {
    Trace = 0,
    Debug = 1,
    Info = 2,
    Warning = 3,
    Error = 4,
    Fatal = 5
};

constexpr LogLevel DEFAULT_LOG_LEVEL = LogLevel::Info;

/**
 * @brief Максимальный размер лого файла (MB)
 */
constexpr size_t MAX_LOG_FILE_SIZE_MB = 10;

/**
 * @brief Количество файлов лога для ротации
 */
constexpr uint8 LOG_FILE_ROTATION_COUNT = 5;

/**
 * @brief Имя файла лога
 */
constexpr const char* LOG_FILENAME = "aurorasynth.log";

// ============================================================================
// Performance & Benchmarking Константы
// ============================================================================

/**
 * @brief Интервал обновления CPU метрики (ms)
 */
constexpr TimeMilliseconds CPU_METER_UPDATE_INTERVAL = 100.0f;

/**
 * @brief Порог предупреждения о высокой CPU нагрузке (%)
 */
constexpr float32 CPU_WARNING_THRESHOLD = 70.0f;

/**
 * @brief Порог критической CPU нагрузки (%)
 */
constexpr float32 CPU_CRITICAL_THRESHOLD = 90.0f;

/**
 * @brief Максимальное время обработки блока (us)
 */
constexpr uint32 MAX_BLOCK_PROCESSING_TIME_US = 5000;  // 5ms @ 48kHz

// ============================================================================
// Memory Management Константы
// ============================================================================

/**
 * @brief Размер страницы памяти
 */
constexpr size_t MEMORY_PAGE_SIZE = 4096;

/**
 * @brief Размер пула для небольших аллокаций
 */
constexpr size_t SMALL_ALLOC_POOL_SIZE = 1024;

/**
 * @brief Порог для больших аллокаций (байты)
 */
constexpr size_t LARGE_ALLOC_THRESHOLD = 65536;

/**
 * @brief Количество пулов голосов для предварительного выделения
 */
constexpr VoiceCount VOICE_POOL_SIZE = MAX_VOICES;

// ============================================================================
// Thread Priority Константы
// ============================================================================

/**
 * @brief Приоритет audio потока (высокий)
 */
constexpr int AUDIO_THREAD_PRIORITY = 90;  // Windows: THREAD_PRIORITY_HIGHEST

/**
 * @brief Приоритет потока загрузки (нормальный)
 */
constexpr int LOADER_THREAD_PRIORITY = 50;  // Windows: THREAD_PRIORITY_NORMAL

/**
 * @brief Приоритет потока индексации (низкий)
 */
constexpr int INDEXER_THREAD_PRIORITY = 10;  // Windows: THREAD_PRIORITY_BELOW_NORMAL

// ============================================================================
// Crash Recovery Константы
// ============================================================================

/**
 * @brief Интервал автосохранения состояния (секунды)
 */
constexpr uint32 STATE_AUTO_SAVE_INTERVAL = 60;  // 1 minute

/**
 * @brief Максимальное количество состояний для восстановления
 */
constexpr uint8 MAX_RECOVERY_STATES = 10;

/**
 * @brief Имя файла состояния для восстановления
 */
constexpr const char* RECOVERY_STATE_FILENAME = "recovery_state.dat";

} // namespace aurora::constants
