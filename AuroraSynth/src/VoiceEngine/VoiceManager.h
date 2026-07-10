// ============================================================================
// AuroraSynth Voice Engine - Профессиональный менеджер голосов
// ============================================================================
// Модуль управления жизненным циклом голосов, аллокацией и пулами
// Поддерживает: Round Robin, Oldest Note Off, Priority-based аллокацию
// Полностью потокобезопасен, оптимизирован для AVX2
// ============================================================================

#pragma once

#include "Core/AuroraTypes.h"
#include "Core/AuroraConstants.h"
#include "DSP/SIMDHelpers.h"
#include <JuceHeader.h>
#include <atomic>
#include <memory>
#include <vector>
#include <array>
#include <algorithm>
#include <bitset>

namespace Aurora::VoiceEngine
{

using namespace Aurora::Core;
using namespace Aurora::DSP;

// ============================================================================
// ADSR Envelope - Высококачественный конверт с SIMD оптимизацией
// ============================================================================

/**
 * @brief Профессиональный ADSR конверт с поддержкой AHDSR
 * 
 * Особенности:
 * - 64-bit внутренняя обработка
 * - SIMD оптимизация для пакетной обработки
 * - Плавные переходы между стадиями
 * - Поддержка hold стадии
 * - Линейная и экспоненциальная кривые
 * - Мгновенная перестройка параметров без щелчков
 */
class alignas(32) ADSREnvelope
{
public:
    /** Стадии конверта */
    enum class Stage : uint8_t
    {
        Idle,      ///< Конверт не активен
        Attack,    ///< Стадия атаки
        Hold,      ///< Стадия удержания (опционально)
        Decay,     ///< Стадия спада
        Sustain,   ///< Стадия сустейна (бесконечная пока нажата клавиша)
        Release,   ///< Стадия затухания
        Finished   ///< Конверт завершен
    };

    /** Тип кривой */
    enum class CurveType : uint8_t
    {
        Linear,     ///< Линейная кривая
        Exponential ///< Экспоненциальная кривая (более естественная)
    };

    /** Параметры ADSR */
    struct Parameters
    {
        float attackTime{0.01f};      ///< Время атаки (секунды)
        float holdTime{0.0f};         ///< Время удержания (секунды)
        float decayTime{0.1f};        ///< Время спада (секунды)
        float sustainLevel{0.7f};     ///< Уровень сустейна (0.0-1.0)
        float releaseTime{0.3f};      ///< Время затухания (секунды)
        CurveType curveType{CurveType::Exponential};
        
        // Валидация параметров
        bool isValid() const noexcept
        {
            return attackTime >= 0.0f && holdTime >= 0.0f && 
                   decayTime >= 0.0f && sustainLevel >= 0.0f && sustainLevel <= 1.0f &&
                   releaseTime > 0.0f;
        }
    };

    ADSREnvelope() noexcept;
    ~ADTREnvelope() noexcept = default;

    /** Инициализация конверта */
    void initialize(float sampleRate) noexcept;
    
    /** Запуск конверта (Note On) */
    void startNote() noexcept;
    
    /** Запуск стадии释放 (Note Off) */
    void stopNote() noexcept;
    
    /** Сброс конверта в начальное состояние */
    void reset() noexcept;
    
    /** Обработка одного семпла */
    float processSample() noexcept;
    
    /** Пакетная обработка SIMD (AVX2) - 8 семплов за такт */
    void processBlock(float* output, int numSamples) noexcept;
    
    /** Проверка активности конверта */
    bool isActive() const noexcept { return stage_ != Stage::Finished && stage_ != Stage::Idle; }
    
    /** Получение текущей стадии */
    Stage getCurrentStage() const noexcept { return stage_; }
    
    /** Установка параметров с плавным переходом */
    void setParameters(const Parameters& params) noexcept;
    
    /** Мгновенная установка параметров */
    void setParametersImmediate(const Parameters& params) noexcept;
    
    /** Получение текущего значения (0.0-1.0) */
    float getCurrentValue() const noexcept { return currentValue_; }

private:
    /** Вычисление коэффициента для экспоненциальной кривой */
    float calculateExpCoefficient(float timeSeconds) const noexcept;
    
    /** Вычисление следующего значения */
    float computeNextValue() noexcept;

    Parameters params_;
    Parameters targetParams_;  ///< Для плавного перехода параметров
    
    Stage stage_{Stage::Idle};
    Stage nextStage_{Stage::Idle};
    
    float currentValue_{0.0f};
    float sampleRate_{44100.0f};
    float samplesPerSecond_{44100.0f};
    
    // Коэффициенты для каждой стадии
    float attackCoeff_{0.0f};
    float decayCoeff_{0.0f};
    float releaseCoeff_{0.0f};
    float holdCounter_{0.0f};
    float holdSamples_{0.0f};
    
    // Для плавного изменения параметров
    float paramSmoothCoeff_{0.001f};
    bool paramsChanging_{false};
    
