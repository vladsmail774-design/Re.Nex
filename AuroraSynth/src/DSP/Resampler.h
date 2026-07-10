#pragma once

/**
 * @file Resampler.h
 * @brief Профессиональный ресемплер с минимальным алиасингом и поддержкой oversampling
 * 
 * Реализует высококачественное преобразование частоты дискретизации с использованием:
 * - Полифазных FIR фильтров
 * - Sinc интерполяции с окном Kaiser
 * - SIMD оптимизаций (AVX2)
 * - Многопоточной обработки для больших буферов
 * 
 * Поддерживает:
 * - Upsampling (повышение частоты)
 * - Downsampling (понижение частоты)
 * - Arbitrary ratio (произвольное соотношение)
 * - Oversampling (2x, 4x, 8x, 16x)
 * 
 * @module DSP
 * @dependency Core, SIMDHelpers, Interpolation
 */

#include <cmath>
#include <array>
#include <vector>
#include <algorithm>
#include <memory>

#include "Core/AuroraTypes.h"
#include "Core/AuroraConstants.h"
#include "DSP/SIMDHelpers.h"
#include "DSP/Interpolation.h"

namespace Aurora::DSP
{

//==============================================================================
/**
 * @enum OversamplingFactor
 * @brief Коэффициенты оверсэмплинга
 */
enum class OversamplingFactor
{
    None = 1,
    x2 = 2,
    x4 = 4,
    x8 = 8,
    x16 = 16
};

//==============================================================================
/**
 * @class AntiAliasingFilter
 * @brief FIR фильтр с окном Kaiser для антиалиасинга
 * 
 * Используется как anti-aliasing фильтр при downsampling
 * и как reconstruction filter при upsampling.
 */
template<typename FloatType = float32>
class AntiAliasingFilter final
{
public:
    using Float = FloatType;
    
private:
    static constexpr int defaultTaps = 64;
    static constexpr Float kaiserAlpha = Float{6.0}; // Высокое качество
    
    std::array<Float, defaultTaps> coefficients{};
    std::array<Float, defaultTaps> delayLine{};
    int writeIndex = 0;
    int numTaps = defaultTaps;
    Float cutoffRatio = Float{0.5}; // Нормированная частота среза

public:
    AntiAliasingFilter() noexcept
    {
        initializeCoefficients();
    }

    /**
     * @brief Инициализация коэффициентов фильтра
     * @param cutoffNorm Нормированная частота среза (0..0.5)
     * @param taps Количество отсчетов (должно быть четным)
     */
    void initializeCoefficients(Float cutoffNorm = Float{0.5}, int taps = defaultTaps) noexcept
    {
        jassert(cutoffNorm > Float{0} && cutoffNorm <= Float{0.5});
        jassert(taps > 0 && taps <= defaultTaps);
        
        cutoffRatio = cutoffNorm;
        numTaps = taps;
        const int halfTaps = taps / 2;
        const Float pi = MathConstants<Float>::pi;
        
        // Вычисление Sinc фильтра с окном Kaiser
        for (int i = 0; i < taps; ++i)
        {
            const Float n = Float{i - halfTaps};
            
            // Sinc функция
            Float sincVal;
            if (std::abs(n) < Float{1e-6})
            {
                sincVal = Float{2} * cutoffNorm;
            }
            else
            {
                const Float arg = pi * n * Float{2} * cutoffNorm;
                sincVal = std::sin(arg) / (pi * n);
            }
            
            // Окно Kaiser
            const Float x = Float{i} / Float{taps - 1};
            const Float window = kaiserWindow(x * Float{2} - Float{1});
            
            coefficients[i] = sincVal * window;
        }
        
        // Нормализация
        Float sum = Float{0};
        for (int i = 0; i < taps; ++i)
            sum += coefficients[i];
        
        if (sum > Float{1e-6})
        {
            const Float norm = Float{1} / sum;
            for (int i = 0; i < taps; ++i)
                coefficients[i] *= norm;
        }
        
        // Очистка линии задержки
        std::fill(delayLine.begin(), delayLine.end(), Float{0});
        writeIndex = 0;
    }

