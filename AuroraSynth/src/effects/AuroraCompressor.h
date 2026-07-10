// AuroraSynth Professional VST3 Sampler
// Module: Effects Engine - Dynamics Processor
// File: AuroraCompressor.h
// Description: Компрессор с RMS/Peak детектированием, Lookahead и авто-гейном.

#pragma once

#include "AuroraEffectBase.h"
#include "SIMDHelpers.h"
#include <array>

namespace Aurora::FX
{
    /**
     * @brief Профессиональный компрессор с поддержкой RMS и Peak детектирования.
     * 
     * Особенности:
     * - Режимы RMS и Peak детектирования
     * - Lookahead до 10ms для предотвращения клиппинга
     * - Auto Makeup Gain
     * - Sidechain вход (через обработку отдельного буфера)
     * - Soft/Hard Knee
     * - Stereo Link (Mid/Side или L/R)
     * 
     * Математика:
     * - Detector: y[n] = alpha * x[n]^2 + (1-alpha) * y[n-1] для RMS
     * - Gain Computer: G = 1 - (1 - 1/R) * max(0, (L - T)) / (K + |L - T|)
     *   где L = уровень, T = порог, R = ratio, K = ширина knee
     * - Ballistics: атака/релиз через однополюсный фильтр
     */
    class Compressor : public EffectBase
    {
    public:
        // Параметры IDs
        static constexpr const char* PARAM_THRESHOLD = "threshold";
        static constexpr const char* PARAM_RATIO = "ratio";
        static constexpr const char* PARAM_ATTACK = "attack";
        static constexpr const char* PARAM_RELEASE = "release";
        static constexpr const char* PARAM_KNEE = "knee";
        static constexpr const char* PARAM_MAKEUP = "makeup";
        static constexpr const char* PARAM_DETECTOR = "detector";
        static constexpr const char* PARAM_STEREO_LINK = "stereoLink";
        
        Compressor()
            : EffectBase("Compressor")
            , lookaheadSamples(0)
            , detectorMode(DetectorMode::RMS)
            , stereoLinkMode(StereoLinkMode::MidSide)
        {
            setupParameters();
        }
        
        void prepareToPlay(double newSampleRate, int samplesPerBlock) override
        {
            EffectBase::prepareToPlay(newSampleRate, samplesPerBlock);
            
            // Вычисляем максимальный lookahead (10ms)
            maxLookaheadSamples = static_cast<int>(newSampleRate * 0.01);
            lookaheadSamples = maxLookaheadSamples;
            
            // Выделяем буферы для lookahead
            for (int ch = 0; ch < 2; ++ch)
            {
                inputBuffer[ch].resize(maxLookaheadSamples + samplesPerBlock);
                gainBuffer[ch].resize(samplesPerBlock);
            }
            
            // Инициализируем состояния детекторов
            for (int ch = 0; ch < 2; ++ch)
            {
                envelopeState[ch] = 0.0f;
                peakHold[ch] = 0.0f;
            }
            
            readIdx = 0;
            writeIdx = 0;
            
            reset();
        }
        
        void reset() override
        {
            // Очистка буферов
            for (int ch = 0; ch < 2; ++ch)
            {
                std::fill(inputBuffer[ch].begin(), inputBuffer[ch].end(), 0.0f);
                std::fill(gainBuffer[ch].begin(), gainBuffer[ch].end(), 1.0f);
            }
            
            envelopeState[0] = envelopeState[1] = 0.0f;
            peakHold[0] = peakHold[1] = 0.0f;
            
            readIdx = 0;
            writeIdx = lookaheadSamples;
        }
        
