// AuroraSynth Professional VST3 Sampler
// Module: Effects Engine - Modulation & Distortion
// File: AuroraModulation.h
// Description: Chorus, Flanger, Phaser, Auto Pan, Tremolo.

#pragma once

#include "AuroraEffectBase.h"
#include "SIMDHelpers.h"
#include <array>

namespace Aurora::FX
{
    /**
     * @brief Хорус эффект с LFO модуляцией задержки.
     * 
     * Принцип работы:
     * - Сигнал задерживается на 15-35ms
     * - Время задержки модулируется LFO (синус/треугольник)
     * - Модулированный сигнал смешивается с оригиналом
     * 
     * Параметры:
     * - Rate: скорость LFO (0.1-10 Hz)
     * - Depth: глубина модуляции задержки
     * - Mix: баланс сухого и обработанного сигнала
     * - Voices: количество голосов (1-4)
     */
    class Chorus : public EffectBase
    {
    public:
        static constexpr int MAX_VOICES = 4;
        static constexpr float MAX_DELAY_MS = 35.0f;
        
        Chorus()
            : EffectBase("Chorus")
            , writeIndex(0)
        {
            setupParameters();
        }
        
        void prepareToPlay(double newSampleRate, int samplesPerBlock) override
        {
            EffectBase::prepareToPlay(newSampleRate, samplesPerBlock);
            
            maxDelaySamples = static_cast<int>(newSampleRate * MAX_DELAY_MS / 1000.0);
            bufferSamples = maxDelaySamples + samplesPerBlock + 16; // +запас для интерполяции
            
            for (int ch = 0; ch < 2; ++ch)
            {
                delayBuffer[ch].resize(bufferSamples);
                std::fill(delayBuffer[ch].begin(), delayBuffer[ch].end(), 0.0f);
                
                lfoPhase[ch] = 0.0f;
            }
            
            reset();
        }
        
        void reset() override
        {
            for (int ch = 0; ch < 2; ++ch)
            {
                std::fill(delayBuffer[ch].begin(), delayBuffer[ch].end(), 0.0f);
                lfoPhase[ch] = 0.0f;
            }
            writeIndex = 0;
        }
        
        void processBlock(juce::AudioBuffer<float>& buffer) override
        {
            const int numChannels = juce::jmin(2, buffer.getNumChannels());
            const int numSamples = buffer.getNumSamples();
            
            if (numSamples == 0) return;
            
            const float rate = getParameter("rate")->getPhysicalValue(); // Hz
            const float depth = getParameter("depth")->getPhysicalValue(); // ms
            const float mix = getParameter("mix")->getPhysicalValue(); // 0-1
            const int voices = static_cast<int>(getParameter("voices")->getPhysicalValue());
            const float baseDelay = getParameter("baseDelay")->getPhysicalValue(); // ms
            
            const float baseDelaySamples = baseDelay * sampleRate / 1000.0f;
            const float depthSamples = depth * sampleRate / 1000.0f;
            
            for (int ch = 0; ch < numChannels; ++ch)
            {
                const float* inputData = buffer.getReadPointer(ch);
                float* outputData = buffer.getWritePointer(ch);
                
                // LFO частота с небольшим детюном для каждого канала
                const float channelRate = rate * (ch == 0 ? 1.0f : 1.05f);
                
                for (int sample = 0; sample < numSamples; ++sample)
                {
                    const float input = inputData[sample];
                    
                    // Запись в буфер задержки
                    delayBuffer[ch][writeIndex] = input;
                    
                    // Вычисление времени задержки через LFO
                    float totalDelay = baseDelaySamples;
                    float voiceSum = 0.0f;
                    
                    for (int v = 0; v < voices; ++v)
                    {
                        // LFO для каждого голоса со своей фазой
                        const float voicePhase = lfoPhase[ch] + (v * juce::MathConstants<float>::twoPi / voices);
                        const float lfoValue = std::sin(voicePhase);
                        
                        float delayTime = baseDelaySamples + lfoValue * depthSamples * (v + 1) * 0.5f;
                        delayTime = juce::jlimit(1.0f, static_cast<float>(maxDelaySamples), delayTime);
                        
                        // Чтение с интерполяцией
                        float delayed = readWithInterpolation(ch, delayTime);
                        voiceSum += delayed;
                    }
                    
                    voiceSum /= static_cast<float>(voices);
                    
                    // Mix dry/wet
                    outputData[sample] = input * (1.0f - mix) + voiceSum * mix;
                    
                    // Обновление LFO фазы
                    lfoPhase[ch] += juce::MathConstants<float>::twoPi * channelRate / sampleRate;
                    if (lfoPhase[ch] > juce::MathConstants<float>::twoPi)
                        lfoPhase[ch] -= juce::MathConstants<float>::twoPi;
                }
            }
            
            // Обновление индекса записи
            writeIndex = (writeIndex + numSamples) % bufferSamples;
        }
        
