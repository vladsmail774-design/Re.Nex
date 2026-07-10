#pragma once

/**
 * @file AuroraStepSequencer.h
 * @brief Пошаговый секвенсор для модуляции и генерации нот.
 * 
 * Особенности:
 * - 16-64 шага (конфигурируемо)
 * - Пер-нота параметры: pitch, gate, velocity, modulation
 * - Swing, randomization, probability
 * - Sync to host BPM
 * - Run mode: Forward, Backward, Ping-Pong, Random
 */

#include <JuceHeader.h>
#include "../Core/AuroraTypes.h"
#include "../Core/AuroraConstants.h"
#include <atomic>
#include <array>
#include <cstdint>

namespace Aurora::Modulation
{

enum class StepRunMode
{
    Forward,
    Backward,
    PingPong,
    Random
};

/**
 * @brief Параметры одного шага
 */
struct StepParameter
{
    bool active{true};         // Активен ли шаг
    int pitchOffset{0};        // Смещение pitch в полутонах (-24..+24)
    float velocity{1.0f};      // Velocity (0..1)
    float gateLength{0.5f};    // Длина гейта (0..1 от длительности шага)
    float modulation{0.0f};    // Модуляция (0..1)
    float probability{1.0f};   // Вероятность срабатывания (0..1)
    float randomPitch{0.0f};   // Случайное смещение pitch (-12..+12 полутонов max)
    float randomVel{0.0f};     // Случайное смещение velocity (0..1)
};

/**
 * @brief Конфигурация секвенсора
 */
struct StepSequencerConfig
{
    int numSteps{16};                  // Количество шагов
    StepRunMode runMode{StepRunMode::Forward};
    float swing{0.0f};                 // 0..1
    float stepResolution{0.25f};       // 0.25 = 1/16, 0.5 = 1/8
    bool latchEnabled{false};
    float globalVelocityScale{1.0f};
    int transpose{0};                  // Глобальное транспонирование
};

/**
 * @brief Класс пошагового секвенсора
 */
class StepSequencer
{
public:
    static constexpr int MAX_STEPS = 64;

    StepSequencer() noexcept
    {
        reset();
    }

    /**
     * @brief Сброс состояния
     */
    void reset() noexcept
    {
        currentStep.store(0, std::memory_order_relaxed);
        isPlaying.store(false, std::memory_order_relaxed);
        lastBeatPosition.store(0.0, std::memory_order_relaxed);
        pingPongDirection.store(1, std::memory_order_relaxed); // 1 = forward, -1 = backward
        
        for (int i = 0; i < MAX_STEPS; ++i)
        {
            steps[i].active = true;
            steps[i].pitchOffset = 0;
            steps[i].velocity = 1.0f;
            steps[i].gateLength = 0.5f;
            steps[i].modulation = 0.0f;
            steps[i].probability = 1.0f;
            steps[i].randomPitch = 0.0f;
            steps[i].randomVel = 0.0f;
        }
    }

    /**
     * @brief Применение конфигурации
     */
    void setConfig(const StepSequencerConfig& config) noexcept
    {
        cfg = config;
        if (cfg.numSteps > MAX_STEPS)
            cfg.numSteps = MAX_STEPS;
    }

    /**
     * @brief Установка параметров шага
     */
    void setStepParameter(int stepIndex, const StepParameter& param) noexcept
    {
        if (stepIndex >= 0 && stepIndex < MAX_STEPS)
        {
            steps[stepIndex] = param;
        }
    }

    /**
     * @brief Получение параметров шага
     */
    const StepParameter* getStepParameter(int stepIndex) const noexcept
    {
        if (stepIndex >= 0 && stepIndex < MAX_STEPS)
            return &steps[stepIndex];
        return nullptr;
    }

    /**
     * @brief Запуск/остановка секвенсора
     */
    void setPlaying(bool playing) noexcept
    {
        isPlaying.store(playing, std::memory_order_relaxed);
        if (playing && currentStep.load(std::memory_order_relaxed) == 0)
        {
            lastBeatPosition.store(0.0, std::memory_order_relaxed);
        }
    }

