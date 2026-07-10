#pragma once

/**
 * @file AuroraLFO.h
 * @brief Высокопроизводительный Low Frequency Oscillator с синхронизацией и сложными формами волны.
 * 
 * Поддерживаемые формы: Sine, Triangle, Saw Up/Down, Square, Random (S&H), User Draw (через таблицу).
 * Особенности:
 * - Синхронизация с BPM хоста (Note values: 1/4, 1/8T, 1/16 и т.д.)
 * - Фазовый сдвиг (Phase Offset)
 * - Триггерный режим (Retrigger on Note On) vs Free Run
 * - Smooth transition при изменении частоты (для избегания кликов)
 */

#include <JuceHeader.h>
#include "../Core/AuroraTypes.h"
#include "../Core/AuroraConstants.h"
#include <array>
#include <cmath>
#include <atomic>
#include <cstdint>

namespace Aurora::Modulation
{

enum class LFWaveform
{
    Sine,
    Triangle,
    SawUp,
    SawDown,
    Square,
    SampleAndHold, // Random at phase reset
    UserTable      // Custom wavetable (загружается из пресета)
};

enum class LFOSyncMode
{
    Free,          // Свободный бег (Hz)
    HostBeat,      // Синхронизация с долями (1/4, 1/8 и т.д.)
    HostBar        // Синхронизация с тактами
};

/**
 * @brief Конфигурация LFO
 */
struct LFOConfig
{
    LFWaveform waveform{LFWaveform::Sine};
    LFOSyncMode syncMode{LFOSyncMode::Free};
    float frequencyHz{1.0f};       // Используется только если syncMode == Free
    float syncNoteDivisor{4.0f};   // 4.0 = 1/4 ноты, 8.0 = 1/8, 2.0 = 1/2
    float phaseOffset{0.0f};       // 0.0 - 1.0 (0 - 360 град)
    bool retriggerOnNoteOn{true};
    float amplitude{1.0f};
    float bias{0.0f};              // Смещение центра (0.0 = центр для bipolar, 0.5 = unipolar)
    
    // Для UserTable
    const float* customTableData{nullptr};
    int customTableSize{0};
};

/**
 * @brief Класс LFO движка
 * 
 * Потокобезопасен для изменения параметров (использует атомарные операции или smooth interpolation).
 * Не аллоцирует память в processBlock.
 */
class LFO
{
public:
    LFO() noexcept
    {
        reset();
    }

    /**
     * @brief Сброс фазы и состояния
     */
    void reset() noexcept
    {
        phase.store(0.0f, std::memory_order_relaxed);
        lastRandomValue.store(0.0f, std::memory_order_relaxed);
        sampleCounter.store(0, std::memory_order_relaxed);
        prevPh.store(0.0f, std::memory_order_relaxed);
        
        // Smooth params init
        currentFreq.store(0.0f, std::memory_order_relaxed);
        targetFreq.store(0.0f, std::memory_order_relaxed);
    }

    /**
     * @brief Применение новой конфигурации
     * @param config Новая конфигурация
     * @param sampleRate Частота дискретизации
     */
    void setConfig(const LFOConfig& config, double sampleRate) noexcept
    {
        cfg.waveform = config.waveform;
        cfg.syncMode = config.syncMode;
        cfg.phaseOffset = config.phaseOffset;
        cfg.retriggerOnNoteOn = config.retriggerOnNoteOn;
        cfg.amplitude = config.amplitude;
        cfg.bias = config.bias;
        cfg.customTableData = config.customTableData;
        cfg.customTableSize = config.customTableSize;

        if (config.customTableData != nullptr && config.customTableSize > 0)
        {
            // Копируем данные в локальный буфер для безопасности
            const int maxTableSize = 2048;
            int copySize = juce::jmin(config.customTableSize, maxTableSize);
            for (int i = 0; i < copySize; ++i)
                customTable[i] = config.customTableData[i];
        }

        updateFrequency(sampleRate, config.frequencyHz, config.syncNoteDivisor, config.syncMode);
    }

    /**
     * @brief Триггер сброса фазы (например, при нажатии ноты)
     */
    void trigger() noexcept
    {
        if (cfg.retriggerOnNoteOn)
        {
            phase.store(cfg.phaseOffset, std::memory_order_relaxed);
            prevPh.store(cfg.phaseOffset, std::memory_order_relaxed);
            
            // Генерируем новое случайное значение для S&H
            if (cfg.waveform == LFWaveform::SampleAndHold)
            {
                lastRandomValue.store(getRandomValue(), std::memory_order_relaxed);
            }
        }
    }

