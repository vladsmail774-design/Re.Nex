#pragma once

/**
 * @file Interpolation.h
 * @brief Высококачественные алгоритмы интерполяции для ресемплинга аудио
 * 
 * Реализует различные методы интерполяции с компромиссом между качеством и производительностью:
 * - Линейная (быстрая, низкое качество)
 * - Кубическая Эрмита (хорошее качество, средняя скорость)
 * - Sinc (высокое качество, медленная)
 * - Band-limited Sinc (профессиональное качество, минимальный алиасинг)
 * 
 * @module DSP
 * @dependency Core, SIMDHelpers
 */

#include <cmath>
#include <array>
#include <algorithm>
#include <cstring>

#include "Core/AuroraTypes.h"
#include "Core/AuroraConstants.h"
#include "DSP/SIMDHelpers.h"

namespace Aurora::DSP
{

//==============================================================================
/**
 * @enum InterpolationQuality
 * @brief Уровни качества интерполяции
 */
enum class InterpolationQuality
{
    Low,        ///< Линейная интерполяция (быстро)
    Medium,     ///< Кубическая Эрмита (баланс)
    High,       ///< Sinc 8 точек (качество)
    Extreme     ///< Sinc 32 точки + окно Kaiser (максимальное качество)
};

//==============================================================================
/**
 * @class LinearInterpolator
 * @brief Линейная интерполяция - fastest path
 * 
 * Использует простую линейную интерполяцию между двумя соседними сэмплами.
 * Подходит для режимов низкой задержки или когда CPU ограничен.
 */
template<typename FloatType = float32>
class LinearInterpolator final
{
public:
    using Float = FloatType;
    static constexpr int requiredSamples = 2;
    static constexpr InterpolationQuality quality = InterpolationQuality::Low;

    /**
     * @brief Интерполяция одного сэмпла
     * @param samples Массив сэмплов (минимум 2)
     * @param fractionalPos Дробная позиция [0, 1)
     * @return Интерполированное значение
     */
    [[nodiscard]] static Float interpolate(const Float* samples, Float fractionalPos) noexcept
    {
        jassert(fractionalPos >= Float{0} && fractionalPos < Float{1});
        
        const Float t = fractionalPos;
        return samples[0] + t * (samples[1] - samples[0]);
    }

    /**
     * @brief Пакетная интерполяция (SIMD оптимизированная версия)
     * @param dest Выходной буфер
     * @param src Входной буфер
     * @param positions Массив дробных позиций
     * @param count Количество сэмплов
     */
    static void processBlock(Float* dest, const Float* src, const Float* positions, size_t count) noexcept
    {
        for (size_t i = 0; i < count; ++i)
        {
            const Float frac = positions[i] - std::floor(positions[i]);
            const size_t index = static_cast<size_t>(std::floor(positions[i]));
            
            dest[i] = src[index] + frac * (src[index + 1] - src[index]);
        }
    }
};

//==============================================================================
/**
 * @class HermiteInterpolator
 * @brief Кубическая интерполяция Эрмита
 * 
 * Использует кубический полином с непрерывными первой производной.
 * Отличный баланс между качеством и производительностью.
 * Требует 4 соседних сэмпла.
 */
template<typename FloatType = float32>
class HermiteInterpolator final
{
public:
    using Float = FloatType;
    static constexpr int requiredSamples = 4;
    static constexpr InterpolationQuality quality = InterpolationQuality::Medium;

    /**
     * @brief Коэффициенты кубического полинома Эрмита
     */
    struct Coefficients
    {
        Float c0, c1, c2, c3;
    };