    // Выровненная память для SIMD
    alignas(32) float simdBuffer_[8];
};

// ============================================================================
// Voice State - Состояние голоса
// ============================================================================

/**
 * @brief Состояние отдельного голоса
 * 
 * Содержит всю информацию о голосе: нота, velocity, конверты, 
 * указатели на семплы, состояние воспроизведения
 */
struct alignas(64) VoiceState
{
    /** Статус голоса */
    enum class Status : uint8_t
    {
        Free,       ///< Голос свободен, может быть назначен
        Active,     ///< Голос активен (воспроизводится)
        Released,   ///< Голос в стадии release
        Stolen      ///< Голос был украден (для статистики)
    };

    /** Приоритет голоса */
    enum class Priority : uint8_t
    {
        Low,    ///< Низкий приоритет (старые ноты)
        Medium, ///< Средний приоритет
        High    ///< Высокий приоритет (новые ноты, акценты)
    };

    // Основная информация
    uint32_t voiceId{0};              ///< Уникальный ID голоса
    Status status{Status::Free};      ///< Текущий статус
    Priority priority{Priority::Medium};
    
    // Нотная информация
    uint8_t midiNote{60};             ///< MIDI нота (0-127)
    float noteFrequency{440.0f};      ///< Частота ноты в Гц
    uint8_t velocity{127};            ///< Velocity (0-127)
    float normalizedVelocity{1.0f};   ///< Нормализованный velocity (0.0-1.0)
    
    // Временные метки
    uint64_t noteOnTime{0};           ///< Время нажатия (в семплах от начала)
    uint64_t noteOffTime{0};          ///< Время отпускания
    uint64_t age{0};                  ///< Возраст голоса (для LRU аллокации)
    
    // Позиция воспроизведения
    double samplePosition{0.0};       ///< Позиция в семпле (с дробной частью для интерполяции)
    float playbackRate{1.0f};         ///< Скорость воспроизведения (питч)
    float gain{1.0f};                 ///< Текущее усиление голоса
    float pan{0.5f};                  ///< Панорама (0.0=L, 0.5=C, 1.0=R)
    
    // Конверты
    ADSREnvelope amplitudeEnvelope;   ///< Конверт амплитуды
    ADSREnvelope filterEnvelope;      ///< Конверт фильтра
    ADSREnvelope pitchEnvelope;       ///< Конверт питча
    
    // Флаги
    bool isLooping{false};            ///< Зациклено ли воспроизведение
    bool isReleaseSample{false};      ///< Это release семпл
    bool keySwitchActive{false};      ///< Активен ли key switch
    bool roundRobinCycle{false};      ///< Участие в round robin
    
    // Выравнивание для кэш-линий
    char cachePad_[24];               ///< Дополнение до 64 байт для выравнивания
};

// ============================================================================
// Voice Pool - Пул голосов
// ============================================================================

/**
 * @brief Менеджер пула голосов с эффективной аллокацией
 * 
 * Особенности:
 * - Предварительное выделение всех голосов (без аллокаций во время игры)
 * - Быстрый поиск свободных голосов через bitset
 * - Поддержка разных стратегий аллокации
 * - Потокобезопасность через lock-free структуры
 */
class VoicePool
{
public:
    /** Стратегия аллокации голосов */
    enum class AllocationStrategy : uint8_t
    {
        FirstAvailable,   ///< Первый свободный
        LowestVoice,      ///< Самый низкий по номеру
        RoundRobin,       ///< По кругу (для равномерного износа)
        Random            ///< Случайный выбор
    };

    /** Стратегия кражи голосов (voice stealing) */
    enum class StealStrategy : uint8_t
    {
        OldestNoteOff,    ///< Украсть самый старый с отпущенной нотой
        OldestNoteOn,     ///< Украсть самую старую ноту
        LowestVelocity,   ///< Украсть с наименьшим velocity
        Random            ///< Случайный голос
    };

    explicit VoicePool(size_t maxVoices = kDefaultMaxVoices);
    ~VoicePool() = default;

    /** Инициализация пула */
    void initialize(float sampleRate) noexcept;
    
    /** Получение свободного голоса */
    VoiceState* allocateVoice(uint8_t midiNote, uint8_t velocity) noexcept;
    
    /** Освобождение голоса */
    void releaseVoice(uint32_t voiceId) noexcept;
    
    /** Освобождение всех голосов */
    void releaseAllVoices() noexcept;
    
    /** Освобождение голосов для конкретной ноты */
    void releaseNotesFor(uint8_t midiNote) noexcept;
    
    /** Получение голоса по ID */
    VoiceState* getVoice(uint32_t voiceId) noexcept;
    const VoiceState* getVoice(uint32_t voiceId) const noexcept;
    
    /** Получение всех активных голосов */
    std::vector<VoiceState*> getActiveVoices() noexcept;
    std::vector<const VoiceState*> getActiveVoices() const noexcept;
    
    /** Получение количества активных голосов */
    size_t getActiveVoiceCount() const noexcept { return activeVoiceCount_.load(std::memory_order_relaxed); }
    
    /** Получение максимального количества голосов */
    size_t getMaxVoices() const noexcept { return voices_.size(); }
    
    /** Установка стратегии аллокации */
    void setAllocationStrategy(AllocationStrategy strategy) noexcept { allocationStrategy_ = strategy; }
    
