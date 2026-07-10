// AuroraSynth Professional VST3 Sampler
// Module: Effects Engine - Distortion & Saturation
// File: AuroraDistortion.h
// Description: Distortion, Tube Saturation, Tape Saturation, Bitcrusher.

#pragma once

#include "AuroraEffectBase.h"
#include "SIMDHelpers.h"

namespace Aurora::FX
{
    /**
     * @brief Многофункциональный дисторшн с различными кривыми клиппинга.
     * 
     * Типы дисторшна:
     * - Soft Clip (плавное насыщение)
     * - Hard Clip (резкое ограничение)
     * - Fold Back (зеркальное отражение)
     * - Sigmoid (S-образная кривая)
     * - Tube (эмуляция лампового насыщения)
     */
    class Distortion : public EffectBase
    {
    public:
        enum class CurveType
        {
            SoftClip,
            HardClip,
            FoldBack,
            Sigmoid,
            Tube,
            Digital,
            Rectify
        };
        
        Distortion()
            : EffectBase("Distortion")
        {
            setupParameters();
        }
        
        void prepareToPlay(double newSampleRate, int samplesPerBlock) override
        {
            EffectBase::prepareToPlay(newSampleRate, samplesPerBlock);
            reset();
        }
        
        void reset() override
        {
            // Дисторшн не требует состояния между сэмплами
        }
        
        void processBlock(juce::AudioBuffer<float>& buffer) override
        {
            const int numChannels = buffer.getNumChannels();
            const int numSamples = buffer.getNumSamples();
            
            if (numSamples == 0) return;
            
            const float drive = getParameter("drive")->getPhysicalValue(); // 1-100
            const float mix = getParameter("mix")->getPhysicalValue(); // 0-1
            const float tone = getParameter("tone")->getPhysicalValue(); // 0-1 (lowpass после дисторшна)
            const int curveType = static_cast<int>(getParameter("curve")->getPhysicalValue());
            const float outputLevel = getParameter("output")->getPhysicalValue(); // -24 to +24 dB
            
            const float gainLin = drive;
            const float outGain = juce::Decibels::decibelsToGain(outputLevel);
            
            for (int ch = 0; ch < numChannels; ++ch)
            {
                float* data = buffer.getWritePointer(ch);
                float filterState = 0.0f;
                
                for (int sample = 0; sample < numSamples; ++sample)
                {
                    const float input = data[sample];
                    
                    // Pre-gain
                    const float driven = input * gainLin;
                    
                    // Применяем кривую дисторшна
                    float distorted = applyCurve(driven, static_cast<CurveType>(curveType));
                    
                    // Tone control (простой lowpass)
                    const float alpha = tone; // 0=dark, 1=bright
                    distorted = alpha * distorted + (1.0f - alpha) * filterState;
                    filterState = distorted;
                    
                    // Output gain и mix
                    data[sample] = input * (1.0f - mix) + distorted * outGain * mix;
                }
            }
        }
        
    private:
        inline float applyCurve(float x, CurveType type) const noexcept
        {
            switch (type)
            {
                case CurveType::SoftClip:
                {
                    // Плавное насыщение через tanh
                    return std::tanh(x);
                }
                    
                case CurveType::HardClip:
                {
                    // Резкое ограничение
                    return juce::jlimit(-1.0f, 1.0f, x);
                }
                    
                case CurveType::FoldBack:
                {
                    // Зеркальное отражение при превышении
                    if (x > 1.0f) return 2.0f - x;
                    if (x < -1.0f) return -2.0f - x;
                    return x;
                }
                    
                case CurveType::Sigmoid:
                {
                    // S-образная кривая
                    return x / (1.0f + std::abs(x));
                }
                    
                case CurveType::Tube:
                {
                    // Эмуляция лампового насыщения (полиномиальная аппроксимация)
                    const float x2 = x * x;
                    const float x3 = x2 * x;
                    
                    if (x > 0.0f)
                    {
                        return (x > 1.0f) ? (2.0f/3.0f) : (x - x3/3.0f);
                    }
                    else
                    {
                        return (x < -1.0f) ? (-2.0f/3.0f) : (x - x3/3.0f);
                    }
                }
                    
                case CurveType::Digital:
                {
                    // Цифровой дисторшн с гармониками
                    return std::sin(x);
                }
                    
                case CurveType::Rectify:
                {
                    // Полуволновое выпрямление
                    return (x > 0.0f) ? x : 0.0f;
                }
                    
                default:
                    return x;
            }
        }
        