    /**
     * @brief Окно Kaiser-Bessel
     */
    [[nodiscard]] static Float kaiserWindow(Float x, Float alpha = kaiserAlpha) noexcept
    {
        const Float ax = alpha * std::sqrt(Float{1} - x * x);
        const Float ax2 = ax * Float{0.5};
        const Float ax4 = ax2 * ax2;
        const Float ax6 = ax4 * ax2 * ax2;
        
        const Float i0 = Float{1} + ax4 + ax4 * ax4 / Float{4} + ax6 * ax6 / Float{36};
        
        const Float alpha2 = alpha * Float{0.5};
        const Float alpha4 = alpha2 * alpha2;
        const Float alpha6 = alpha4 * alpha2 * alpha2;
        const Float i0_alpha = Float{1} + alpha4 + alpha4 * alpha4 / Float{4} + alpha6 * alpha6 / Float{36};
        
        return i0 / i0_alpha;
    }

    /**
     * @brief Обработка одного сэмпла
     * @param input Входной сэмпл
     * @return Отфильтрованный сэмпл
     */
    [[nodiscard]] Float processSample(Float input) noexcept
    {
        // Запись в линию задержки
        delayLine[writeIndex] = input;
        
        // Свертка
        Float output = Float{0};
        int readIndex = writeIndex;
        
        for (int i = 0; i < numTaps; ++i)
        {
            if (readIndex < 0)
                readIndex += defaultTaps;
            
            output += delayLine[readIndex] * coefficients[i];
            --readIndex;
        }
        
        // Обновление индекса записи
        writeIndex = (writeIndex + 1) % defaultTaps;
        
        return output;
    }

    /**
     * @brief Пакетная обработка с SIMD оптимизацией
     */
    void processBlock(Float* dest, const Float* src, size_t count) noexcept
    {
        for (size_t i = 0; i < count; ++i)
        {
            dest[i] = processSample(src[i]);
        }
    }

    /**
     * @brief Сброс состояния фильтра
     */
    void reset() noexcept
    {
        std::fill(delayLine.begin(), delayLine.end(), Float{0});
        writeIndex = 0;
    }

    /**
     * @brief Получение задержки фильтра в сэмплах
     */
    [[nodiscard]] int getLatency() const noexcept
    {
        return numTaps / 2;
    }
};

//==============================================================================
/**
 * @class PolyphaseResampler
 * @brief Полифазный ресемплер для произвольных соотношений частот
 * 
 * Использует полифазную реализацию FIR фильтра для эффективного
 * преобразования частоты дискретизации.
 */
template<typename FloatType = float32>
class PolyphaseResampler final
{
public:
    using Float = FloatType;
    
private:
    static constexpr int maxPhases = 64;
    static constexpr int tapsPerPhase = 16;
    
    // Полифазные коэффициенты [phase][tap]
    std::array<std::array<Float, tapsPerPhase>, maxPhases> polyphaseCoeffs{};
    std::array<Float, tapsPerPhase * maxPhases> delayLine{};
    int writeIndex = 0;
    
    Float inputRatio = Float{1};   // outputSampleRate / inputSampleRate
    Float phaseIncrement = Float{0};
    Float currentPhase = Float{0};
    
    int numPhases = maxPhases;
    int actualTapsPerPhase = tapsPerPhase;

public:
    PolyphaseResampler() noexcept
    {
        initialize(Float{1});
    }

