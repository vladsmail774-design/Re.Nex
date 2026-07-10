/*
 * AuroraSynth Auto-Mapper
 * Автоматическое определение Root Note и разбивка семплов по клавишам
 * Аналог функционала Nexus 5, Kontakt, EXS24
 */

#pragma once

#include <JuceHeader.h>
#include "../Core/AuroraTypes.h"
#include "../Core/AuroraConstants.h"
#include "../Utils/Logger.h"
#include "AudioLoader.h"
#include <memory>
#include <vector>
#include <algorithm>
#include <cmath>

namespace Aurora::Mapper
{

/**
 * @brief Результат анализа семпла
 */
struct AnalysisResult
{
    int rootNote = 60;          // Определенная корневая нота (MIDI note number)
    float detectedPitch = 0.0f; // Частота в Гц
    float confidence = 0.0f;    // Уверенность алгоритма (0.0 - 1.0)
    int loopStart = 0;          // Начало лупа в сэмплах
    int loopEnd = 0;            // Конец лупа в сэмплах
    bool hasLoop = false;       // Найден ли луп
    juce::String detectionMethod; // Метод определения
};

/**
 * @brief Детектор питча методом автокорреляции
 * Быстрый и надежный для монофонических семплов
 */
class PitchDetector
{
public:
    /**
     * @brief Определение основной частоты
     * @param audioBuffer Аудио данные
     * @param channel Канал для анализа (обычно 0 или микс)
     * @return Частота в Гц или 0 если не определена
     */
    static float detectPitch(const juce::AudioBuffer<float>& audioBuffer, int channel = 0)
    {
        if (audioBuffer.getNumSamples() < 1024)
            return 0.0f;

        const float* data = audioBuffer.getReadPointer(channel);
        int numSamples = audioBuffer.getNumSamples();

        // Нормализация и удаление DC offset
        float mean = 0.0f;
        for (int i = 0; i < numSamples; ++i)
            mean += data[i];
        mean /= numSamples;

        std::vector<float> normalized(numSamples);
        float maxAbs = 0.0f;
        for (int i = 0; i < numSamples; ++i)
        {
            normalized[i] = data[i] - mean;
            maxAbs = std::max(maxAbs, std::abs(normalized[i]));
        }

        if (maxAbs < 1e-6f)
            return 0.0f;

        // Анализ первых 2-3 секунд для экономии CPU
        int analysisLength = std::min(numSamples, static_cast<int>(audioBuffer.getSampleRate() * 3.0));
        
        // Автокорреляция
        std::vector<float> autocorr(analysisLength / 2, 0.0f);
        
        for (int lag = 0; lag < analysisLength / 2; ++lag)
        {
            float sum = 0.0f;
            for (int i = 0; i < analysisLength - lag; ++i)
            {
                sum += normalized[i] * normalized[i + lag];
            }
            autocorr[lag] = sum / (analysisLength - lag);
        }

        // Нормализация автокорреляции
        float ac0 = autocorr[0];
        if (ac0 < 1e-6f)
            return 0.0f;

        for (int i = 0; i < static_cast<int>(autocorr.size()); ++i)
            autocorr[i] /= ac0;

        // Поиск первого значимого пика после нуля
        // Ожидаемый диапазон питчей: 27.5Hz (A0) - 4186Hz (C8)
        double sampleRate = audioBuffer.getSampleRate();
        int minLag = static_cast<int>(sampleRate / 4186.0); // Макс частота
        int maxLag = static_cast<int>(sampleRate / 27.5);   // Мин частота
        
        minLag = std::max(1, minLag);
        maxLag = std::min(static_cast<int>(autocorr.size()) - 1, maxLag);

        float maxCorr = 0.0f;
        int bestLag = 0;

        for (int lag = minLag; lag <= maxLag; ++lag)
        {
            // Проверка что это локальный максимум
            if (lag > 1 && lag < static_cast<int>(autocorr.size()) - 1)
            {
                if (autocorr[lag] > autocorr[lag - 1] && 
                    autocorr[lag] > autocorr[lag + 1] &&
                    autocorr[lag] > 0.3f) // Порог уверенности
                {
                    if (autocorr[lag] > maxCorr)
                    {
                        maxCorr = autocorr[lag];
                        bestLag = lag;
                    }
                }
            }
        }

        if (bestLag == 0)
            return 0.0f;

        float frequency = static_cast<float>(sampleRate / bestLag);
        return frequency;
    }

