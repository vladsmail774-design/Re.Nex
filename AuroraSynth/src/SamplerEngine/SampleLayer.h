// ============================================================================
// AuroraSynth Sampler Engine - Сэмпл слой и управление воспроизведением
// ============================================================================
// Модуль для работы с аудиосемплами: velocity layers, loop, crossfade,
// pitch shift, time stretch. Полностью интегрирован с Voice Engine.
// Оптимизирован для AVX2 и минимизации aliasing
// ============================================================================

#pragma once

#include "Core/AuroraTypes.h"
#include "Core/AuroraConstants.h"
#include "DSP/Interpolation.h"
#include "DSP/Resampler.h"
#include "VoiceEngine/VoiceManager.h"
#include <JuceHeader.h>
#include <memory>
#include <vector>
#include <atomic>
#include <string>

namespace Aurora::SamplerEngine
{

using namespace Aurora::Core;
using namespace Aurora::DSP;
using namespace Aurora::VoiceEngine;

// ============================================================================
// AudioSample - Представление загруженного семпла в памяти
// ============================================================================

/**
 * @brief Класс представления аудиосемпла
 * 
 * Хранит семпл в памяти с метаданными:
 * - Аудиоданные (моно или стерео)
 * - Информация о loop точках
 * - Root note и tune
 * - Metadata (название, теги)
 */
class AudioSample
{
public:
    /** Конструктор */
    AudioSample() = default;
    
    /** Загрузка из файла */
    static Result createFromFile(const juce::File& file);
    
    /** Создание из буфера */
    static std::shared_ptr<AudioSample> createFromBuffer(const juce::AudioBuffer<float>& buffer);
    
    /** Получение названия */
    const std::string& getName() const noexcept { return name_; }
    
    /** Получение пути к файлу */
    const juce::File& getFile() const noexcept { return sourceFile_; }
    
    /** Проверка на валидность */
    bool isValid() const noexcept { return valid_ && data_ != nullptr; }
    
    /** Получение длины в семплах */
    int getLength() const noexcept { return data_ ? data_->getNumSamples() : 0; }
    
    /** Получение длительности в секундах */
    float getDurationSeconds(float sampleRate) const noexcept;
    
    /** Получение количества каналов */
    int getNumChannels() const noexcept { return data_ ? data_->getNumChannels() : 0; }
    
    /** Получение частоты дискретизации */
    double getSampleRate() const noexcept { return sampleRate_; }
    
    /** Установка root note */
    void setRootNote(uint8_t rootNote) noexcept { rootNote_ = rootNote; }
    uint8_t getRootNote() const noexcept { return rootNote_; }
    
    /** Установка tune (в центах) */
    void setTune(float cents) noexcept { tuneCents_ = cents; }
    float getTune() const noexcept { return tuneCents_; }
    
    /** Loop точки */
    void setLoopPoints(int32_t start, int32_t end) noexcept;
    int32_t getLoopStart() const noexcept { return loopStart_; }
    int32_t getLoopEnd() const noexcept { return loopEnd_; }
    bool hasLoop() const noexcept { return loopEnabled_ && loopEnd_ > loopStart_; }
    void setLoopEnabled(bool enabled) noexcept { loopEnabled_ = enabled; }
    
    /** Crossfade длина для loop */
    void setCrossfadeLength(int32_t samples) noexcept { crossfadeLength_ = samples; }
    int32_t getCrossfadeLength() const noexcept { return crossfadeLength_; }
    
    /** Доступ к данным */
    const juce::AudioBuffer<float>* getData() const noexcept { return data_.get(); }
    juce::AudioBuffer<float>* getData() noexcept { return data_.get(); }
    
    /** Получение семпла для канала */
    float getSample(int channel, int position) const noexcept;
    
    /** Release sample флаг */
    void setReleaseSample(bool isRelease) noexcept { isReleaseSample_ = isRelease; }
    bool isReleaseSample() const noexcept { return isReleaseSample_; }

private:
    explicit AudioSample(const std::string& name) : name_(name) {}
    
    std::string name_;
    juce::File sourceFile_;
    std::unique_ptr<juce::AudioBuffer<float>> data_;
    double sampleRate_{44100.0};
    
    uint8_t rootNote_{60};
    float tuneCents_{0.0f};
    
    bool loopEnabled_{false};
    int32_t loopStart_{0};
    int32_t loopEnd_{0};
    int32_t crossfadeLength_{0};
    
