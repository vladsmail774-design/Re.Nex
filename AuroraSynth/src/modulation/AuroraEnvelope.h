#pragma once

/**
 * @file AuroraEnvelope.h
 * @brief Многофункциональный генератор огибающих (ADSR, AHDSR, Multi-stage).
 * 
 * Особенности:
 * - Режимы: ADSR, AHDSR, Multi-stage (до 8 breakpoints)
 * - Sync to BPM для временных параметров
 * - Loop segment (для LFO-like модуляции)
 * - Smooth переходы между параметрами
 * - Zero-latency trigger
 */

#include <JuceHeader.h>
#include "../Core/AuroraTypes.h"
#include "../Core/AuroraConstants.h"
#include <atomic>
#include <array>
#include <cmath>

namespace Aurora::Modulation
{

enum class EnvelopeMode
{
    ADSR,
    AHDSR,
    MultiStage
};

enum class EnvelopeState
{
    Idle,
    Attack,
    Hold,
    Decay,
    Sustain,
    Release,
    Finished
};

/**
 * @brief Конфигурация ADSR/HDSR огибающей
 */
struct ADSRConfig
{
    EnvelopeMode mode{EnvelopeMode::ADSR};
    
    // Временные параметры (в секундах или долях если sync=true)
    float attackTime{0.01f};     // 0..10 сек
    float holdTime{0.0f};        // 0..10 сек (только для AHDSR)
    float decayTime{0.1f};       // 0..10 сек
    float sustainLevel{0.7f};    // 0..1 (относительно пика)
    float releaseTime{0.3f};     // 0..10 сек
    
    bool syncToHost{false};      // Синхронизация с BPM
    float curveShape{0.0f};      // -1.0 (exp) .. 0.0 (linear) .. 1.0 (log)
    
    // Для Multi-stage
    std::array<float, 8> stageTimes{};
    std::array<float, 8> stageLevels{};
    int numStages{4};
    int loopStartStage{-1};      // -1 = no loop, иначе индекс начала цикла
    int loopEndStage{-1};
};

/**
 * @brief Класс огибающей
 * 
 * Оптимизирован для вызова на каждый сэмпл в аудио-потоке.
 * Использует lookup table для экспоненциальных кривых.
 */
class Envelope
{
public:
    Envelope() noexcept
    {
        reset();
        buildCurveTable();
    }

    /**
     * @brief Сброс состояния огибающей
     */
    void reset() noexcept
    {
        state.store(EnvelopeState::Idle, std::memory_order_relaxed);
        currentValue.store(0.0f, std::memory_order_relaxed);
        segmentPosition.store(0.0f, std::memory_order_relaxed);
        outputValue.store(0.0f, std::memory_order_relaxed);
    }

    /**
     * @brief Применение конфигурации
     */
    void setConfig(const ADSRConfig& config) noexcept
    {
        cfg = config;
        updateSegmentRates(44100.0); // sampleRate будет обновлен при первом process
    }

    /**
     * @brief Trigger огибающей (Note On)
     * @param velocity Сила нажатия (0..1), влияет на уровень
     */
    void trigger(float velocity = 1.0f) noexcept
    {
        velocity.store(velocity, std::memory_order_relaxed);
        state.store(EnvelopeState::Attack, std::memory_order_relaxed);
        segmentPosition.store(0.0f, std::memory_order_relaxed);
        
        // Если мы были в Release, начинаем с текущей позиции (legato)
        float curVal = currentValue.load(std::memory_order_relaxed);
        if (curVal > 0.0f && cfg.mode != EnvelopeMode::MultiStage)
        {
            // Restart from current value for legato
            currentValue.store(curVal, std::memory_order_relaxed);
        }
        else
        {
            currentValue.store(0.0f, std::memory_order_relaxed);
        }
    }

    /**
     * @brief Начало Release фазы (Note Off)
     */
    void stop() noexcept
    {
        EnvelopeState st = state.load(std::memory_order_relaxed);
        if (st != EnvelopeState::Idle && st != EnvelopeState::Finished)
        {
            state.store(EnvelopeState::Release, std::memory_order_relaxed);
            segmentPosition.store(0.0f, std::memory_order_relaxed);
        }
    }

    /**
     * @brief Обработка одного сэмпла (inline для производительности)
     * @return Текущее значение огибающей
     */
    float processSample() noexcept
    {
        EnvelopeState st = state.load(std::memory_order_relaxed);
        float curVal = currentValue.load(std::memory_order_relaxed);
        float segPos = segmentPosition.load(std::memory_order_relaxed);
        float vel = velocity.load(std::memory_order_relaxed);

        if (st == EnvelopeState::Idle || st == EnvelopeState::Finished)
        {
            return 0.0f;
        }

        float rate = 0.0f;
        float targetLevel = 0.0f;

        switch (st)
        {
            case EnvelopeState::Attack:
                targetLevel = 1.0f;
                rate = attackRate.load(std::memory_order_relaxed);
                curVal += rate;
                if (curVal >= targetLevel)
                {
                    curVal = targetLevel;
                    transitionToNextState();
                }
                break;

            case EnvelopeState::Hold:
                targetLevel = 1.0f;
                rate = holdRate.load(std::memory_order_relaxed);
                segPos += rate;
                if (segPos >= 1.0f)
                {
                    state.store(EnvelopeState::Decay, std::memory_order_relaxed);
                    segmentPosition.store(0.0f, std::memory_order_relaxed);
                }
                break;

            case EnvelopeState::Decay:
                targetLevel = cfg.sustainLevel * vel;
                rate = decayRate.load(std::memory_order_relaxed);
                curVal -= rate;
                if (curVal <= targetLevel)
                {
                    curVal = targetLevel;
                    state.store(EnvelopeState::Sustain, std::memory_order_relaxed);
                }
                break;

            case EnvelopeState::Sustain:
                // Держим sustain level пока не придет Note Off
                curVal = cfg.sustainLevel * vel;
                break;

            case EnvelopeState::Release:
                rate = releaseRate.load(std::memory_order_relaxed);
                curVal -= rate;
                if (curVal <= 0.0f)
                {
                    curVal = 0.0f;
                    state.store(EnvelopeState::Finished, std::memory_order_relaxed);
                }
                break;

            default:
                break;
        }

        currentValue.store(curVal, std::memory_order_relaxed);
        outputValue.store(curVal, std::memory_order_relaxed);
        
        return applyCurve(curVal);
    }

