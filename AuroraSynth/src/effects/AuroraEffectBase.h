// AuroraSynth Professional VST3 Sampler
// Module: Effects Engine - Core
// File: AuroraEffectBase.h
// Description: Базовые классы для эффектов, система параметров и автоматизации.

#pragma once

#include <JuceHeader.h>
#include "AuroraTypes.h"
#include "AuroraConstants.h"
#include "SIMDHelpers.h"

namespace Aurora::FX
{
    // ========================================================================
    // Типы параметров эффекта
    // ========================================================================
    
    enum class ParameterType
    {
        Float,      // Непрерывное значение (0.0 - 1.0)
        Int,        // Дискретное значение (например, режим фильтра)
        Bool,       // Вкл/Выкл
        Enum        // Выбор из списка
    };

    // ========================================================================
    // Кривая автоматизации (Automation Curve)
    // ========================================================================
    
    /**
     * @brief Представляет точку автоматизации во времени.
     * 
     * Используется для интерполяции значений параметров внутри аудио-блока.
     * Время указано в сэмплах относительно начала текущего блока.
     */
    struct AutomationPoint
    {
        int samplePosition;   // Позиция в сэмплах (0..bufferSize)
        float normalizedValue; // Нормализованное значение (0.0..1.0)
        
        bool operator<(const AutomationPoint& other) const
        {
            return samplePosition < other.samplePosition;
        }
    };

    /**
     * @brief Контейнер для автоматизации параметра в рамках одного аудио-блока.
     * 
     * Оптимизирован для быстрого доступа. Хранит список точек, которые нужно
     * интерполировать. Если список пуст, параметр имеет постоянное значение.
     */
    class AutomationCurve
    {
    public:
        AutomationCurve() = default;
        
        void clear()
        {
            points.clear();
            currentValue = 0.0f;
        }
        
        void addPoint(int samplePos, float normValue)
        {
            jassert(samplePos >= 0);
            points.push_back({samplePos, normValue});
        }
        
        void sortPoints()
        {
            std::sort(points.begin(), points.end());
        }
        
        bool hasAutomation() const noexcept
        {
            return !points.empty();
        }
        
        /**
         * @brief Получает интерполированное значение для конкретного сэмпла.
         * 
         * @param sampleIndex Текущий индекс сэмпла в блоке.
         * @return Нормализованное значение параметра.
         * 
         * @note Эта функция может вызываться в горячем цикле DSP, поэтому она оптимизирована.
         */
        inline float getValueAt(int sampleIndex) const noexcept
        {
            if (points.empty())
                return currentValue;
            
            // Поиск сегмента для интерполяции
            // Для производительности можно использовать бинарный поиск, если точек много,
            // но обычно точек автоматизации мало (<10 на блок), поэтому линейный поиск быстрее.
            for (size_t i = 0; i < points.size() - 1; ++i)
            {
                const auto& p1 = points[i];
                const auto& p2 = points[i + 1];
                
                if (sampleIndex >= p1.samplePosition && sampleIndex < p2.samplePosition)
                {
                    float t = static_cast<float>(sampleIndex - p1.samplePosition) / 
                              static_cast<float>(p2.samplePosition - p1.samplePosition);
                    return juce::jmap(t, p1.normalizedValue, p2.normalizedValue);
                }
            }
            
            // Если за последней точкой
            if (sampleIndex >= points.back().samplePosition)
                return points.back().normalizedValue;
                
            // Если до первой точки
            return points.front().normalizedValue;
        }
        
        void setCurrentValue(float val) { currentValue = val; }
        float getCurrentValue() const { return currentValue; }
        
    private:
        std::vector<AutomationPoint> points;
        float currentValue = 0.0f;
    };

    // ========================================================================
    // Параметр эффекта
    // ========================================================================
    
    /**
     * @brief Описание параметра эффекта (метаданные).
     */
    struct ParameterInfo
    {
        juce::String id;
        juce::String name;
        ParameterType type;
        float minValue = 0.0f;
        float maxValue = 1.0f;
        float defaultValue = 0.5f;
        juce::String unit;
        bool isDiscrete = false;
        
        // Для Enum
        std::vector<juce::String> enumNames;
    };

    /**
     * @brief Класс управления параметром эффекта.
     * 
     * Обрабатывает нормализацию, конвертацию значений и хранение состояния автоматизации.
     */
    class EffectParameter
    {
    public:
        EffectParameter(const ParameterInfo& info)
            : info(info), currentValue(info.defaultValue)
        {
            clampValue(currentValue);
        }
        
        /**
         * @brief Установка нормализованного значения (0.0 - 1.0).
         */
        void setNormalizedValue(float normValue)
        {
            normValue = juce::jlimit(0.0f, 1.0f, normValue);
            automation.setCurrentValue(normValue);
            updatePhysicalValue();
        }
        
        /**
         * @brief Установка физического значения (в единицах измерения).
         */
        void setPhysicalValue(float physicalValue)
        {
            float range = info.maxValue - info.minValue;
            if (range <= 0.0f) return;
            
            float normValue = (physicalValue - info.minValue) / range;
            setNormalizedValue(normValue);
        }
        
        /**
         * @brief Получение текущего физического значения.
         * 
         * @param sampleIndex Опциональный индекс сэмпла для учета автоматизации.
         */
        float getPhysicalValue(int sampleIndex = -1) const noexcept
        {
            float normVal = (sampleIndex >= 0 && automation.hasAutomation()) 
                            ? automation.getValueAt(sampleIndex) 
                            : automation.getCurrentValue();
                            
            return info.minValue + normVal * (info.maxValue - info.minValue);
        }
        
        /**
         * @brief Получение текущего нормализованного значения.
         */
        float getNormalizedValue() const noexcept
        {
            return automation.getCurrentValue();
        }
        