    bool isReleaseSample_{false};
    bool valid_{false};
};

// ============================================================================
// SampleLayer - Слой семпла с velocity switching
// ============================================================================

/**
 * @brief Слой воспроизведения семпла
 * 
 * Содержит:
 * - Ссылку на AudioSample
 * - Velocity диапазон
 * - Параметры воспроизведения (gain, pan, tune)
 * - Loop настройки
 */
class SampleLayer
{
public:
    /** Конструктор */
    SampleLayer() = default;
    explicit SampleLayer(std::shared_ptr<AudioSample> sample);
    
    /** Настройка velocity диапазона */
    void setVelocityRange(uint8_t minVel, uint8_t maxVel) noexcept;
    uint8_t getVelocityMin() const noexcept { return velMin_; }
    uint8_t getVelocityMax() const noexcept { return velMax_; }
    
    /** Проверка попадания velocity */
    bool containsVelocity(uint8_t velocity) const noexcept;
    
    /** Установка семпла */
    void setSample(std::shared_ptr<AudioSample> sample) noexcept { sample_ = sample; }
    std::shared_ptr<AudioSample> getSample() const noexcept { return sample_; }
    
    /** Параметры воспроизведения */
    void setRootNote(uint8_t note) noexcept { rootNote_ = note; }
    uint8_t getRootNote() const noexcept { return rootNote_; }
    
    void setTune(float cents) noexcept { tuneCents_ = cents; }
    float getTune() const noexcept { return tuneCents_; }
    
    void setGain(float gain) noexcept { gain_ = gain; }
    float getGain() const noexcept { return gain_; }
    
    void setPan(float pan) noexcept { pan_ = juce::jlimit(0.0f, 1.0f, pan); }
    float getPan() const noexcept { return pan_; }
    
    /** Loop настройки */
    void setLoopEnabled(bool enabled) noexcept { loopEnabled_ = enabled; }
    bool isLoopEnabled() const noexcept { return loopEnabled_; }
    
    void setLoopMode(LoopMode mode) noexcept { loopMode_ = mode; }
    LoopMode getLoopMode() const noexcept { return loopMode_; }
    
    /** Кроссфейд для loop */
    void setCrossfadeLength(int32_t samples) noexcept { crossfadeLength_ = samples; }
    int32_t getCrossfadeLength() const noexcept { return crossfadeLength_; }
    
    /** Start/End точки воспроизведения */
    void setStartOffset(int32_t samples) noexcept { startOffset_ = samples; }
    int32_t getStartOffset() const noexcept { return startOffset_; }
    
    void setEndOffset(int32_t samples) noexcept { endOffset_ = samples; }
    int32_t getEndOffset() const noexcept { return endOffset_; }
    
    /** Reverse playback */
    void setReverse(bool reverse) noexcept { reverse_ = reverse; }
    bool isReverse() const noexcept { return reverse_; }
    
    /** Проверка готовности слоя */
    bool isValid() const noexcept { return sample_ && sample_->isValid(); }
    
    /** Вычисление playback rate для ноты */
    float calculatePlaybackRate(uint8_t midiNote) const noexcept;

private:
    std::shared_ptr<AudioSample> sample_;
    
    // Velocity range
    uint8_t velMin_{0};
    uint8_t velMax_{127};
    
    // Playback parameters
    uint8_t rootNote_{60};
    float tuneCents_{0.0f};
    float gain_{1.0f};
    float pan_{0.5f};
    
    // Loop settings
    bool loopEnabled_{false};
    LoopMode loopMode_{LoopMode::Forward};
    int32_t crossfadeLength_{0};
    
    // Offsets
    int32_t startOffset_{0};
    int32_t endOffset_{0};
    
    // Flags
    bool reverse_{false};
};

// ============================================================================
// LayerPlayer - Воспроизведение одного слоя
// ============================================================================

/**
 * @brief Плеер для воспроизведения слоя
 * 
 * Обрабатывает:
 * - Позиционирование в семпле
 * - Интерполяцию (линейная, кубическая, sinc)
 * - Loop с crossfade
 * - Pitch shift через playback rate
 */
class LayerPlayer
{
public:
    /** Режим интерполяции */
    enum class InterpolationMode : uint8_t
    {
        None,       ///< No interpolation (sample & hold)
        Linear,     ///< Линейная интерполяция
        Cubic,      ///< Кубическая (Hermite)
        Sinc        ///< Sinc (высокое качество)
    };

    /** Состояние плеера */
    enum class State : uint8_t
    {
        Stopped,
        Playing,
        Looping,
        Released,
        Finished
    };

    /** Конфигурация плеера */
    struct Config
    {
        InterpolationMode interpolation{InterpolationMode::Cubic};
        float sampleRate{44100.0f};
        bool useAntiAliasing{true};
    };

    explicit LayerPlayer(const Config& config = Config());
    