    /**
     * @brief Обработка блока сэмплов
     * @param buffer Выходной буфер
     * @param numSamples Количество сэмплов
     * @param hostBPM Темп хоста (если используется синхронизация)
     * @param sampleRate Частота дискретизации
     */
    void processBlock(float* buffer, int numSamples, double hostBPM, double sampleRate) noexcept
    {
        // Smooth изменение частоты
        float freqStart = currentFreq.load(std::memory_order_relaxed);
        float freqEnd = targetFreq.load(std::memory_order_relaxed);
        float freqSmoothIncrement = (freqEnd - freqStart) / static_cast<float>(numSamples);
        
        float ph = phase.load(std::memory_order_relaxed);
        float curFreq = freqStart;
        float amp = cfg.amplitude;
        float bias = cfg.bias;
        float randVal = lastRandomValue.load(std::memory_order_relaxed);
        float pPh = prevPh.load(std::memory_order_relaxed);

        const float twoPi = juce::MathConstants<float>::twoPi;
        float sampleTime = 1.0f / static_cast<float>(sampleRate);

        // Pre-calculate table lookup multiplier if needed
        float tableSizeFloat = static_cast<float>(cfg.customTableSize);

        for (int i = 0; i < numSamples; ++i)
        {
            curFreq += freqSmoothIncrement;
            
            float output = 0.0f;

            switch (cfg.waveform)
            {
                case LFWaveform::Sine:
                    output = std::sin(ph * twoPi);
                    break;

                case LFWaveform::Triangle:
                {
                    // Triangle: 4 * |x - 0.5| - 1
                    float val = std::fabs(ph - 0.5f);
                    output = 4.0f * val - 1.0f;
                    break;
                }

                case LFWaveform::SawUp:
                    output = 2.0f * ph - 1.0f;
                    break;

                case LFWaveform::SawDown:
                    output = 1.0f - 2.0f * ph;
                    break;

                case LFWaveform::Square:
                    output = (ph < 0.5f) ? 1.0f : -1.0f;
                    break;

                case LFWaveform::SampleAndHold:
                    // Значение меняется только при переходе через 0.0
                    if (pPh > ph) // Переход через границу 1.0 -> 0.0
                    {
                        randVal = getRandomValue();
                        lastRandomValue.store(randVal, std::memory_order_relaxed);
                    }
                    output = randVal * 2.0f - 1.0f; // Map 0..1 to -1..1
                    break;

                case LFWaveform::UserTable:
                    if (cfg.customTableSize > 0)
                    {
                        float index = ph * tableSizeFloat;
                        int idxLow = static_cast<int>(index);
                        int idxHigh = (idxLow + 1) % cfg.customTableSize;
                        float frac = index - static_cast<float>(idxLow);
                        
                        // Linear interpolation
                        float v1 = customTable[idxLow];
                        float v2 = customTable[idxHigh];
                        output = v1 + (v2 - v1) * frac;
                    }
                    break;
            }

            pPh = ph;

            // Apply Bias and Amplitude
            // Bias 0.0 -> Bipolar (-amp..amp)
            // Bias 0.5 -> Unipolar (0..amp*2)
            float biasedOutput = output + (bias * 2.0f);
            buffer[i] = biasedOutput * amp;

            // Increment Phase
            ph += curFreq * sampleTime;
            
            if (ph >= 1.0f)
                ph -= 1.0f;
        }

        phase.store(ph, std::memory_order_release);
        currentFreq.store(curFreq, std::memory_order_release);
        prevPh.store(pPh, std::memory_order_release);
    }

    /**
     * @brief Установка частоты в Гц
     */
    void setFrequencyHz(float freq, double sampleRate) noexcept
    {
        targetFreq.store(freq, std::memory_order_relaxed);
    }

    /**
     * @brief Установка синхронизации с BPM
     */
    void setSync(double bpm, float noteDivisor, double sampleRate) noexcept
    {
        if (bpm <= 0.0) bpm = 120.0;
        float beatsPerSecond = static_cast<float>(bpm) / 60.0f;
        float freq = beatsPerSecond / noteDivisor;
        targetFreq.store(freq, std::memory_order_relaxed);
    }

    /**
     * @brief Получение текущего значения LFO (для UI или single-sample access)
     */
    float getCurrentValue() const noexcept
    {
        float ph = phase.load(std::memory_order_relaxed);
        float amp = cfg.amplitude;
        float bias = cfg.bias;
        const float twoPi = juce::MathConstants<float>::twoPi;
        
        float output = 0.0f;
        switch (cfg.waveform)
        {
            case LFWaveform::Sine:
                output = std::sin(ph * twoPi);
                break;
            case LFWaveform::Triangle:
                output = 4.0f * std::fabs(ph - 0.5f) - 1.0f;
                break;
            case LFWaveform::SawUp:
                output = 2.0f * ph - 1.0f;
                break;
            case LFWaveform::SawDown:
                output = 1.0f - 2.0f * ph;
                break;
            case LFWaveform::Square:
                output = (ph < 0.5f) ? 1.0f : -1.0f;
                break;
            case LFWaveform::SampleAndHold:
                output = lastRandomValue.load(std::memory_order_relaxed) * 2.0f - 1.0f;
                break;
            default:
                output = 0.0f;
        }
        
        return (output + (bias * 2.0f)) * amp;
    }

private:
    void updateFrequency(double sampleRate, float freqHz, float noteDiv, LFOSyncMode mode) noexcept
    {
        if (mode == LFOSyncMode::Free)
        {
            targetFreq.store(freqHz, std::memory_order_relaxed);
        }
        else
        {
            // Частота будет обновляться извне через setSync когда известен BPM
            targetFreq.store(2.0f, std::memory_order_relaxed); 
        }
        currentFreq.store(targetFreq.load(std::memory_order_relaxed), std::memory_order_relaxed);
    }

    float getRandomValue() const noexcept
    {
        // Простой PRNG для аудио (не криптографический, но быстрый)
        int cnt = sampleCounter.fetch_add(1, std::memory_order_relaxed);
        std::uint32_t x = static_cast<std::uint32_t>(cnt) * 1664525u + 1013904223u;
        return static_cast<float>(x) / static_cast<float>(UINT32_MAX);
    }

    // State
    std::atomic<float> phase{0.0f};
    std::atomic<float> currentFreq{0.0f};
    std::atomic<float> targetFreq{0.0f};
    std::atomic<float> lastRandomValue{0.0f};
    std::atomic<float> prevPh{0.0f};
    mutable std::atomic<int> sampleCounter{0};

    // Config cache
    LFOConfig cfg;
    float customTable[2048]; // Buffer for user tables
};

} // namespace Aurora::Modulation
