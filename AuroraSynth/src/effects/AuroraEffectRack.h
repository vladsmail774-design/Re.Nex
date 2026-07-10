// AuroraSynth Professional VST3 Sampler
// Module: Effects Engine - Effect Rack & Routing
// File: AuroraEffectRack.h
// Description: Цепочка эффектов, маршрутизация, параллельная обработка.

#pragma once

#include "AuroraEffectBase.h"
#include "AuroraCompressor.h"
#include "AuroraEQ.h"
#include "AuroraModulation.h"
#include "AuroraDistortion.h"
#include "AuroraSpatial.h"

namespace Aurora::FX
{
    /**
     * @brief Типы поддерживаемых эффектов для фабричного метода.
     */
    enum class EffectType
    {
        Compressor,
        Limiter,
        Gate,
        EQ3Band,
        EQ8Band,
        Chorus,
        Flanger,
        Phaser,
        Tremolo,
        AutoPan,
        Delay,
        Reverb,
        Distortion,
        Bitcrusher,
        TapeSaturation,
        StereoWidener,
        TransientDesigner,
        Exciter,
        MultibandCompressor,
        Convolution
    };

    /**
     * @brief Слот для эффекта в цепочке.
     * 
     * Содержит указатель на эффект и настройки байпаса/соло.
     */
    struct EffectSlot
    {
        std::unique_ptr<EffectBase> effect;
        EffectType type;
        bool enabled = true;
        bool solo = false;
        float dryMix = 1.0f;
        float wetMix = 0.0f;
        
        EffectSlot() = default;
        
        EffectSlot(EffectType t, std::unique_ptr<EffectBase> e)
            : effect(std::move(e)), type(t)
        {
        }
    };

    /**
     * @brief Менеджер цепочки эффектов (Effect Rack).
     * 
     * Поддерживает:
     * - Последовательную цепочку эффектов
     * - Параллельную обработку (через send/return)
     * - Байпас отдельных слотов
     * - Автоматизацию параметров через хост
     * - Пресеты цепочек
     * 
     * Архитектура:
     * Input -> [Slot 1] -> [Slot 2] -> ... -> [Slot N] -> Output
     *                    |-> [Send FX] -|
     */
    class EffectRack
    {
    public:
        static constexpr int MAX_SLOTS = 16;
        static constexpr int MAX_SENDS = 4;
        
        EffectRack()
            : sampleRate(44100.0)
            , blockSize(512)
        {
        }
        
        /**
         * @brief Подготовка к воспроизведению.
         */
        void prepareToPlay(double newSampleRate, int samplesPerBlock)
        {
            sampleRate = newSampleRate;
            blockSize = samplesPerBlock;
            
            for (auto& slot : slots)
            {
                if (slot.effect && slot.enabled)
                {
                    slot.effect->prepareToPlay(sampleRate, blockSize);
                }
            }
        }
        
        /**
         * @brief Сброс всех эффектов.
         */
        void reset()
        {
            for (auto& slot : slots)
            {
                if (slot.effect)
                {
                    slot.effect->reset();
                }
            }
        }
        
        /**
         * @brief Добавление эффекта в цепочку.
         * 
         * @param type Тип эффекта.
         * @param position Позиция в цепочке (-1 = в конец).
         * @return true если успешно добавлен.
         */
        bool addEffect(EffectType type, int position = -1)
        {
            if (slots.size() >= MAX_SLOTS)
                return false;
            
            auto effect = createEffect(type);
            if (!effect)
                return false;
            
            effect->prepareToPlay(sampleRate, blockSize);
            
            EffectSlot slot(type, std::move(effect));
            
            if (position < 0 || position >= static_cast<int>(slots.size()))
            {
                slots.push_back(std::move(slot));
            }
            else
            {
                slots.insert(slots.begin() + position, std::move(slot));
            }
            
            return true;
        }
        
        /**
         * @brief Удаление эффекта по индексу.
         */
        bool removeEffect(int index)
        {
            if (index < 0 || index >= static_cast<int>(slots.size()))
                return false;
            
            slots.erase(slots.begin() + index);
            return true;
        }
        