        void setupParameters()
        {
            addParameter({
                "drive", "Drive", ParameterType::Float,
                1.0f, 100.0f, 10.0f, ""
            });
            
            addParameter({
                "curve", "Curve", ParameterType::Int,
                0.0f, 6.0f, 0.0f, "", true,
                {"Soft", "Hard", "Fold", "Sigm", "Tube", "Digit", "Rect"}
            });
            
            addParameter({
                "tone", "Tone", ParameterType::Float,
                0.0f, 1.0f, 0.5f, ""
            });
            
            addParameter({
                "mix", "Mix", ParameterType::Float,
                0.0f, 1.0f, 0.5f, ""
            });
            
            addParameter({
                "output", "Output", ParameterType::Float,
                -24.0f, 24.0f, 0.0f, "dB"
            });
        }
    };

    /**
     * @brief Эмуляция ленточного насыщения (Tape Saturation).
     * 
     * Моделирует нелинейности магнитной ленты:
     * - Мягкое насыщение на высоких уровнях
     * - Компрессия пиков
     * - Добавление четных гармоник
     * - HF loss на высоких уровнях записи
     */
    class TapeSaturation : public EffectBase
    {
    public:
        TapeSaturation()
            : EffectBase("Tape Saturation")
        {
            setupParameters();
        }
        
        void prepareToPlay(double newSampleRate, int samplesPerBlock) override
        {
            EffectBase::prepareToPlay(newSampleRate, samplesPerBlock);
            
            // Инициализация фильтра для HF loss
            hfCoeff = 0.9f;
            for (int ch = 0; ch < 2; ++ch)
                hfState[ch] = 0.0f;
        }
        
        void reset() override
        {
            for (int ch = 0; ch < 2; ++ch)
                hfState[ch] = 0.0f;
        }
        
        void processBlock(juce::AudioBuffer<float>& buffer) override
        {
            const int numChannels = juce::jmin(2, buffer.getNumChannels());
            const int numSamples = buffer.getNumSamples();
            
            if (numSamples == 0) return;
            
            const float inputGain = getParameter("input")->getPhysicalValue(); // 0-20 dB
            const float saturation = getParameter("saturation")->getPhysicalValue(); // 0-100 %
            const float hfLoss = getParameter("hfLoss")->getPhysicalValue(); // 0-100 %
            const float outputLevel = getParameter("output")->getPhysicalValue(); // -24 to +24 dB
            
            const float inGainLin = juce::Decibels::decibelsToGain(inputGain);
            const float outGainLin = juce::Decibels::decibelsToGain(outputLevel);
            const float satAmount = saturation * 0.01f;
            
            // Коэффициент фильтра для HF loss зависит от настройки
            const float baseHFCoeff = 1.0f - (hfLoss * 0.01f * 0.9f);
            
            for (int ch = 0; ch < numChannels; ++ch)
            {
                float* data = buffer.getWritePointer(ch);
                
                for (int sample = 0; sample < numSamples; ++sample)
                {
                    float signal = data[sample] * inGainLin;
                    
                    // Tape saturation curve (эмуляция магнитной характеристики)
                    // Используем функцию Ланжевена или полиномиальную аппроксимацию
                    const float absSignal = std::abs(signal);
                    float saturated;
                    
                    if (absSignal < 1.0f)
                    {
                        // Линейная зона с мягким переходом
                        saturated = signal * (1.0f - satAmount * 0.3f * absSignal);
                    }
                    else
                    {
                        // Насыщение
                        const float sign = (signal >= 0.0f) ? 1.0f : -1.0f;
                        saturated = sign * (1.0f + satAmount * std::log(absSignal));
                    }
                    
                    // HF loss (частотно-зависимое затухание на высоких уровнях)
                    const float dynamicHFCoeff = juce::jmap(absSignal, 0.0f, 2.0f, 1.0f, baseHFCoeff);
                    hfState[ch] = dynamicHFCoeff * hfState[ch] + (1.0f - dynamicHFCoeff) * saturated;
                    saturated = saturated * (1.0f - hfLoss * 0.01f) + hfState[ch] * (hfLoss * 0.01f);
                    
                    data[sample] = saturated * outGainLin;
                }
            }
        }
        