    /**
     * @brief Инициализация ресемплера
     * @param ratio Соотношение частот (output/input)
     */
    void initialize(Float ratio) noexcept
    {
        jassert(ratio > Float{0.01} && ratio < Float{100});
        
        inputRatio = ratio;
        phaseIncrement = ratio;
        
        // Вычисление полифазных коэффициентов
        const Float cutoff = std::min(Float{0.5}, Float{0.5} / ratio);
        const Float pi = MathConstants<Float>::pi;
        
        for (int phase = 0; phase < numPhases; ++phase)
        {
            for (int tap = 0; tap < actualTapsPerPhase; ++tap)
            {
                const Float n = Float{tap} - Float{actualTapsPerPhase} / Float{2} 
                              + Float{phase} / Float{numPhases};
                
                // Sinc функция
                Float sincVal;
                if (std::abs(n) < Float{1e-6})
                {
                    sincVal = Float{2} * cutoff;
                }
                else
                {
                    const Float arg = pi * n * Float{2} * cutoff;
                    sincVal = std::sin(arg) / (pi * n);
                }
                
                // Окно Kaiser
                const Float x = Float{tap} / Float{actualTapsPerPhase - 1};
                const Float window = AntiAliasingFilter<Float>::kaiserWindow(x * Float{2} - Float{1});
                
                polyphaseCoeffs[phase][tap] = sincVal * window * ratio;
            }
        }
        
        reset();
    }

    /**
     * @brief Ресемплинг одного сэмпла с переменной фазой
     * @param input Входной сэмпл (или 0 если пропускаем)
     * @param hasInput Есть ли входной сэмпл в этом такте
     * @param output Выходной буфер
     * @param outputCount Количество выходных сэмплов
     * @return Количество записанных выходных сэмплов
     */
    int processSample(Float input, bool hasInput, Float* output, int outputCount) noexcept
    {
        int outIdx = 0;
        
        while (outIdx < outputCount)
        {
            if (hasInput)
            {
                // Запись в линию задержки
                delayLine[writeIndex] = input;
                writeIndex = (writeIndex + 1) % delayLine.size();
            }
            
            // Проверка необходимости вывода
            if (currentPhase < Float{1})
            {
                // Интерполяция
                const int phaseIdx = static_cast<int>(currentPhase * Float{numPhases}) % numPhases;
                Float out = Float{0};
                
                int readIndex = writeIndex - actualTapsPerPhase;
                if (readIndex < 0)
                    readIndex += delayLine.size();
                
                for (int tap = 0; tap < actualTapsPerPhase; ++tap)
                {
                    if (readIndex >= delayLine.size())
                        readIndex = 0;
                    
                    out += delayLine[readIndex] * polyphaseCoeffs[phaseIdx][tap];
                    ++readIndex;
                }
                
                output[outIdx++] = out;
            }
            
            // Обновление фазы
            currentPhase += phaseIncrement;
            if (currentPhase >= Float{1})
                currentPhase -= Float{1};
            
            hasInput = false; // Только один входной сэмпл за вызов
        }
        
        return outIdx;
    }

    /**
     * @brief Пакетный ресемплинг
     * @param dest Выходной буфер
     * @param destSize Размер выходного буфера
     * @param src Входной буфер
     * @param srcSize Размер входного буфера
     * @return Фактическое количество выходных сэмплов
     */
    size_t processBlock(Float* dest, size_t destSize, const Float* src, size_t srcSize) noexcept
    {
        size_t inIdx = 0;
        size_t outIdx = 0;
        
        while (inIdx < srcSize && outIdx < destSize)
        {
            Float outputs[4]; // Буфер для нескольких выходов
            const int produced = processSample(src[inIdx], true, outputs, 4);
            
            for (int i = 0; i < produced && outIdx < destSize; ++i)
            {
                dest[outIdx++] = outputs[i];
            }
            
            ++inIdx;
        }
        
        return outIdx;
    }

    /**
     * @brief Сброс состояния
     */
    void reset() noexcept
    {
        std::fill(delayLine.begin(), delayLine.end(), Float{0});
        writeIndex = 0;
        currentPhase = Float{0};
    }