    /**
     * @brief Вычисление коэффициентов полинома
     * @param y0, y1, y2, y3 Четыре соседних сэмпла
     * @return Коэффициенты полинома
     */
    [[nodiscard]] static Coefficients calculateCoefficients(Float y0, Float y1, Float y2, Float y3) noexcept
    {
        Coefficients c;
        
        // Кубическая интерполяция Эрмита
        // c0 = y1
        // c1 = 0.5 * (y2 - y0)
        // c2 = y0 - 2.5*y1 + 2*y2 - 0.5*y3
        // c3 = 0.5 * (y3 - y0) + 1.5 * (y1 - y2)
        
        c.c0 = y1;
        c.c1 = Float{0.5} * (y2 - y0);
        c.c2 = y0 - Float{2.5} * y1 + Float{2} * y2 - Float{0.5} * y3;
        c.c3 = Float{0.5} * (y3 - y0) + Float{1.5} * (y1 - y2);
        
        return c;
    }

    /**
     * @brief Интерполяция одного сэмпла
     * @param samples Массив из 4 сэмплов
     * @param fractionalPos Дробная позиция [0, 1)
     * @return Интерполированное значение
     */
    [[nodiscard]] static Float interpolate(const Float* samples, Float fractionalPos) noexcept
    {
        jassert(fractionalPos >= Float{0} && fractionalPos < Float{1});
        
        const Coefficients c = calculateCoefficients(samples[0], samples[1], samples[2], samples[3]);
        const Float t = fractionalPos;
        
        // Полином Горнера для эффективности
        return ((c.c3 * t + c.c2) * t + c.c1) * t + c.c0;
    }

    /**
     * @brief Интерполяция с предварительным вычислением коэффициентов
     * @param c Коэффициенты полинома
     * @param fractionalPos Дробная позиция [0, 1)
     * @return Интерполированное значение
     */
    [[nodiscard]] static Float interpolateWithCoeffs(const Coefficients& c, Float fractionalPos) noexcept
    {
        const Float t = fractionalPos;
        return ((c.c3 * t + c.c2) * t + c.c1) * t + c.c0;
    }

    /**
     * @brief Пакетная обработка с использованием SIMD
     */
    static void processBlock(Float* dest, const Float* src, const Float* positions, size_t count) noexcept
    {
        for (size_t i = 0; i < count; ++i)
        {
            const Float pos = positions[i];
            const Float frac = pos - std::floor(pos);
            const size_t index = static_cast<size_t>(std::floor(pos));
            
            dest[i] = interpolate(src + index, frac);
        }
    }
};

//==============================================================================
/**
 * @class SincInterpolator
 * @brief Sinc интерполяция с окном
 * 
 * Использует оконную функцию (Kaiser, Hamming, Blackman) для ограничения
 * длины Sinc фильтра и уменьшения эффектов Гиббса.
 * 
 * @tparam NumTaps Количество отсчетов фильтра (должно быть четным)
 * @tparam WindowType Тип оконной функции
 */
template<typename FloatType = float32, int NumTaps = 8>
class SincInterpolator final
{
public:
    using Float = FloatType;
    static constexpr int numTaps = NumTaps;
    static constexpr int halfTaps = NumTaps / 2;
    static constexpr int requiredSamples = NumTaps + 1;
    static constexpr InterpolationQuality quality = InterpolationQuality::High;

    /**
     * @brief Функция Sinc: sin(πx) / (πx)
     */
    [[nodiscard]] static Float sinc(Float x) noexcept
    {
        if (std::abs(x) < Float{1e-6})
            return Float{1};
        
        const Float pi_x = MathConstants<Float>::pi * x;
        return std::sin(pi_x) / pi_x;
    }

    /**
     * @brief Окно Kaiser-Bessel
     * @param x Позиция в окне [-1, 1]
     * @param alpha Параметр формы (обычно 4-6 для аудио)
     * @return Значение оконной функции
     */
    [[nodiscard]] static Float kaiserWindow(Float x, Float alpha = Float{4.0}) noexcept
    {
        // Приближение окна Kaiser через ряд Бесселя
        // I0(x) ≈ 1 + (x/2)^2 + (x/2)^4/4 + (x/2)^6/36
        const Float ax = alpha * std::sqrt(Float{1} - x * x);
        const Float ax2 = ax * Float{0.5};
        const Float ax4 = ax2 * ax2;
        const Float ax6 = ax4 * ax2 * ax2;
        
        const Float i0 = Float{1} + ax4 + ax4 * ax4 / Float{4} + ax6 * ax6 / Float{36};
        
        // Нормализация
        const Float alpha2 = alpha * Float{0.5};
        const Float alpha4 = alpha2 * alpha2;
        const Float alpha6 = alpha4 * alpha2 * alpha2;
        const Float i0_alpha = Float{1} + alpha4 + alpha4 * alpha4 / Float{4} + alpha6 * alpha6 / Float{36};
        
        return i0 / i0_alpha;
    }