    private:
        inline float readWithInterpolation(int channel, float delayTime) noexcept
        {
            int readIdx = writeIndex - static_cast<int>(delayTime);
            if (readIdx < 0) readIdx += bufferSamples;
            
            // Линейная интерполяция
            float frac = delayTime - std::floor(delayTime);
            int idx1 = readIdx;
            int idx2 = (readIdx - 1 + bufferSamples) % bufferSamples;
            
            return delayBuffer[channel][idx1] * (1.0f - frac) + delayBuffer[channel][idx2] * frac;
        }
        
        void setupParameters()
        {
            addParameter({
                "rate", "Rate", ParameterType::Float,
                0.1f, 10.0f, 0.5f, "Hz"
            });
            
            addParameter({
                "depth", "Depth", ParameterType::Float,
                0.1f, 20.0f, 10.0f, "ms"
            });
            
            addParameter({
                "mix", "Mix", ParameterType::Float,
                0.0f, 1.0f, 0.5f, ""
            });
            
            addParameter({
                "voices", "Voices", ParameterType::Int,
                1.0f, 4.0f, 2.0f, "", true
            });
            
            addParameter({
                "baseDelay", "Base Delay", ParameterType::Float,
                10.0f, 30.0f, 20.0f, "ms"
            });
        }
        
        std::array<std::vector<float>, 2> delayBuffer;
        std::array<float, 2> lfoPhase;
        int writeIndex;
        int maxDelaySamples;
        int bufferSamples;
    };

    /**
     * @brief Фленджер эффект с обратной связью.
     * 
     * Отличия от хоруса:
     * - Меньшее время задержки (0.5-10ms)
     * - Обратная связь (feedback) для резонанса
     * - Более выраженная модуляция
     */
    class Flanger : public EffectBase
    {
    public:
        static constexpr float MAX_DELAY_MS = 10.0f;
        
        Flanger()
            : EffectBase("Flanger")
            , writeIndex(0)
        {
            setupParameters();
        }
        
        void prepareToPlay(double newSampleRate, int samplesPerBlock) override
        {
            EffectBase::prepareToPlay(newSampleRate, samplesPerBlock);
            
            maxDelaySamples = static_cast<int>(newSampleRate * MAX_DELAY_MS / 1000.0);
            bufferSamples = maxDelaySamples + samplesPerBlock + 16;
            
            for (int ch = 0; ch < 2; ++ch)
            {
                delayBuffer[ch].resize(bufferSamples);
                feedbackState[ch] = 0.0f;
                lfoPhase[ch] = 0.0f;
                std::fill(delayBuffer[ch].begin(), delayBuffer[ch].end(), 0.0f);
            }
            
            reset();
        }
        
        void reset() override
        {
            for (int ch = 0; ch < 2; ++ch)
            {
                std::fill(delayBuffer[ch].begin(), delayBuffer[ch].end(), 0.0f);
                feedbackState[ch] = 0.0f;
                lfoPhase[ch] = 0.0f;
            }
            writeIndex = 0;
        }
        
        void processBlock(juce::AudioBuffer<float>& buffer) override
        {
            const int numChannels = juce::jmin(2, buffer.getNumChannels());
            const int numSamples = buffer.getNumSamples();
            
            if (numSamples == 0) return;
            
            const float rate = getParameter("rate")->getPhysicalValue();
            const float depth = getParameter("depth")->getPhysicalValue();
            const float feedback = getParameter("feedback")->getPhysicalValue(); // -80% to +80%
            const float mix = getParameter("mix")->getPhysicalValue();
            
            const float baseDelaySamples = 2.0f * sampleRate / 1000.0f; // 2ms база
            const float depthSamples = depth * sampleRate / 1000.0f;
            
            for (int ch = 0; ch < numChannels; ++ch)
            {
                const float* inputData = buffer.getReadPointer(ch);
                float* outputData = buffer.getWritePointer(ch);
                
                for (int sample = 0; sample < numSamples; ++sample)
                {
                    float input = inputData[sample];
                    
                    // Добавляем feedback ко входу
                    input += feedbackState[ch] * feedback;
                    
                    // Запись в буфер
                    delayBuffer[ch][writeIndex] = input;
                    
                    // LFO модуляция
                    const float lfoValue = std::sin(lfoPhase[ch]);
                    float delayTime = baseDelaySamples + lfoValue * depthSamples;
                    delayTime = juce::jlimit(0.5f, static_cast<float>(maxDelaySamples), delayTime);
                    
                    // Чтение с интерполяцией
                    float delayed = readWithInterpolation(ch, delayTime);
                    
                    // Обновление feedback
                    feedbackState[ch] = delayed;
                    
                    // Mix
                    outputData[sample] = input * (1.0f - mix) + delayed * mix;
                    
                    // LFO шаг
                    lfoPhase[ch] += juce::MathConstants<float>::twoPi * rate / sampleRate;
                    if (lfoPhase[ch] > juce::MathConstants<float>::twoPi)
                        lfoPhase[ch] -= juce::MathConstants<float>::twoPi;
                }
            }
            
            writeIndex = (writeIndex + numSamples) % bufferSamples;
        }
        
