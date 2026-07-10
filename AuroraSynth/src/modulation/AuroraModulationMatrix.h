#pragma once

/**
 * @file AuroraModulationMatrix.h
 * @brief Матрица модуляции: источники -> назначения с кривыми и глубиной.
 * 
 * Особенности:
 * - До 32 слотов модуляции
 * - Источники: LFO (8), Envelopes (8), Velocity, Aftertouch, CC, Random, Step Seq
 * - Назначения: любой параметр эффекта, осциллятора, фильтра
 * - Кривые модуляции: Linear, Exp, Log, S-curve, Custom
 * - Bidirectional modulation (positive/negative depth)
 */

#include <JuceHeader.h>
#include "../Core/AuroraTypes.h"
#include "../Core/AuroraConstants.h"
#include "AuroraLFO.h"
#include "AuroraEnvelope.h"
#include <atomic>
#include <functional>
#include <array>

namespace Aurora::Modulation
{

enum class ModSource
{
    None,
    LFO1, LFO2, LFO3, LFO4,
    Env1, Env2, Env3, Env4,
    Velocity,
    Aftertouch,
    ModWheel,      // CC1
    Expression,    // CC11
    Random,        // Sample & Hold per note
    StepSequencer,
    AudioInput     // Envelope follower
};

enum class ModCurve
{
    Linear,
    Exponential,
    Logarithmic,
    SCurve,       // Smooth S-shape
    Concave,      // Easy out
    Convex,       // Easy in
    Custom        // User-defined table
};

/**
 * @brief Слот модуляции
 */
struct ModulationSlot
{
    ModSource source{ModSource::None};
    int sourceIndex{0};           // Какой LFO/Envelope (0-7)
    int destinationParameterId{0}; // ID параметра для модуляции
    float depth{0.0f};            // Глубина (-1..1)
    ModCurve curve{ModCurve::Linear};
    float minRange{0.0f};         // Минимальное значение параметра
    float maxRange{1.0f};         // Максимальное значение параметра
    bool enabled{true};
};

/**
 * @brief Контекст для вычисления модуляции
 */
struct ModulationContext
{
    // Входные значения от источников
    float lfoValues[8]{};
    float envelopeValues[8]{};
    float velocity{0.0f};
    float aftertouch{0.0f};
    float modWheel{0.0f};
    float expression{1.0f};
    float randomValue{0.0f};
    float stepSeqValue{0.0f};
    float audioEnvelope{0.0f};
    
    // Выход: накопленная модуляция для каждого параметра
    std::array<float, 256> parameterModulations{};
};

/**
 * @brief Менеджер матрицы модуляции
 * 
 * Вычисляет все модуляции за один проход перед audio processing.
 * Thread-safe для изменения конфигурации.
 */
class ModulationMatrix
{
public:
    static constexpr int MAX_SLOTS = 32;
    static constexpr int MAX_PARAMETERS = 256;

    ModulationMatrix() noexcept
    {
        clear();
    }

    /**
     * @brief Очистка всех слотов
     */
    void clear() noexcept
    {
        numSlots.store(0, std::memory_order_relaxed);
        for (int i = 0; i < MAX_SLOTS; ++i)
        {
            slots[i].enabled = false;
            slots[i].source = ModSource::None;
            slots[i].depth = 0.0f;
        }
    }

    /**
     * @brief Добавление слота модуляции
     * @return Индекс слота или -1 если нет места
     */
    int addSlot(const ModulationSlot& slot) noexcept
    {
        int idx = numSlots.load(std::memory_order_relaxed);
        if (idx >= MAX_SLOTS)
            return -1;

        slots[idx] = slot;
        numSlots.store(idx + 1, std::memory_order_release);
        return idx;
    }

    /**
     * @brief Удаление слота по индексу
     */
    void removeSlot(int index) noexcept
    {
        if (index < 0 || index >= numSlots.load(std::memory_order_relaxed))
            return;

        // Сдвиг массива (можно оптимизировать swap-with-last)
        int count = numSlots.load(std::memory_order_relaxed);
        for (int i = index; i < count - 1; ++i)
        {
            slots[i] = slots[i + 1];
        }
        numSlots.store(count - 1, std::memory_order_release);
    }

    /**
     * @brief Обновление параметров слота
     */
    void updateSlot(int index, const ModulationSlot& slot) noexcept
    {
        if (index >= 0 && index < numSlots.load(std::memory_order_relaxed))
        {
            slots[index] = slot;
        }
    }