    /** Установка стратегии кражи */
    void setStealStrategy(StealStrategy strategy) noexcept { stealStrategy_ = strategy; }
    
    /** Проверка доступности голосов */
    bool hasAvailableVoices() const noexcept { return activeVoiceCount_.load() < voices_.size(); }
    
    /** Получение статистики */
    size_t getTotalAllocations() const noexcept { return totalAllocations_.load(); }
    size_t getTotalSteals() const noexcept { return totalSteals_.load(); }
    
    /** Сброс статистики */
    void resetStatistics() noexcept;

private:
    /** Поиск голоса для кражи */
    int32_t findVoiceToSteal() noexcept;
    
    /** Обновление счетчика возраста */
    void updateAgeCounter() noexcept { globalAgeCounter_++; }

    std::vector<VoiceState> voices_;
    std::bitset<kDefaultMaxVoices> freeVoices_;  ///< Битовая маска свободных голосов
    
    AllocationStrategy allocationStrategy_{AllocationStrategy::FirstAvailable};
    StealStrategy stealStrategy_{StealStrategy::OldestNoteOff};
    
    std::atomic<size_t> activeVoiceCount_{0};
    std::atomic<size_t> totalAllocations_{0};
    std::atomic<size_t> totalSteals_{0};
    
    size_t nextRoundRobinIndex_{0};
    uint64_t globalAgeCounter_{0};
    
    mutable juce::SpinLock poolLock_;  ///< Lock-free спинлок для потокобезопасности
};

// ============================================================================
// VoiceManager - Главный менеджер голосов
// ============================================================================

/**
 * @brief Центральный менеджер всех голосов синтезатора
 * 
 * Координирует:
 * - Аллокацию голосов из пула
 * - Обработку MIDI событий
 * - Рендеринг аудио блоков
 * - Modulation матрицу
 * - Эффекты на уровне голоса
 */
class VoiceManager
{
public:
    /** Конфигурация менеджера */
    struct Config
    {
        size_t maxVoices{kDefaultMaxVoices};
        VoicePool::AllocationStrategy allocStrategy{VoicePool::AllocationStrategy::FirstAvailable};
        VoicePool::StealStrategy stealStrategy{VoicePool::StealStrategy::OldestNoteOff};
        bool enableRoundRobin{true};
        bool enableRandomGroups{true};
        size_t roundRobinGroups{4};
        float sampleRate{44100.0f};
    };

    /** Статистика менеджера */
    struct Statistics
    {
        size_t activeVoices{0};
        size_t maxPolyphonyReached{0};
        size_t voicesStolen{0};
        size_t notesPlayed{0};
        size_t voiceAllocations{0};
        double cpuLoadPercent{0.0};
        uint64_t totalSamplesProcessed{0};
    };

    explicit VoiceManager(const Config& config = Config());
    ~VoiceManager() = default;

    /** Инициализация менеджера */
    Result initialize() noexcept;
    
    /** Обработка MIDI Note On */
    void handleNoteOn(uint8_t midiNote, uint8_t velocity, uint64_t timestamp) noexcept;
    
    /** Обработка MIDI Note Off */
    void handleNoteOff(uint8_t midiNote, uint8_t velocity, uint64_t timestamp) noexcept;
    
    /** Обработка MIDI All Notes Off */
    void handleAllNotesOff() noexcept;
    
    /** Обработка MIDI All Sound Off */
    void handleAllSoundOff() noexcept;
    
    /** Рендеринг аудио блока */
    void renderBlock(juce::AudioBuffer<float>& buffer, int numSamples) noexcept;
    
    /** Получение статистики */
    Statistics getStatistics() const noexcept;
    
    /** Сброс статистики */
    void resetStatistics() noexcept;
    
    /** Получение конфигурации */
    const Config& getConfig() const noexcept { return config_; }
    
    /** Обновление конфигурации */
    void updateConfig(const Config& newConfig) noexcept;
    
    /** Получение доступа к пулу голосов */
    VoicePool& getVoicePool() noexcept { return voicePool_; }
    const VoicePool& getVoicePool() const noexcept { return voicePool_; }
    
    /** Проверка готовности */
    bool isInitialized() const noexcept { return initialized_; }
    
    /** Получение текущей частоты дискретизации */
    float getSampleRate() const noexcept { return config_.sampleRate; }

private:
    /** Внутренняя аллокация голоса */
    VoiceState* allocateVoiceInternal(uint8_t midiNote, uint8_t velocity) noexcept;
    
    /** Вычисление частоты ноты */
    static float calculateNoteFrequency(uint8_t midiNote) noexcept;
    
    /** Обновление состояния голосов */
    void updateVoiceStates() noexcept;

    Config config_;
    VoicePool voicePool_;
    
    Statistics stats_;
    
    std::atomic<bool> initialized_{false};
    std::atomic<uint64_t> totalSamplesRendered_{0};
    
    // Для отслеживания активных нот
    std::array<bool, 128> activeNotes_;
    std::array<uint8_t, 128> lastVelocities_;
    
    mutable juce::SpinLock managerLock_;
};

} // namespace Aurora::VoiceEngine