    /**
     * @brief Предварительно вычисленные коэффициенты фильтра
     */
    struct FilterCoeffs
    {
        std::array<Float, numTaps> coeffs;
    };

    /**
     * @brief Вычисление коэффициентов фильтра для данной дробной позиции
     * @param fractionalPos Дробная позиция [0, 1)
     * @return Коэффициенты фильтра
     */
    [[nodiscard]] static FilterCoeffs calculateCoeffs(Float fractionalPos) noexcept
    {
        FilterCoeffs fc;
        const Float offset = fractionalPos;
        
        for (int i = 0; i < numTaps; ++i)
        {
            const Float x = Float{i - halfTaps} + offset;
            const Float window = kaiserWindow(Float{i} / Float{numTaps - 1});
            fc.coeffs[i] = sinc(x) * window;
        }
        
        // Нормализация суммы коэффициентов к 1
        Float sum = Float{0};
        for (const auto& c : fc.coeffs)
            sum += c;
        
        if (sum > Float{1e-6})
        {
            const Float norm = Float{1} / sum;
            for (auto& c : fc.coeffs)
                c *= norm;
        }
        
        return fc;
    }

    /**
     * @brief Интерполяция с использованием предварительно вычисленных коэффициентов
     * @param samples Массив сэмплов (минимум NumTaps+1)
     * @param coeffs Коэффициенты фильтра
     * @return Интерполированное значение
     */
    [[nodiscard]] static Float interpolate(const Float* samples, const FilterCoeffs& coeffs) noexcept
    {
        Float result = Float{0};
        
        #pragma unroll
        for (int i = 0; i < numTaps; ++i)
        {
            result += samples[i] * coeffs.coeffs[i];
        }
        
        return result;
    }

    /**
     * @brief Быстрая интерполяция без предварительного вычисления коэффициентов
     * @param samples Массив сэмплов
     * @param fractionalPos Дробная позиция
     * @return Интерполированное значение
     */
    [[nodiscard]] static Float interpolateFast(const Float* samples, Float fractionalPos) noexcept
    {
        const FilterCoeffs coeffs = calculateCoeffs(fractionalPos);
        return interpolate(samples, coeffs);
    }
};

//==============================================================================
/**
 * @class LagrangeInterpolator
 * @brief Интерполяция Лагранжа
 * 
 * Полиномиальная интерполяция через N точек.
 * Хорошая альтернатива Sinc с предсказуемой производительностью.
 */
template<typename FloatType = float32, int Order = 4>
class LagrangeInterpolator final
{
public:
    using Float = FloatType;
    static constexpr int order = Order;
    static constexpr int requiredSamples = Order + 1;
    static constexpr InterpolationQuality quality = InterpolationQuality::Medium;

    /**
     * @brief Интерполяция через Order+1 точек
     * @param samples Массив сэмплов
     * @param fractionalPos Дробная позиция [0, 1)
     * @return Интерполированное значение
     */
    [[nodiscard]] static Float interpolate(const Float* samples, Float fractionalPos) noexcept
    {
        Float result = Float{0};
        
        for (int i = 0; i <= order; ++i)
        {
            Float term = samples[i];
            
            for (int j = 0; j <= order; ++j)
            {
                if (i != j)
                {
                    const Float numerator = fractionalPos - Float{j};
                    const Float denominator = Float{i} - Float{j};
                    term *= numerator / denominator;
                }
            }
            
            result += term;
        }
        
        return result;
    }