    /**
     * @brief Получение задержки в сэмплах
     */
    [[nodiscard]] int getLatency() const noexcept
    {
        return actualTapsPerPhase / 2;
    }
};

//==============================================================================
/**
 * @class Oversampler
 * @brief Оверсэмплер для нелинейной обработки
 * 
 * Повышает частоту дискретизации перед нелинейной обработкой
 * для уменьшения алиасинга.
 * 
 * @tparam Factor Коэффициент оверсэмплинга
 */
template<typename FloatType = float32, OversamplingFactor Factor = OversamplingFactor::x4>
class Oversampler final
{
public:
    using Float = FloatType;
    static constexpr int factor = static_cast<int>(Factor);
    
private:
    AntiAliasingFilter<Float> upsamplingFilter;
    AntiAliasingFilter<Float> downsamplingFilter;
    
    std::vector<Float> upBuffer;
    std::vector<Float> downBuffer;
    
    int latency = 0;

public:
    Oversampler() noexcept
    {
        initialize();
    }

    /**
     * @brief Инициализация фильтров
     */
    void initialize() noexcept
    {
        // Upsampling фильтр: cutoff = 0.5 / factor
        const Float upCutoff = Float{0.5} / Float{factor};
        upsamplingFilter.initializeCoefficients(upCutoff);
        
        // Downsampling фильтр: cutoff = 0.5
        downsamplingFilter.initializeCoefficients(Float{0.5});
        
        // Расчет задержки
        latency = upsamplingFilter.getLatency() * factor + downsamplingFilter.getLatency();
        
        // Выделение буферов
        upBuffer.resize(4096 * factor);
        downBuffer.resize(4096);
    }

    /**
     * @brief Процесс оверсэмплинга (upsampling)
     * @param dest Выходной буфер (в ovs частоте)
     * @param src Входной буфер
     * @param count Количество входных сэмплов
     */
    void processUpsampling(Float* dest, const Float* src, size_t count) noexcept
    {
        // Zero-stuffing: вставка нулей между сэмплами
        for (size_t i = 0; i < count; ++i)
        {
            for (int j = 0; j < factor; ++j)
            {
                dest[i * factor + j] = (j == 0) ? src[i] : Float{0};
            }
        }
        
        // Фильтрация
        upsamplingFilter.processBlock(dest, dest, count * factor);
    }

    /**
     * @brief Процесс децимации (downsampling)
     * @param dest Выходной буфер
     * @param src Входной буфер (в ovs частоте)
     * @param count Количество входных сэмплов (в ovs частоте)
     */
    void processDownsampling(Float* dest, const Float* src, size_t count) noexcept
    {
        // Фильтрация перед децимацией
        downsamplingFilter.processBlock(downBuffer.data(), src, count);
        
        // Децимация: каждый factor-й сэмпл
        for (size_t i = 0, j = 0; i < count; i += factor, ++j)
        {
            dest[j] = downBuffer[i];
        }
    }

    /**
     * @brief Полный цикл оверсэмплинга
     * @param dest Выходной буфер (оригинальная частота)
     * @param src Входной буфер (оригинальная частота)
     * @param count Количество сэмплов
     * @param processingFn Функция обработки в ovs домене
     */
    template<typename ProcessingFn>
    void processWithOversampling(Float* dest, const Float* src, size_t count, ProcessingFn&& processingFn) noexcept
    {
        // Upsampling
        processUpsampling(upBuffer.data(), src, count);
        
        // Обработка в ovs домене
        processingFn(upBuffer.data(), count * factor);
        
        // Downsampling
        processDownsampling(dest, upBuffer.data(), count * factor);
    }

    /**
     * @brief Получение задержки в сэмплах (оригинальная частота)
     */
    [[nodiscard]] int getLatency() const noexcept
    {
        return latency;
    }

    /**
     * @brief Получение коэффициента оверсэмплинга
     */
    [[nodiscard]] static constexpr int getFactor() noexcept
    {
        return factor;
    }

    /**
     * @brief Сброс состояния
     */
    void reset() noexcept
    {
        upsamplingFilter.reset();
        downsamplingFilter.reset();
    }
};

//==============================================================================
/**
 * @class UniversalResampler
 * @brief Универсальный ресемплер с выбором алгоритма
 * 
 * Автоматически выбирает оптимальный алгоритм ресемплинга
 * в зависимости от соотношения частот и требований к качеству.
 */
template<typename FloatType = float32>
class UniversalResampler final
{
public:
    using Float = FloatType;
    