        /**
         * @brief Перемещение эффекта в цепочке.
         */
        bool moveEffect(int fromIndex, int toIndex)
        {
            if (fromIndex < 0 || fromIndex >= static_cast<int>(slots.size()) ||
                toIndex < 0 || toIndex >= static_cast<int>(slots.size()))
                return false;
            
            auto slot = std::move(slots[fromIndex]);
            slots.erase(slots.begin() + fromIndex);
            slots.insert(slots.begin() + toIndex, std::move(slot));
            
            return true;
        }
        
        /**
         * @brief Обработка аудио через цепочку эффектов.
         * 
         * @param buffer Аудио буфер для обработки (in-place).
         */
        void processBlock(juce::AudioBuffer<float>& buffer)
        {
            const int numSamples = buffer.getNumSamples();
            if (numSamples == 0) return;
            
            // Создаем временный буфер для параллельной обработки
            juce::AudioBuffer<float> tempBuffer;
            tempBuffer.makeCopyOf(buffer);
            
            // Последовательная обработка
            for (auto& slot : slots)
            {
                if (!slot.enabled || !slot.effect)
                    continue;
                
                if (slot.solo)
                {
                    // Если соло, обрабатываем только этот эффект
                    buffer.copyFrom(0, 0, tempBuffer, 0, 0, numSamples);
                    if (buffer.getNumChannels() > 1)
                        buffer.copyFrom(1, 0, tempBuffer, 1, 0, numSamples);
                }
                
                // Применяем эффект
                slot.effect->processBlock(buffer);
            }
        }
        
        /**
         * @brief Получение эффекта по индексу.
         */
        EffectBase* getEffect(int index)
        {
            if (index < 0 || index >= static_cast<int>(slots.size()))
                return nullptr;
            
            return slots[index].effect.get();
        }
        
        const EffectBase* getEffect(int index) const
        {
            if (index < 0 || index >= static_cast<int>(slots.size()))
                return nullptr;
            
            return slots[index].effect.get();
        }
        
        /**
         * @brief Получить количество эффектов.
         */
        size_t getNumEffects() const
        {
            return slots.size();
        }
        
        /**
         * @brief Вкл/Выкл эффект.
         */
        void setEffectEnabled(int index, bool enabled)
        {
            if (index >= 0 && index < static_cast<int>(slots.size()))
            {
                slots[index].enabled = enabled;
            }
        }
        
        bool isEffectEnabled(int index) const
        {
            if (index >= 0 && index < static_cast<int>(slots.size()))
            {
                return slots[index].enabled;
            }
            return false;
        }
        
        /**
         * @brief Фабричный метод для создания эффектов.
         */
        static std::unique_ptr<EffectBase> createEffect(EffectType type)
        {
            switch (type)
            {
                case EffectType::Compressor:
                    return std::make_unique<Compressor>();
                    
                case EffectType::EQ3Band:
                    return std::make_unique<ThreeBandEQ>();
                    
                case EffectType::EQ8Band:
                    return std::make_unique<ParametricEQ>();
                    
                case EffectType::Chorus:
                    return std::make_unique<Chorus>();
                    
                case EffectType::Flanger:
                    return std::make_unique<Flanger>();
                    
                case EffectType::Tremolo:
                    return std::make_unique<Tremolo>();
                    
                case EffectType::Delay:
                    return std::make_unique<MultiTapDelay>();
                    
                case EffectType::Reverb:
                    return std::make_unique<AlgorithmicReverb>();
                    
                case EffectType::Distortion:
                    return std::make_unique<Distortion>();
                    
                case EffectType::Bitcrusher:
                    return std::make_unique<Bitcrusher>();
                    
                case EffectType::TapeSaturation:
                    return std::make_unique<TapeSaturation>();
                    
                case EffectType::StereoWidener:
                    return std::make_unique<StereoWidener>();
                    
                default:
                    return nullptr;
            }
        }
        
    private:
        std::vector<EffectSlot> slots;
        double sampleRate;
        int blockSize;
    };

    /**
     * @brief Конфигурация Send/Return для параллельной обработки.
     */
    struct SendConfig
    {
        juce::String name;
        int destinationSlot = -1; // Индекс слота назначения
        float sendLevel = 0.0f;   // Уровень отправки
        float returnLevel = 1.0f; // Уровень возврата
        bool preFader = true;     // Pre или Post Fader send
        bool enabled = true;
    };

} // namespace Aurora::FX