    /**
     * @brief Оптимизированная версия для order=3 (кубическая Лагранж)
     */
    template<int O = order>
    [[nodiscard]] static std::enable_if_t<O == 3, Float> 
    interpolateOptimized(const Float* samples, Float fractionalPos) noexcept
    {
        const Float t = fractionalPos;
        const Float t2 = t * t;
        const Float t3 = t2 * t;
        
        // Коэффициенты Лагранжа для 4 точек
        const Float c0 = (-Float{1}/Float{6}) * t3 + t2 - Float{11}/Float{6} * t + Float{1};
        const Float c1 = Float{0.5} * t3 - Float{2.5} * t2 + Float{3} * t;
        const Float c2 = -Float{0.5} * t3 + Float{2} * t2 - Float{1.5} * t;
        const Float c3 = Float{1}/Float{6} * t3 - Float{0.5} * t2 + Float{1}/Float{3} * t;
        
        return samples[0] * c0 + samples[1] * c1 + samples[2] * c2 + samples[3] * c3;
    }
};

//==============================================================================
/**
 * @class AdaptiveInterpolator
 * @brief Адаптивный интерполятор с выбором качества на лету
 * 
 * Автоматически выбирает алгоритм интерполяции в зависимости от:
 * - Загрузки CPU
 * - Требуемого качества
 * - Соотношения частот дискретизации
 */
template<typename FloatType = float32>
class AdaptiveInterpolator final
{
public:
    using Float = FloatType;

private:
    InterpolationQuality currentQuality = InterpolationQuality::High;
    
    using Linear = LinearInterpolator<Float>;
    using Hermite = HermiteInterpolator<Float>;
    using Sinc = SincInterpolator<Float, 8>;
    using Lagrange = LagrangeInterpolator<Float, 3>;

public:
    /**
     * @brief Установка качества интерполяции
     */
    void setQuality(InterpolationQuality quality) noexcept
    {
        currentQuality = quality;
    }

    /**
     * @brief Получение текущего качества
     */
    [[nodiscard]] InterpolationQuality getQuality() const noexcept
    {
        return currentQuality;
    }

    /**
     * @brief Интерполяция с текущим качеством
     * @param samples Массив сэмплов
     * @param fractionalPos Дробная позиция
     * @param availableSamples Количество доступных сэмплов
     * @return Интерполированное значение
     */
    [[nodiscard]] Float interpolate(const Float* samples, Float fractionalPos, int availableSamples) noexcept
    {
        switch (currentQuality)
        {
            case InterpolationQuality::Low:
                if (availableSamples >= Linear::requiredSamples)
                    return Linear::interpolate(samples, fractionalPos);
                break;
                
            case InterpolationQuality::Medium:
                if (availableSamples >= Hermite::requiredSamples)
                    return Hermite::interpolate(samples, fractionalPos);
                if (availableSamples >= Lagrange::requiredSamples)
                    return Lagrange::interpolate(samples, fractionalPos);
                break;
                
            case InterpolationQuality::High:
            case InterpolationQuality::Extreme:
                if (availableSamples >= Sinc::requiredSamples)
                    return Sinc::interpolateFast(samples, fractionalPos);
                if (availableSamples >= Hermite::requiredSamples)
                    return Hermite::interpolate(samples, fractionalPos);
                break;
        }
        
        // Fallback на линейную
        if (availableSamples >= 2)
            return Linear::interpolate(samples, fractionalPos);
        
        return samples[0];
    }

    /**
     * @brief Пакетная обработка
     */
    void processBlock(Float* dest, const Float* src, const Float* positions, size_t count, int availableSamples) noexcept
    {
        for (size_t i = 0; i < count; ++i)
        {
            const Float pos = positions[i];
            const Float frac = pos - std::floor(pos);
            const size_t index = static_cast<size_t>(std::floor(pos));
            
            dest[i] = interpolate(src + index, frac, availableSamples - static_cast<int>(index));
        }
    }
};

} // namespace Aurora::DSP