    private:
        float hfCoeff;
        std::array<float, 2> hfState;
        
        void setupParameters()
        {
            addParameter({
                "input", "Input Gain", ParameterType::Float,
                0.0f, 20.0f, 6.0f, "dB"
            });
            
            addParameter({
                "saturation", "Saturation", ParameterType::Float,
                0.0f, 100.0f, 50.0f, "%"
            });
            
            addParameter({
                "hfLoss", "HF Loss", ParameterType::Float,
                0.0f, 100.0f, 20.0f, "%"
            });
            
            addParameter({
                "output", "Output", ParameterType::Float,
                -24.0f, 24.0f, -6.0f, "dB"
            });
        }
    };

    /**
     * @brief Биткрашер и дециматор для лоу-фай эффектов.
     * 
     * Параметры:
     * - Bit Depth: уменьшение разрядности (1-24 bit)
     * - Sample Rate: децимация (1x-100x reduction)
     * - Mix: баланс обработанного сигнала
     */
    class Bitcrusher : public EffectBase
    {
    public:
        Bitcrusher()
            : EffectBase("Bitcrusher")
        {
            setupParameters();
        }
        
        void prepareToPlay(double newSampleRate, int samplesPerBlock) override
        {
            EffectBase::prepareToPlay(newSampleRate, samplesPerBlock);
            sampleCounter = 0;
            lastValue[0] = lastValue[1] = 0.0f;
        }
        
        void reset() override
        {
            sampleCounter = 0;
            lastValue[0] = lastValue[1] = 0.0f;
        }
        
        void processBlock(juce::AudioBuffer<float>& buffer) override
        {
            const int numChannels = juce::jmin(2, buffer.getNumChannels());
            const int numSamples = buffer.getNumSamples();
            
            if (numSamples == 0) return;
            
            const float bitDepth = getParameter("bitDepth")->getPhysicalValue(); // 1-24
            const float decimation = getParameter("decimation")->getPhysicalValue(); // 1-100
            const float mix = getParameter("mix")->getPhysicalValue();
            
            const int bits = static_cast<int>(bitDepth);
            const int decimateSteps = static_cast<int>(decimation);
            
            // Вычисляем шаг квантования
            const float quantStep = 1.0f / static_cast<float>(1 << bits);
            
            for (int ch = 0; ch < numChannels; ++ch)
            {
                float* data = buffer.getWritePointer(ch);
                
                for (int sample = 0; sample < numSamples; ++sample)
                {
                    const float original = data[sample];
                    float processed = original;
                    
                    // Децимация (держим последнее значение)
                    if (sampleCounter % decimateSteps == 0)
                    {
                        // Биткрашинг
                        processed = std::round(processed / quantStep) * quantStep;
                        
                        // Клиппинг в диапазон [-1, 1]
                        processed = juce::jlimit(-1.0f, 1.0f, processed);
                        
                        lastValue[ch] = processed;
                    }
                    else
                    {
                        processed = lastValue[ch];
                    }
                    
                    sampleCounter++;
                    
                    data[sample] = original * (1.0f - mix) + processed * mix;
                }
            }
            
            sampleCounter %= decimateSteps;
        }
        
    private:
        int sampleCounter;
        std::array<float, 2> lastValue;
        
        void setupParameters()
        {
            addParameter({
                "bitDepth", "Bit Depth", ParameterType::Float,
                1.0f, 24.0f, 8.0f, "bit", true
            });
            
            addParameter({
                "decimation", "Decimation", ParameterType::Float,
                1.0f, 100.0f, 1.0f, "x", true
            });
            
            addParameter({
                "mix", "Mix", ParameterType::Float,
                0.0f, 1.0f, 1.0f, ""
            });
        }
    };

} // namespace Aurora::FX