    private:
        inline float readWithInterpolation(int channel, float delayTime) noexcept
        {
            int readIdx = writeIndex - static_cast<int>(delayTime);
            if (readIdx < 0) readIdx += bufferSamples;
            
            float frac = delayTime - std::floor(delayTime);
            int idx1 = readIdx;
            int idx2 = (readIdx - 1 + bufferSamples) % bufferSamples;
            
            return delayBuffer[channel][idx1] * (1.0f - frac) + delayBuffer[channel][idx2] * frac;
        }
        
        void setupParameters()
        {
            addParameter({
                "rate", "Rate", ParameterType::Float,
                0.1f, 20.0f, 0.5f, "Hz"
            });
            
            addParameter({
                "depth", "Depth", ParameterType::Float,
                0.5f, 10.0f, 5.0f, "ms"
            });
            
            addParameter({
                "feedback", "Feedback", ParameterType::Float,
                -0.8f, 0.8f, 0.0f, ""
            });
            
            addParameter({
                "mix", "Mix", ParameterType::Float,
                0.0f, 1.0f, 0.5f, ""
            });
        }
        
        std::array<std::vector<float>, 2> delayBuffer;
        std::array<float, 2> feedbackState;
        std::array<float, 2> lfoPhase;
        int writeIndex;
        int maxDelaySamples;
        int bufferSamples;
    };

    /**
     * @brief Тремоло эффект (амплитудная модуляция).
     * 
     * Простая модуляция громкости через LFO.
     */
    class Tremolo : public EffectBase
    {
    public:
        Tremolo()
            : EffectBase("Tremolo")
        {
            setupParameters();
        }
        
        void prepareToPlay(double newSampleRate, int samplesPerBlock) override
        {
            EffectBase::prepareToPlay(newSampleRate, samplesPerBlock);
            lfoPhase = 0.0f;
        }
        
        void reset() override
        {
            lfoPhase = 0.0f;
        }
        
        void processBlock(juce::AudioBuffer<float>& buffer) override
        {
            const int numChannels = buffer.getNumChannels();
            const int numSamples = buffer.getNumSamples();
            
            if (numSamples == 0) return;
            
            const float rate = getParameter("rate")->getPhysicalValue();
            const float depth = getParameter("depth")->getPhysicalValue();
            const float shape = getParameter("shape")->getPhysicalValue(); // 0=sine, 1=triangle
            
            for (int ch = 0; ch < numChannels; ++ch)
            {
                float* data = buffer.getWritePointer(ch);
                
                for (int sample = 0; sample < numSamples; ++sample)
                {
                    float lfoValue;
                    
                    if (shape < 0.5f)
                    {
                        // Sine
                        lfoValue = 0.5f * (1.0f + std::sin(lfoPhase));
                    }
                    else
                    {
                        // Triangle
                        lfoValue = std::abs(2.0f * (lfoPhase / juce::MathConstants<float>::twoPi - 
                                   std::floor(lfoPhase / juce::MathConstants<float>::twoPi + 0.5f)));
                    }
                    
                    float modulation = 1.0f - depth * lfoValue;
                    data[sample] *= modulation;
                    
                    lfoPhase += juce::MathConstants<float>::twoPi * rate / sampleRate;
                    if (lfoPhase > juce::MathConstants<float>::twoPi)
                        lfoPhase -= juce::MathConstants<float>::twoPi;
                }
            }
        }
        
    private:
        float lfoPhase;
        
        void setupParameters()
        {
            addParameter({
                "rate", "Rate", ParameterType::Float,
                0.1f, 20.0f, 4.0f, "Hz"
            });
            
            addParameter({
                "depth", "Depth", ParameterType::Float,
                0.0f, 1.0f, 0.5f, ""
            });
            
            addParameter({
                "shape", "Shape", ParameterType::Float,
                0.0f, 1.0f, 0.0f, ""
            });
        }
    };

} // namespace Aurora::FX