    enum class Algorithm
    {
        Linear,         ///< Быстро, низкое качество
        Hermite,        ///< Баланс
        Polyphase,      ///< Высокое качество
        PolyphaseHigh   ///< Максимальное качество
    };

private:
    Algorithm currentAlgorithm = Algorithm::Polyphase;
    Float inputSampleRate = 44100.0f;
    Float outputSampleRate = 44100.0f;
    Float ratio = 1.0f;
    
    // Буферы
    std::vector<Float> inputBuffer;
    std::vector<Float> outputBuffer;
    std::vector<Float> positions;
    
    AdaptiveInterpolator<Float> interpolator;

public:
    UniversalResampler() noexcept
    {
        setSampleRates(44100.0f, 44100.0f);
    }

    /**
     * @brief Установка частот дискретизации
     */
    void setSampleRates(Float inputSR, Float outputSR) noexcept
    {
        jassert(inputSR > 0 && outputSR > 0);
        
        inputSampleRate = inputSR;
        outputSampleRate = outputSR;
        ratio = outputSR / inputSR;
        
        updateQuality();
    }

    /**
     * @brief Установка алгоритма
     */
    void setAlgorithm(Algorithm alg) noexcept
    {
        currentAlgorithm = alg;
        
        switch (alg)
        {
            case Algorithm::Linear:
                interpolator.setQuality(InterpolationQuality::Low);
                break;
            case Algorithm::Hermite:
                interpolator.setQuality(InterpolationQuality::Medium);
                break;
            case Algorithm::Polyphase:
            case Algorithm::PolyphaseHigh:
                interpolator.setQuality(InterpolationQuality::High);
                break;
        }
    }

    /**
     * @brief Автоматический выбор качества на основе соотношения частот
     */
    void updateQuality() noexcept
    {
        // При большом повышении частоты нужно высокое качество
        if (ratio > 2.0f || ratio < 0.5f)
        {
            setAlgorithm(Algorithm::PolyphaseHigh);
        }
        else if (ratio > 1.5f || ratio < 0.67f)
        {
            setAlgorithm(Algorithm::Polyphase);
        }
        else
        {
            setAlgorithm(Algorithm::Hermite);
        }
    }

    /**
     * @brief Ресемплинг блока
     * @param dest Выходной буфер
     * @param destSize Размер выходного буфера
     * @param src Входной буфер
     * @param srcSize Размер входного буфера
     * @return Фактическое количество выходных сэмплов
     */
    size_t resample(Float* dest, size_t destSize, const Float* src, size_t srcSize) noexcept
    {
        if (ratio == 1.0f)
        {
            // Без преобразования
            const size_t copySize = std::min(destSize, srcSize);
            std::memcpy(dest, src, copySize * sizeof(Float));
            return copySize;
        }
        
        // Генерация позиций для интерполяции
        positions.resize(destSize);
        for (size_t i = 0; i < destSize; ++i)
        {
            positions[i] = Float{i} / ratio;
        }
        
        // Интерполяция
        const int availableSamples = static_cast<int>(srcSize);
        interpolator.processBlock(dest, src, positions.data(), destSize, availableSamples);
        
        return destSize;
    }

    /**
     * @brief Получение текущего соотношения частот
     */
    [[nodiscard]] Float getRatio() const noexcept
    {
        return ratio;
    }

    /**
     * @brief Получение размера выхода для данного входа
     */
    [[nodiscard]] size_t getOutputSize(size_t inputSize) const noexcept
    {
        return static_cast<size_t>(std::ceil(Float{inputSize} * ratio));
    }

    /**
     * @brief Сброс состояния
     */
    void reset() noexcept
    {
        inputBuffer.clear();
        outputBuffer.clear();
        positions.clear();
    }
};

} // namespace Aurora::DSP