    /**
     * @brief Обработка бита хоста
     * @param currentBeat Текущая позиция в долях
     * @param bpm Темп
     * @return Указатель на активный шаг или nullptr если нет события
     */
    const StepParameter* processBeat(double currentBeat, double bpm) noexcept
    {
        if (!isPlaying.load(std::memory_order_relaxed))
            return nullptr;

        double stepInterval = static_cast<double>(cfg.stepResolution);
        
        // Применяем swing к нечетным шагам
        int step = currentStep.load(std::memory_order_relaxed);
        if (cfg.swing > 0.0f && (step % 2 == 1))
        {
            stepInterval *= (1.0f + cfg.swing);
        }

        double beatDiff = currentBeat - lastBeatPosition.load(std::memory_order_relaxed);
        
        if (beatDiff >= stepInterval - 0.001)
        {
            lastBeatPosition.store(currentBeat, std::memory_order_relaxed);
            
            // Проверка вероятности
            const StepParameter* currentStepPtr = &steps[step];
            
            // Генерация случайного числа для probability
            float randVal = getRandomFloat();
            if (randVal > currentStepPtr->probability)
            {
                // Шаг пропускается, но переходим к следующему
                advanceStep();
                return nullptr;
            }
            
            advanceStep();
            return currentStepPtr;
        }

        return nullptr;
    }

    /**
     * @brief Получение текущего шага
     */
    int getCurrentStep() const noexcept
    {
        return currentStep.load(std::memory_order_relaxed);
    }

    /**
     * @brief Получение значения модуляции текущего шага
     */
    float getCurrentModulation() const noexcept
    {
        int step = currentStep.load(std::memory_order_relaxed);
        return steps[step].modulation;
    }

    /**
     * @brief Ручная установка шага
     */
    void setCurrentStep(int step) noexcept
    {
        if (step >= 0 && step < cfg.numSteps)
        {
            currentStep.store(step, std::memory_order_relaxed);
        }
    }

    /**
     * @brief Проверка, играет ли секвенсор
     */
    bool isPlayingSeq() const noexcept
    {
        return isPlaying.load(std::memory_order_relaxed);
    }

private:
    void advanceStep() noexcept
    {
        int step = currentStep.load(std::memory_order_relaxed);
        int direction = pingPongDirection.load(std::memory_order_relaxed);
        
        switch (cfg.runMode)
        {
            case StepRunMode::Forward:
                step++;
                if (step >= cfg.numSteps)
                    step = 0;
                break;

            case StepRunMode::Backward:
                step--;
                if (step < 0)
                    step = cfg.numSteps - 1;
                break;

            case StepRunMode::PingPong:
                step += direction;
                if (step >= cfg.numSteps - 1)
                {
                    step = cfg.numSteps - 1;
                    direction = -1;
                }
                else if (step <= 0)
                {
                    step = 0;
                    direction = 1;
                }
                pingPongDirection.store(direction, std::memory_order_relaxed);
                break;

            case StepRunMode::Random:
            {
                // Простой PRNG
                static std::uint32_t seed = 54321;
                seed = seed * 1664525u + 1013904223u;
                step = static_cast<int>(seed % cfg.numSteps);
                break;
            }
        }
        
        currentStep.store(step, std::memory_order_relaxed);
    }

    float getRandomFloat() const noexcept
    {
        static std::uint32_t seed = 98765;
        seed = seed * 1664525u + 1013904223u;
        return static_cast<float>(seed) / static_cast<float>(UINT32_MAX);
    }

    // State
    std::atomic<int> currentStep{0};
    std::atomic<bool> isPlaying{false};
    std::atomic<double> lastBeatPosition{0.0};
    std::atomic<int> pingPongDirection{1};

    // Steps
    std::array<StepParameter, MAX_STEPS> steps;

    // Config
    StepSequencerConfig cfg;
};

} // namespace Aurora::Modulation