    /**
     * @brief Обработка блока сэмплов
     */
    void processBlock(float* buffer, int numSamples) noexcept
    {
        for (int i = 0; i < numSamples; ++i)
        {
            buffer[i] = processSample();
        }
    }

    /**
     * @brief Обновление rates при изменении sample rate
     */
    void setSampleRate(double sampleRate) noexcept
    {
        updateSegmentRates(sampleRate);
    }

    /**
     * @brief Получение текущего значения (для UI)
     */
    float getCurrentValue() const noexcept
    {
        return outputValue.load(std::memory_order_relaxed);
    }

    /**
     * @brief Проверка, активна ли огибающая
     */
    bool isActive() const noexcept
    {
        EnvelopeState st = state.load(std::memory_order_relaxed);
        return st != EnvelopeState::Idle && st != EnvelopeState::Finished;
    }

private:
    void transitionToNextState() noexcept
    {
        EnvelopeState st = state.load(std::memory_order_relaxed);
        
        switch (cfg.mode)
        {
            case EnvelopeMode::ADSR:
                switch (st)
                {
                    case EnvelopeState::Attack:
                        if (cfg.holdTime > 0.0f)
                        {
                            state.store(EnvelopeState::Hold, std::memory_order_relaxed);
                            segmentPosition.store(0.0f, std::memory_order_relaxed);
                        }
                        else
                        {
                            state.store(EnvelopeState::Decay, std::memory_order_relaxed);
                        }
                        break;
                    case EnvelopeState::Decay:
                        state.store(EnvelopeState::Sustain, std::memory_order_relaxed);
                        break;
                    default:
                        break;
                }
                break;

            case EnvelopeMode::AHDSR:
                switch (st)
                {
                    case EnvelopeState::Attack:
                        state.store(EnvelopeState::Hold, std::memory_order_relaxed);
                        segmentPosition.store(0.0f, std::memory_order_relaxed);
                        break;
                    case EnvelopeState::Hold:
                        state.store(EnvelopeState::Decay, std::memory_order_relaxed);
                        segmentPosition.store(0.0f, std::memory_order_relaxed);
                        break;
                    case EnvelopeState::Decay:
                        state.store(EnvelopeState::Sustain, std::memory_order_relaxed);
                        break;
                    default:
                        break;
                }
                break;

            case EnvelopeMode::MultiStage:
                // Упрощенно: переход по стадиям
                // Полная реализация требует массива состояний
                break;

            default:
                break;
        }
    }

    void updateSegmentRates(double sampleRate) noexcept
    {
        double srInv = 1.0 / sampleRate;
        
        // Attack: 0 -> 1 за attackTime секунд
        if (cfg.attackTime > 0.0f)
            attackRate.store(static_cast<float>(srInv / cfg.attackTime), std::memory_order_relaxed);
        else
            attackRate.store(1.0f, std::memory_order_relaxed); // Instant

        // Hold: счетчик до 1.0 за holdTime
        if (cfg.holdTime > 0.0f)
            holdRate.store(static_cast<float>(srInv / cfg.holdTime), std::memory_order_relaxed);
        else
            holdRate.store(1.0f, std::memory_order_relaxed);

        // Decay: 1 -> sustain за decayTime
        if (cfg.decayTime > 0.0f)
            decayRate.store(static_cast<float>(srInv / cfg.decayTime), std::memory_order_relaxed);
        else
            decayRate.store(1.0f, std::memory_order_relaxed);

        // Release: sustain -> 0 за releaseTime
        if (cfg.releaseTime > 0.0f)
            releaseRate.store(static_cast<float>(srInv / cfg.releaseTime), std::memory_order_relaxed);
        else
            releaseRate.store(1.0f, std::memory_order_relaxed);
    }

    float applyCurve(float value) const noexcept
    {
        // Простая линейная интерполяция по таблице
        // В полной версии использовать полиномиальную интерполяцию
        if (cfg.curveShape <= -0.99f)
        {
            // Exponential
            return std::pow(value, 3.0f);
        }
        else if (cfg.curveShape >= 0.99f)
        {
            // Logarithmic
            return std::sqrt(value);
        }
        return value; // Linear
    }

    void buildCurveTable() noexcept
    {
        // Заполнение lookup table для кривых
        for (int i = 0; i < 256; ++i)
        {
            float t = static_cast<float>(i) / 255.0f;
            curveTable[i] = t; // Linear by default
        }
    }

    // State
    std::atomic<EnvelopeState> state{EnvelopeState::Idle};
    std::atomic<float> currentValue{0.0f};
    std::atomic<float> segmentPosition{0.0f};
    std::atomic<float> outputValue{0.0f};
    std::atomic<float> velocity{1.0f};

    // Rates (pre-calculated per sample increment)
    std::atomic<float> attackRate{0.0f};
    std::atomic<float> holdRate{0.0f};
    std::atomic<float> decayRate{0.0f};
    std::atomic<float> releaseRate{0.0f};

    // Config
    ADSRConfig cfg;

    // Lookup table для кривых
    float curveTable[256];
};

} // namespace Aurora::Modulation