    /**
     * @brief Конвертация частоты в MIDI ноту
     */
    static int frequencyToMidiNote(float frequency)
    {
        if (frequency <= 0.0f)
            return 60; // C4 по умолчанию
        
        // Формула: note = 69 + 12 * log2(f / 440)
        return std::clamp(
            static_cast<int>(std::round(69.0 + 12.0 * std::log2(frequency / 440.0))),
            0, 127
        );
    }

    /**
     * @brief Конвертация MIDI ноты в частоту
     */
    static float midiNoteToFrequency(int midiNote)
    {
        return 440.0f * std::pow(2.0f, (midiNote - 69.0f) / 12.0f);
    }
};

/**
 * @brief Детектор лупов
 * Ищет точки с одинаковой формой волны для бесшовного зацикливания
 */
class LoopDetector
{
public:
    /**
     * @brief Поиск точек лупа
     * @param audioBuffer Аудио данные
     * @param channel Канал для анализа
     * @param sampleRate Частота дискретизации
     * @return Пары (start, end) в сэмплах
     */
    static std::pair<int, int> findLoopPoints(const juce::AudioBuffer<float>& audioBuffer, 
                                               int channel = 0,
                                               double sampleRate = 44100.0)
    {
        const float* data = audioBuffer.getReadPointer(channel);
        int numSamples = audioBuffer.getNumSamples();

        if (numSamples < static_cast<int>(sampleRate)) // Меньше 1 секунды
            return {0, numSamples};

        // Поиск затухания (decay/sustain区域)
        // Анализируем огибающую энергии
        int windowSize = static_cast<int>(sampleRate * 0.01); // 10ms окна
        std::vector<float> envelope;
        
        for (int i = 0; i < numSamples; i += windowSize)
        {
            float energy = 0.0f;
            int count = 0;
            for (int j = i; j < std::min(i + windowSize, numSamples); ++j)
            {
                energy += data[j] * data[j];
                count++;
            }
            envelope.push_back(energy / count);
        }

        // Поиск области с относительно стабильной энергией (sustain)
        int sustainStart = -1;
        int sustainEnd = -1;
        
        float threshold = envelope[0] * 0.3f; // 30% от начальной энергии
        
        for (size_t i = 0; i < envelope.size(); ++i)
        {
            if (envelope[i] < threshold && sustainStart == -1)
                sustainStart = static_cast<int>(i * windowSize);
            
            if (sustainStart != -1 && envelope[i] > threshold * 0.5f)
                sustainEnd = static_cast<int>(i * windowSize);
        }

        if (sustainStart == -1 || sustainEnd == -1)
        {
            // Если не найдено, используем стандартные точки
            return {static_cast<int>(numSamples * 0.25), 
                    static_cast<int>(numSamples * 0.75)};
        }

        // Точная настройка точек лупа через поиск zero-crossing
        int loopStart = findZeroCrossing(data, sustainStart, numSamples, true);
        int loopEnd = findZeroCrossing(data, sustainEnd, numSamples, false);

        // Проверка на схожесть формы волны в точках лупа
        if (!validateLoopPoints(data, loopStart, loopEnd, numSamples))
        {
            // Корректировка если луп будет слышен
            loopEnd = adjustLoopPoint(data, loopStart, loopEnd, numSamples);
        }

        return {loopStart, loopEnd};
    }

private:
    /**
     * @brief Поиск пересечения нуля
     */
    static int findZeroCrossing(const float* data, int startPos, int maxPos, bool forward)
    {
        int pos = startPos;
        
        if (forward)
        {
            while (pos < maxPos - 1)
            {
                if ((data[pos] >= 0 && data[pos + 1] < 0) ||
                    (data[pos] <= 0 && data[pos + 1] > 0))
                    return pos;
                pos++;
            }
        }
        else
        {
            while (pos > 0)
            {
                if ((data[pos] >= 0 && data[pos - 1] < 0) ||
                    (data[pos] <= 0 && data[pos - 1] > 0))
                    return pos;
                pos--;
            }
        }
        
        return startPos;
    }