    /**
     * @brief Вычисление всех модуляций
     * @param context Входные данные от источников
     */
    void process(const ModulationContext& context) noexcept
    {
        int count = numSlots.load(std::memory_order_relaxed);
        
        // Сброс выходных значений
        for (int i = 0; i < MAX_PARAMETERS; ++i)
        {
            context.parameterModulations[i] = 0.0f;
        }

        for (int i = 0; i < count; ++i)
        {
            const auto& slot = slots[i];
            if (!slot.enabled)
                continue;

            // Получение значения источника
            float sourceValue = getSourceValue(slot.source, slot.sourceIndex, context);
            
            // Применение кривой
            float curvedValue = applyCurve(sourceValue, slot.curve);
            
            // Применение глубины
            float modulation = curvedValue * slot.depth;
            
            // Масштабирование в диапазон параметра
            float range = slot.maxRange - slot.minRange;
            float scaledMod = modulation * range;
            
            // Накопление модуляции для параметра
            int paramId = slot.destinationParameterId;
            if (paramId >= 0 && paramId < MAX_PARAMETERS)
            {
                context.parameterModulations[paramId] += scaledMod;
            }
        }
    }

    /**
     * @brief Получение значения конкретного источника
     */
    float getSourceValue(ModSource source, int index, const ModulationContext& context) const noexcept
    {
        switch (source)
        {
            case ModSource::LFO1:
            case ModSource::LFO2:
            case ModSource::LFO3:
            case ModSource::LFO4:
                if (index >= 0 && index < 8)
                    return context.lfoValues[index];
                return 0.0f;

            case ModSource::Env1:
            case ModSource::Env2:
            case ModSource::Env3:
            case ModSource::Env4:
                if (index >= 0 && index < 8)
                    return context.envelopeValues[index];
                return 0.0f;

            case ModSource::Velocity:
                return context.velocity;

            case ModSource::Aftertouch:
                return context.aftertouch;

            case ModSource::ModWheel:
                return context.modWheel;

            case ModSource::Expression:
                return context.expression;

            case ModSource::Random:
                return context.randomValue;

            case ModSource::StepSequencer:
                return context.stepSeqValue;

            case ModSource::AudioInput:
                return context.audioEnvelope;

            default:
                return 0.0f;
        }
    }

    /**
     * @brief Применение кривой к значению
     */
    float applyCurve(float value, ModCurve curve) const noexcept
    {
        // value ожидается в диапазоне 0..1 или -1..1
        // Для bidirectional модуляции нормализуем
        
        switch (curve)
        {
            case ModCurve::Linear:
                return value;

            case ModCurve::Exponential:
                // x^2 для положительного, -x^2 для отрицательного
                if (value >= 0.0f)
                    return value * value;
                else
                    return -(value * value);

            case ModCurve::Logarithmic:
                // sqrt(x) для положительного
                if (value >= 0.0f)
                    return std::sqrt(value);
                else
                    return -std::sqrt(-value);

            case ModCurve::SCurve:
                // Smoothstep: 3x^2 - 2x^3
                {
                    float sign = (value >= 0.0f) ? 1.0f : -1.0f;
                    float absVal = std::fabs(value);
                    float result = absVal * absVal * (3.0f - 2.0f * absVal);
                    return result * sign;
                }

            case ModCurve::Concave:
                // Easy out: x - x^2/2
                if (value >= 0.0f)
                    return value - (value * value) * 0.5f;
                else
                    return value + (value * value) * 0.5f;

            case ModCurve::Convex:
                // Easy in: x^2/2 + x/2
                if (value >= 0.0f)
                    return (value * value) * 0.5f + value * 0.5f;
                else
                    return -(value * value) * 0.5f + value * 0.5f;

            case ModCurve::Custom:
                // Lookup table (не реализовано в этой версии)
                return value;

            default:
                return value;
        }
    }

    /**
     * @brief Получение количества активных слотов
     */
    int getNumSlots() const noexcept
    {
        return numSlots.load(std::memory_order_relaxed);
    }

    /**
     * @brief Получение слота по индексу
     */
    const ModulationSlot* getSlot(int index) const noexcept
    {
        if (index >= 0 && index < numSlots.load(std::memory_order_relaxed))
            return &slots[index];
        return nullptr;
    }

private:
    std::atomic<int> numSlots{0};
    std::array<ModulationSlot, MAX_SLOTS> slots;
};

} // namespace Aurora::Modulation