        void processBlock(juce::AudioBuffer<float>& buffer) override
        {
            const int numChannels = buffer.getNumChannels();
            const int numSamples = buffer.getNumSamples();
            
            if (numSamples == 0) return;
            
            // Получаем параметры (с учетом автоматизации)
            const float thresholdDB = getParameter(PARAM_THRESHOLD)->getPhysicalValue();
            const float ratio = getParameter(PARAM_RATIO)->getPhysicalValue();
            const float attackTime = getParameter(PARAM_ATTACK)->getPhysicalValue(); // ms
            const float releaseTime = getParameter(PARAM_RELEASE)->getPhysicalValue(); // ms
            const float kneeWidth = getParameter(PARAM_KNEE)->getPhysicalValue(); // dB
            const float makeupGainDB = getParameter(PARAM_MAKEUP)->getPhysicalValue();
            const int detectorModeParam = static_cast<int>(getParameter(PARAM_DETECTOR)->getPhysicalValue());
            const int stereoLinkParam = static_cast<int>(getParameter(PARAM_STEREO_LINK)->getPhysicalValue());
            
            detectorMode = (detectorModeParam == 0) ? DetectorMode::RMS : DetectorMode::Peak;
            stereoLinkMode = (stereoLinkParam == 0) ? StereoLinkMode::MidSide : StereoLinkMode::LeftRight;
            
            // Вычисляем коэффициенты фильтров
            const float attackCoeff = computeFilterCoeff(attackTime);
            const float releaseCoeff = computeFilterCoeff(releaseTime);
            
            // Конвертируем порог в линейный
            const float thresholdLin = juce::Decibels::decibelsToGain(thresholdDB);
            const float kneeHalf = kneeWidth * 0.5f;
            const float makeupLin = juce::Decibels::decibelsToGain(makeupGainDB);
            
            // Обработка по каналам
            const float* channelData[2];
            float* outputData[2];
            
            for (int ch = 0; ch < juce::jmin(2, numChannels); ++ch)
            {
                channelData[ch] = buffer.getReadPointer(ch);
                outputData[ch] = buffer.getWritePointer(ch);
            }
            
            // Если моно, дублируем первый канал
            if (numChannels == 1)
            {
                channelData[1] = channelData[0];
                outputData[1] = outputData[0];
            }
            
            // Основной цикл обработки с lookahead
            for (int sample = 0; sample < numSamples; ++sample)
            {
                // Записываем новые сэмплы в буфер задержки
                for (int ch = 0; ch < 2; ++ch)
                {
                    inputBuffer[ch][writeIdx + sample] = channelData[ch][sample];
                }
                
                // Детектирование уровня (для стерео линка используем Mid сигнал)
                float midSignal = 0.5f * (inputBuffer[0][writeIdx + sample] + 
                                          inputBuffer[1][writeIdx + sample]);
                float sideSignal = 0.5f * (inputBuffer[0][writeIdx + sample] - 
                                           inputBuffer[1][writeIdx + sample]);
                
                float detectorInput = 0.0f;
                
                if (stereoLinkMode == StereoLinkMode::MidSide)
                {
                    // Используем Mid для детектирования
                    detectorInput = std::abs(midSignal);
                }
                else
                {
                    // Max of L/R
                    detectorInput = juce::jmax(std::abs(inputBuffer[0][writeIdx + sample]),
                                               std::abs(inputBuffer[1][writeIdx + sample]));
                }
                
                // Детектор огибающей
                float detectedLevel = detectLevel(detectorInput, attackCoeff, releaseCoeff);
                
                // Вычисление gain reduction
                float gainReduction = computeGainReduction(detectedLevel, thresholdLin, ratio, kneeHalf);
                
                // Применяем gain reduction к обоим каналам (или раздельно для LR link)
                for (int ch = 0; ch < juce::jmin(2, numChannels); ++ch)
                {
                    float channelLevel = std::abs(inputBuffer[ch][writeIdx + sample]);
                    
                    if (stereoLinkMode == StereoLinkMode::LeftRight)
                    {
                        // Раздельное детектирование для каждого канала
                        float chDetected = detectLevel(channelLevel, attackCoeff, releaseCoeff, ch);
                        gainReduction = computeGainReduction(chDetected, thresholdLin, ratio, kneeHalf);
                    }
                    
                    float appliedGain = gainReduction * makeupLin;
                    outputData[ch][sample] = inputBuffer[ch][readIdx + sample] * appliedGain;
                }
                
                readIdx++;
            }
            
            // Сдвиг индексов
            writeIdx += numSamples;
            readIdx += numSamples;
            
            // Циклический буфер (если достигли конца)
            if (writeIdx >= static_cast<int>(inputBuffer[0].size()))
            {
                wrapBuffers();
            }
        }
        
    private:
        enum class DetectorMode { RMS, Peak };
        enum class StereoLinkMode { MidSide, LeftRight };
        