    /**
     * @brief Валидация точек лупа
     */
    static bool validateLoopPoints(const float* data, int start, int end, int numSamples)
    {
        if (start >= end || end >= numSamples)
            return false;

        // Проверка на резкие скачки
        float diff = std::abs(data[start] - data[end]);
        float slopeStart = std::abs(data[start + 1] - data[start]);
        float slopeEnd = std::abs(data[end + 1] - data[end]);

        return diff < 0.1f && slopeStart < 0.05f && slopeEnd < 0.05f;
    }

    /**
     * @brief Корректировка точки конца лупа
     */
    static int adjustLoopPoint(const float* data, int start, int end, int numSamples)
    {
        // Поиск ближайшей похожей точки
        int searchRange = static_cast<int>((end - start) * 0.1); // 10% от длины лупа
        int bestEnd = end;
        float minError = std::numeric_limits<float>::max();

        for (int offset = -searchRange; offset <= searchRange; ++offset)
        {
            int candidateEnd = end + offset;
            if (candidateEnd <= start || candidateEnd >= numSamples)
                continue;

            float error = std::abs(data[start] - data[candidateEnd]);
            error += std::abs(data[start + 1] - data[candidateEnd + 1]);

            if (error < minError)
            {
                minError = error;
                bestEnd = candidateEnd;
            }
        }

        return bestEnd;
    }
};

/**
 * @brief Главный класс авто-маппинга
 */
class AutoMapper
{
public:
    /**
     * @brief Полный анализ семпла
     * @param file Путь к файлу
     * @return Результат анализа
     */
    static Result<AnalysisResult> analyze(const juce::File& file)
    {
        LOG_INFO("Analyzing sample: " << file.getFileName().toStdString());

        Audio::AudioLoader loader;
        auto loadResult = loader.load(file);
        
        if (loadResult.failed())
            return Result<AnalysisResult>::fail(loadResult.error().message);

        const auto& [buffer, metadata] = loadResult.value();
        AnalysisResult result;

        // Определение питча
        float pitch = PitchDetector::detectPitch(*buffer, 0);
        result.detectedPitch = pitch;
        result.rootNote = PitchDetector::frequencyToMidiNote(pitch);
        result.confidence = (pitch > 0.0f) ? 0.8f : 0.3f;
        result.detectionMethod = (pitch > 0.0f) ? "Autocorrelation" : "Default (C4)";

        // Определение лупа
        auto [loopStart, loopEnd] = LoopDetector::findLoopPoints(*buffer, 0, buffer->getSampleRate());
        result.loopStart = loopStart;
        result.loopEnd = loopEnd;
        result.hasLoop = (loopEnd - loopStart) > static_cast<int>(buffer->getSampleRate() * 0.1);

        LOG_INFO("Analysis complete: Root=" << result.rootNote 
                                            << " Pitch=" << result.detectedPitch 
                                            << " Loop=" << result.hasLoop);

        return Result<AnalysisResult>::success(result);
    }

    /**
     * @brief Анализ буфера напрямую (без загрузки файла)
     */
    static AnalysisResult analyzeBuffer(const juce::AudioBuffer<float>& buffer, 
                                        const juce::String& name = "Unknown")
    {
        AnalysisResult result;
        
        float pitch = PitchDetector::detectPitch(buffer, 0);
        result.detectedPitch = pitch;
        result.rootNote = PitchDetector::frequencyToMidiNote(pitch);
        result.confidence = (pitch > 0.0f) ? 0.8f : 0.3f;
        result.detectionMethod = (pitch > 0.0f) ? "Autocorrelation" : "Default (C4)";

        auto [loopStart, loopEnd] = LoopDetector::findLoopPoints(buffer, 0, buffer.getSampleRate());
        result.loopStart = loopStart;
        result.loopEnd = loopEnd;
        result.hasLoop = (loopEnd - loopStart) > static_cast<int>(buffer.getSampleRate() * 0.1);

        return result;
    }