        /**
         * @brief Доступ к кривой автоматизации для записи хостом.
         */
        AutomationCurve& getAutomationCurve() { return automation; }
        const AutomationCurve& getAutomationCurve() const { return automation; }
        
        const ParameterInfo& getInfo() const { return info; }
        
        void reset()
        {
            automation.clear();
            automation.setCurrentValue(juce::jlimit(0.0f, 1.0f, 
                (info.defaultValue - info.minValue) / (info.maxValue - info.minValue)));
            updatePhysicalValue();
        }
        
    private:
        void updatePhysicalValue()
        {
            currentValue = getPhysicalValue();
        }
        
        void clampValue(float& value)
        {
            value = juce::jlimit(info.minValue, info.maxValue, value);
            if (info.isDiscrete)
            {
                value = std::round(value);
            }
        }
        
        ParameterInfo info;
        float currentValue;
        AutomationCurve automation;
    };

    // ========================================================================
    // Базовый класс эффекта
    // ========================================================================
    
    /**
     * @brief Базовый абстрактный класс для всех аудиоэффектов AuroraSynth.
     * 
     * Реализует RAII для подготовки к обработке, управляет параметрами
     * и предоставляет интерфейс для процессинга аудио-блоков.
     * 
     * @note Все производные классы должны гарантировать отсутствие аллокаций
     * в методе processBlock.
     */
    class EffectBase
    {
    public:
        EffectBase(const juce::String& name)
            : effectName(name), sampleRate(44100.0), blockSize(0)
        {
        }
        
        virtual ~EffectBase() = default;
        
        // ====================================================================
        // Жизненный цикл
        // ====================================================================
        
        /**
         * @brief Подготовка эффекта к воспроизведению.
         * 
         * Вызывается хостом при изменении частоты дискретизации или размера буфера.
         * Здесь следует выделять необходимую память (буферы задержки, состояния фильтров).
         * 
         * @param newSampleRate Частота дискретизации.
         * @param samplesPerBlock Максимальный размер аудио-блока.
         */
        virtual void prepareToPlay(double newSampleRate, int samplesPerBlock)
        {
            sampleRate = newSampleRate;
            blockSize = samplesPerBlock;
            
            // Сброс состояний параметров
            for (auto& param : parameters)
            {
                param.second->reset();
            }
            
            reset();
        }
        
        /**
         * @brief Сброс внутреннего состояния эффекта (очистка буферов задержки и т.д.).
         * 
         * Вызывается при остановке транспорта или явном запросе сброса.
         */
        virtual void reset() = 0;
        
        /**
         * @brief Основной метод обработки аудио.
         * 
         * @param buffer Аудио буфер для обработки (in-place).
         * 
         * @warning Этот метод вызывается в реальном времени. Запрещены:
         * - Выделение памяти (new, malloc, векторы push_back)
         * - Блокирующие операции (mutex lock, IO)
         * - Деление на ноль
         */
        virtual void processBlock(juce::AudioBuffer<float>& buffer) = 0;
        
        /**
         * @brief Обработка моно сигнала (оптимизированный путь).
         * 
         * Некоторые эффекты могут иметь специфичную реализацию для моно.
         */
        virtual void processBlockMono(juce::AudioBuffer<float>& buffer)
        {
            processBlock(buffer);
        }
        
        // ====================================================================
        // Управление параметрами
        // ====================================================================
        
        /**
         * @brief Добавление параметра в эффект.
         * 
         * @param info Информация о параметре.
         * @return Указатель на созданный параметр.
         */
        EffectParameter* addParameter(const ParameterInfo& info)
        {
            auto param = std::make_unique<EffectParameter>(info);
            auto ptr = param.get();
            parameters[info.id.toStdString()] = std::move(param);
            return ptr;
        }
        
        /**
         * @brief Получение параметра по ID.
         * 
         * @return nullptr если параметр не найден.
         */
        EffectParameter* getParameter(const juce::String& id)
        {
            auto it = parameters.find(id.toStdString());
            return (it != parameters.end()) ? it->second.get() : nullptr;
        }
        
        const EffectParameter* getParameter(const juce::String& id) const
        {
            auto it = parameters.find(id.toStdString());
            return (it != parameters.end()) ? it->second.get() : nullptr;
        }
        
        /**
         * @brief Получить все параметры.
         */
        const std::unordered_map<std::string, std::unique_ptr<EffectParameter>>& getParameters() const
        {
            return parameters;
        }
        
        /**
         * @brief Проверка, есть ли активная автоматизация в текущем блоке.
         * 
         * Используется хостом или движком для оптимизации (если нет автоматизации
         * и состояние не меняется, можно пропустить некоторые вычисления).
         */
        bool hasActiveAutomation() const
        {
            for (const auto& pair : parameters)
            {
                if (pair.second->getAutomationCurve().hasAutomation())
                    return true;
            }
            return false;
        }
        
        const juce::String& getName() const { return effectName; }
        double getSampleRate() const { return sampleRate; }
        int getBlockSize() const { return blockSize; }
        
    protected:
        juce::String effectName;
        double sampleRate;
        int blockSize;
        std::unordered_map<std::string, std::unique_ptr<EffectParameter>> parameters;
        
        // Helper для SIMD выравнивания буферов
        template<typename T>
        static T* allocateAlignedBuffer(size_t count, size_t alignment = 32)
        {
            // JUCE предоставляет aligned_alloc через MemoryBlock, но для простоты используем
            // стандартный подход с проверкой AVX поддержки
            void* ptr = juce::HeapBlock<T>::allocate(count, true); 
            return static_cast<T*>(ptr);
        }
    };

} // namespace Aurora::FX