    /** Старт воспроизведения */
    void start(const SampleLayer& layer, uint8_t midiNote, uint8_t velocity) noexcept;
    
    /** Стоп / Release */
    void stop() noexcept;
    void release() noexcept;
    
    /** Обработка блока */
    void processBlock(juce::AudioBuffer<float>& output, int numSamples) noexcept;
    
    /** Получение состояния */
    State getState() const noexcept { return state_; }
    bool isActive() const noexcept { return state_ != State::Stopped && state_ != State::Finished; }
    
    /** Текущая позиция */
    double getPosition() const noexcept { return position_; }
    
    /** Проверка завершения */
    bool isFinished() const noexcept { return state_ == State::Finished; }
    
    /** Установка интерполяции */
    void setInterpolationMode(InterpolationMode mode) noexcept { config_.interpolation = mode; }

private:
    /** Чтение семпла с интерполяцией */
    float readInterpolated(int channel, double position) const noexcept;
    
    /** Обработка loop */
    void handleLoop() noexcept;
    
    /** Crossfade для loop */
    float applyCrossfade(float sample, float crossfadePos) const noexcept;
    
    /** Вычисление следующего position */
    void advancePosition(int numSamples) noexcept;

    Config config_;
    State state_{State::Stopped};
    
    // Ссылка на слой
    const SampleLayer* currentLayer_{nullptr};
    
    // Параметры воспроизведения
    uint8_t currentMidiNote_{60};
    uint8_t currentVelocity_{127};
    float playbackRate_{1.0f};
    float velocityGain_{1.0f};
    
    // Позиция
    double position_{0.0};
    int32_t loopStart_{0};
    int32_t loopEnd_{0};
    int32_t sampleLength_{0};
    
    // Для crossfade
    float crossfadeGain_{1.0f};
    int32_t crossfadeLength_{0};
    
    // Интерполятор
    std::unique_ptr<Interpolator> interpolator_;
};

// ============================================================================
// VelocitySwitch - Переключение слоев по velocity
// ============================================================================

/**
 * @brief Менеджер переключения слоев по velocity
 * 
 * Поддерживает:
 * - Непрерывные диапазоны velocity
 * - Crossfade между слоями
 * - Round robin внутри слоя
 */
class VelocitySwitch
{
public:
    /** Элемент переключения */
    struct SwitchElement
    {
        std::shared_ptr<SampleLayer> layer;
        uint8_t velMin{0};
        uint8_t velMax{127};
        float crossfadeWidth{0.0f}; // 0.0-1.0
    };

    /** Добавление слоя */
    void addLayer(std::shared_ptr<SampleLayer> layer, uint8_t velMin, uint8_t velMax, float crossfadeWidth = 0.0f);
    
    /** Получение слоя для velocity */
    SampleLayer* getLayerForVelocity(uint8_t velocity) noexcept;
    
    /** Получение всех слоев */
    const std::vector<SwitchElement>& getLayers() const noexcept { return elements_; }
    
    /** Очистка */
    void clear() noexcept { elements_.clear(); }
    
    /** Количество слоев */
    size_t getNumLayers() const noexcept { return elements_.size(); }

private:
    std::vector<SwitchElement> elements_;
};

// ============================================================================
// RoundRobinGroup - Группа round robin воспроизведения
// ============================================================================

/**
 * @brief Менеджер round robin переключения
 * 
 * Циклически переключает между несколькими семплами
 * для естественного звучания при повторяющихся нотах
 */
class RoundRobinGroup
{
public:
    /** Режим round robin */
    enum class Mode : uint8_t
    {
        Sequential, ///< По порядку 0→1→2→0...
        Random,     ///< Случайный выбор
        RandomNoRepeat ///< Случайный без повторений
    };

    /** Конструктор */
    explicit RoundRobinGroup(Mode mode = Mode::Sequential);
    
    /** Добавление слоя в группу */
    void addLayer(std::shared_ptr<SampleLayer> layer);
    
    /** Получение следующего слоя */
    SampleLayer* getNextLayer() noexcept;
    
    /** Сброс позиции */
    void reset() noexcept { currentIndex_ = 0; lastRandomIndex_ = -1; }
    
    /** Количество слоев */
    size_t getNumLayers() const noexcept { return layers_.size(); }
    
    /** Установка режима */
    void setMode(Mode mode) noexcept { mode_ = mode; }

private:
    std::vector<std::shared_ptr<SampleLayer>> layers_;
    Mode mode_{Mode::Sequential};
    size_t currentIndex_{0};
    int32_t lastRandomIndex_{-1};
};

} // namespace Aurora::SamplerEngine