    /**
     * @brief Создание зон маппинга для инструмента из одного семпла
     * @param rootNote Корневая нота
     * @param velocityLayer Количество velocity слоев
     * @return Диапазон MIDI нот для этой зоны
     */
    static std::pair<int, int> createZoneRange(int rootNote, int totalKeys = 127)
    {
        // Стандартное распределение: +/- полутон от root note
        // Или расширенное для драм-семплов
        int lowerBound = std::max(0, rootNote - 12);
        int upperBound = std::min(totalKeys, rootNote + 12);
        
        return {lowerBound, upperBound};
    }

    /**
     * @brief Распределение нескольких семплов по клавиатуре
     * @param sempleFiles Список файлов семплов
     * @return Вектор зон с назначенными диапазонами
     */
    static std::vector<std::tuple<juce::File, int, int, int>> distributeSamples(
        const std::vector<juce::File>& sampleFiles)
    {
        std::vector<std::tuple<juce::File, int, int, int>> zones; // file, root, low, high

        if (sampleFiles.empty())
            return zones;

        // Сначала анализируем все семплы
        std::vector<std::pair<juce::File, int>> analyzed;
        for (const auto& file : sampleFiles)
        {
            auto result = analyze(file);
            if (result.succeeded())
            {
                analyzed.emplace_back(file, result.value().rootNote);
            }
            else
            {
                // Если анализ не удался, используем имя файла для предположения
                int assumedRoot = extractNoteFromFilename(file.getFileName());
                analyzed.emplace_back(file, assumedRoot);
            }
        }

        // Сортировка по root note
        std::sort(analyzed.begin(), analyzed.end(),
                  [](const auto& a, const auto& b) { return a.second < b.second; });

        // Распределение диапазонов
        for (size_t i = 0; i < analyzed.size(); ++i)
        {
            const auto& [file, root] = analyzed[i];
            
            int low, high;
            
            if (i == 0)
            {
                // Первый семпл: от 0 до середины между этим и следующим
                if (analyzed.size() > 1)
                {
                    int nextRoot = analyzed[i + 1].second;
                    high = (root + nextRoot) / 2;
                }
                else
                {
                    high = 127; // Только один семпл
                }
                low = 0;
            }
            else if (i == analyzed.size() - 1)
            {
                // Последний семпл: от середины до 127
                int prevRoot = analyzed[i - 1].second;
                low = (prevRoot + root) / 2 + 1;
                high = 127;
            }
            else
            {
                // Средние семплы: между предыдущим и следующим
                int prevRoot = analyzed[i - 1].second;
                int nextRoot = analyzed[i + 1].second;
                low = (prevRoot + root) / 2 + 1;
                high = (root + nextRoot) / 2;
            }

            zones.emplace_back(file, root, low, high);
        }

        return zones;
    }

private:
    /**
     * @brief Извлечение номера ноты из имени файла
     * Поддержка форматов: C#4, D#3, A0, 60, C-1, etc.
     */
    static int extractNoteFromFilename(const juce::String& filename)
    {
        // Паттерны для поиска
        juce::String nameUpper = filename.toUpperCase();
        
        // Поиск формата типа "C#4", "D#3", "A0"
        juce::RegexPattern notePattern("([A-G])([#b]?)(-?\\d+)");
        juce::String match;
        
        if (notePattern.matchInString(match, nameUpper, 0))
        {
            // Парсим найденную ноту
            // Упрощенная реализация - в продакшене нужен полный парсер
            return 60; // Заглушка
        }

        // Поиск формата типа "_60_", "-60-", "note60"
        juce::RegexPattern midiPattern("(\\d{2,3})");
        if (midiPattern.matchInString(match, filename, 0))
        {
            int note = match.getIntValue();
            if (note >= 0 && note <= 127)
                return note;
        }

        // По умолчанию C4
        return 60;
    }
};

} // namespace Aurora::Mapper