        void setupParameters()
        {
            // Threshold: -60dB to 0dB
            addParameter({
                PARAM_THRESHOLD, "Threshold", ParameterType::Float,
                -60.0f, 0.0f, -20.0f, "dB"
            });
            
            // Ratio: 1:1 to 20:1
            addParameter({
                PARAM_RATIO, "Ratio", ParameterType::Float,
                1.0f, 20.0f, 4.0f, ":1"
            });
            
            // Attack: 0.1ms to 100ms
            addParameter({
                PARAM_ATTACK, "Attack", ParameterType::Float,
                0.1f, 100.0f, 10.0f, "ms"
            });
            
            // Release: 10ms to 2000ms
            addParameter({
                PARAM_RELEASE, "Release", ParameterType::Float,
                10.0f, 2000.0f, 100.0f, "ms"
            });
            
            // Knee: 0dB (hard) to 12dB (soft)
            addParameter({
                PARAM_KNEE, "Knee", ParameterType::Float,
                0.0f, 12.0f, 3.0f, "dB"
            });
            
            // Makeup Gain: 0dB to 24dB
            addParameter({
                PARAM_MAKEUP, "Makeup", ParameterType::Float,
                0.0f, 24.0f, 0.0f, "dB"
            });
            
            // Detector Mode: 0=RMS, 1=Peak
            addParameter({
                PARAM_DETECTOR, "Detector", ParameterType::Int,
                0.0f, 1.0f, 0.0f, "", true
            });
            
            // Stereo Link: 0=Mid/Side, 1=L/R
            addParameter({
                PARAM_STEREO_LINK, "Stereo Link", ParameterType::Int,
                0.0f, 1.0f, 0.0f, "", true
            });
        }
        
        inline float computeFilterCoeff(float timeMs) const noexcept
        {
            // tau = time / (sampleRate / 1000)
            // coeff = exp(-1 / tau)
            const float tau = timeMs / (static_cast<float>(sampleRate) / 1000.0f);
            if (tau <= 0.0f) return 0.0f;
            return std::exp(-1.0f / tau);
        }
        
        inline float detectLevel(float input, float attackCoeff, float releaseCoeff, int channel = 0) noexcept
        {
            if (detectorMode == DetectorMode::Peak)
            {
                // Peak detector с быстрым зарядом и медленным разрядом
                if (input > envelopeState[channel])
                {
                    envelopeState[channel] = input;
                }
                else
                {
                    envelopeState[channel] = envelopeState[channel] * releaseCoeff + 
                                            input * (1.0f - releaseCoeff);
                }
            }
            else
            {
                // RMS detector
                const float square = input * input;
                
                // Атака быстрее для RMS
                float coeff = (square > envelopeState[channel]) ? attackCoeff : releaseCoeff;
                
                envelopeState[channel] = envelopeState[channel] * coeff + square * (1.0f - coeff);
            }
            
            return std::sqrt(juce::jmax(1e-10f, envelopeState[channel]));
        }
        
        inline float computeGainReduction(float level, float threshold, float ratio, float kneeHalf) const noexcept
        {
            // Конвертируем в dB
            float levelDB = juce::Decibels::gainToDecibels(level, -100.0f);
            
            // Вычисление gain reduction с knee
            float gainReductionDB = 0.0f;
            
            if (kneeHalf > 0.0f && std::abs(levelDB - threshold) < kneeHalf)
            {
                // Soft knee: плавный переход
                float x = (levelDB - threshold + kneeHalf) / (2.0f * kneeHalf);
                float curve = ratio > 1.0f ? (1.0f - 1.0f/ratio) : 0.0f;
                gainReductionDB = -curve * kneeHalf * x * x;
            }
            else if (levelDB > threshold)
            {
                // Hard compression выше порога
                gainReductionDB = (threshold - levelDB) * (1.0f - 1.0f/ratio);
            }
            
            return juce::Decibels::decibelsToGain(gainReductionDB);
        }
        
        void wrapBuffers()
        {
            const int bufferSize = static_cast<int>(inputBuffer[0].size());
            const int keepSamples = maxLookaheadSamples + blockSize;
            
            for (int ch = 0; ch < 2; ++ch)
            {
                // Сдвигаем последние keepSamples в начало
                std::memmove(inputBuffer[ch].data(),
                            inputBuffer[ch].data() + bufferSize - keepSamples,
                            keepSamples * sizeof(float));
            }
            
            writeIdx = keepSamples;
            readIdx = 0;
        }
        
        std::array<std::vector<float>, 2> inputBuffer;
        std::array<std::vector<float>, 2> gainBuffer;
        std::array<float, 2> envelopeState;
        std::array<float, 2> peakHold;
        
        int maxLookaheadSamples;
        int lookaheadSamples;
        int writeIdx;
        int readIdx;
        
        DetectorMode detectorMode;
        StereoLinkMode stereoLinkMode;
    };

} // namespace Aurora::FX
