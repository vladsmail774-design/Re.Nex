/*
 * AuroraSynth - Professional VST3 Sampler & Synthesizer
 * Copyright (c) 2024 Aurora Audio Technologies. All rights reserved.
 * 
 * AutoSampler.h - Автоматическое семплирование и разбиение по нотам
 * 
 * Этот модуль реализует интеллектуальную систему автоматического создания
 * многослойных инструментов из отдельных аудиофайлов или библиотек:
 * 
 * - Автоматическое определение root note из имен файлов
 * - Анализ спектра для детектирования высоты тона
 * - Группировка файлов в инструменты по префиксам/папкам
 * - Создание velocity layers из файлов с суффиксами
 * - Round robin детектирование
 * - Авто-настройка loop points через анализ сустейна
 * - Нормализация gain между слоями
 * - Time-stretch подгонка под сетку
 * 
 * Поддерживаемые форматы: WAV, AIFF, FLAC, OGG, NKSF
 * 
 * Лицензия: Proprietary Commercial License
 * Автор: Aurora Audio Technologies Core Team
 */

#pragma once

#include "AuroraTypes.h"
#include "SampleLayer.h"
#include "SampleInstrument.h"
#include "NKSFImporter.h"
#include "OGGImporter.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <vector>
#include <memory>
#include <string>
#include <map>
#include <set>

namespace Aurora::Importer
{

/**
 * @brief Результат анализа высоты тона аудио файла
 */
struct PitchAnalysisResult
{
    float detectedFrequency = 0.0f;     ///< Основная частота (Hz)
    uint8_t detectedNote = 0;           ///< Определенная нота (MIDI 0-127)
    float centsOff = 0.0f;              ///< Отклонение в центах
    float confidence = 0.0f;            ///< Уверенность алгоритма (0.0-1.0)
    
    // Детали анализа
    std::vector<float> harmonics;       ///< Амплитуды гармоник
    float spectralCentroid = 0.0f;      ///< Спектральный центроид
    float zeroCrossingRate = 0.0f;      ///< Частота пересечения нуля
    
    bool isValid() const { return confidence > 0.5f; }
};

/**
 * @brief Конфигурация автоматического семплирования
 */
struct AutoSampleConfig
{
    // Общие настройки
    bool autoDetectRootNote = true;         ///< Авто-детект root note
    bool usePitchAnalysis = true;           ///< Использовать анализ питча
    bool normalizeGain = true;              ///< Нормализовать gain между слоями
    bool autoDetectLoopPoints = true;      ///< Авто-детект loop точек
    bool removeSilence = true;              ///< Удалять тишину в начале/конце
    
    // Velocity слои
    bool autoDetectVelocityLayers = true;   ///< Авто-детект velocity слоев
    std::wstring velocityPattern = L"_vel"; ///< Паттерн имен для velocity
    size_t minVelocityLayers = 1;           ///< Минимум velocity слоев
    size_t maxVelocityLayers = 8;           ///< Максимум velocity слоев
    
    // Round Robin
    bool autoDetectRoundRobin = true;       ///< Авто-детект round robin
    std::wstring roundRobinPattern = L"_rr";// Паттерн для RR
    
    // Зоны
    bool autoAssignZones = true;            ///< Авто-распределение зон
    float zoneOverlap = 0.5f;               ///< Перекрытие зон (в полутонах)
    
    // Loop
    float minSustainTime = 0.3f;            ///< Мин время сустейна для лупа (сек)
    float loopFadeLength = 0.01f;           ///< Длина crossfade лупа (сек)
    float silenceThreshold = 0.01f;         ///< Порог тишины (0.0-1.0)
    
    // Ограничения
    size_t maxSamplesPerInstrument = 256;   ///< Макс семплов на инструмент
    size_t maxInstruments = 1024;           ///< Макс инструментов в библиотеке
    
    // Логирование
    bool verboseLogging = false;            ///< Подробное логирование
};

/**
 * @brief Информация о созданном инструменте
 */
struct CreatedInstrumentInfo
{
    std::wstring name;                      ///< Имя инструмента
    std::filesystem::path sourcePath;       ///< Исходный путь (папка или файл)
    
    size_t totalZones = 0;                  ///< Количество зон
    size_t totalLayers = 0;                 ///< Количество слоев
    size_t velocityGroups = 0;              ///< Количество velocity групп
    size_t roundRobinGroups = 0;            ///< Количество RR групп
    
    uint8_t lowestNote = 0;                 ///< Самая низкая нота
    uint8_t highestNote = 127;              ///< Самая высокая нота
    
    double totalDuration = 0.0;             ///< Общая длительность всех семплов (сек)
    size_t totalMemorySize = 0;             ///< Размер в памяти (байты)
    
    std::vector<std::wstring> warnings;     ///< Предупреждения при создании
};

/**
 * @brief Основной класс автоматического семплирования
 */
class AutoSampler
{
public:
    explicit AutoSampler(const AutoSampleConfig& config = AutoSampleConfig());
    ~AutoSampler() = default;
    
    // Запрет копирования
    AutoSampler(const AutoSampler&) = delete;
    AutoSampler& operator=(const AutoSampler&) = delete;
    
    /**
     * @brief Создать инструмент из одного аудиофайла
     * @param filePath Путь к файлу
     * @return Уникальный указатель на SampleInstrument
     */
    std::unique_ptr<Sample::SampleInstrument> createInstrumentFromFile(
        const std::filesystem::path& filePath);
    
    /**
     * @brief Создать инструмент из папки с файлами
     * @param directoryPath Путь к папке
     * @return Уникальный указатель на SampleInstrument
     */
    std::unique_ptr<Sample::SampleInstrument> createInstrumentFromDirectory(
        const std::filesystem::path& directoryPath);
    
    /**
     * @brief Сканировать библиотеку и создать множество инструментов
     * @param libraryPath Путь к корню библиотеки
     * @param progressCallback Callback прогресса
     * @return Вектор созданных инструментов
     */
    std::vector<std::unique_ptr<Sample::SampleInstrument>> scanLibrary(
        const std::filesystem::path& libraryPath,
        std::function<void(size_t current, size_t total, const std::wstring& status)> progressCallback = nullptr);
    
    /**
     * @brief Проанализировать питч аудио данных
     * @param audioData Аудио данные (моно)
     * @param sampleRate Sample rate
     * @return Результат анализа
     */
    PitchAnalysisResult analyzePitch(const std::vector<float>& audioData, uint32_t sampleRate);
    
    /**
     * @brief Автоматически определить loop точки
     * @param audioData Аудио данные
     * @param sampleRate Sample rate
     * @param config Конфигурация
     * @return Pair с start/end позициями лупа
     */
    std::pair<size_t, size_t> detectLoopPoints(
        const std::vector<float>& audioData,
        uint32_t sampleRate,
        const AutoSampleConfig& config);
    
    /**
     * @brief Удалить тишину из начала и конца аудио
     * @param audioData Аудио данные
     * @param threshold Порог тишины
     * @return Обрезанные данные
     */
    std::vector<float> trimSilence(const std::vector<float>& audioData, float threshold);
    
    /**
     * @brief Нормализовать gain аудио данных
     * @param audioData Аудио данные
     * @param targetLevel Целевой уровень (0.0-1.0)
     * @return Нормализованные данные
     */
    std::vector<float> normalizeGain(const std::vector<float>& audioData, float targetLevel = 0.95f);
    
    /**
     * @brief Получить статистику последней операции
     */
    const CreatedInstrumentInfo& getLastOperationInfo() const { return lastInfo; }
    
private:
    AutoSampleConfig config;
    CreatedInstrumentInfo lastInfo;
    
    NKSFImporter nksfImporter;
    OGGImporter oggImporter;
    std::unique_ptr<juce::AudioFormatManager> formatManager;
    
    // Вспомогательные методы
    void initializeFormatManager();
    std::vector<float> loadAudioFile(const std::filesystem::path& filePath);
    
    std::optional<uint8_t> extractRootNote(
        const std::filesystem::path& filePath,
        const std::vector<float>& audioData,
        uint32_t sampleRate);
    
    std::map<std::wstring, std::vector<std::filesystem::path>> groupFilesByInstrument(
        const std::filesystem::path& directory);
    
    std::vector<std::pair<uint8_t, std::filesystem::path>> sortFilesByPitch(
        const std::vector<std::filesystem::path>& files);
    
    void assignVelocityLayers(
        Sample::SampleInstrument& instrument,
        const std::vector<std::filesystem::path>& files);
    
    void assignRoundRobin(
        Sample::SampleInstrument& instrument,
        const std::vector<std::filesystem::path>& files);
    
    // Алгоритмы анализа питча
    float calculateAutocorrelation(const std::vector<float>& data, int lag);
    float yinAlgorithm(const std::vector<float>& data, uint32_t sampleRate);
    float mpmAlgorithm(const std::vector<float>& data, uint32_t sampleRate);
    
    // Логирование
    void logDebug(const std::wstring& message);
    void logWarning(const std::wstring& message);
    void logError(const std::wstring& message);
};

/**
 * @brief Фабрика инструментов для массового создания
 * 
 * Позволяет создавать инструменты в фоне с прогрессом,
 * кэшированием результатов и обработкой ошибок.
 */
class InstrumentFactory
{
public:
    InstrumentFactory() = default;
    ~InstrumentFactory() = default;
    
    /**
     * @brief Статистика фабрики
     */
    struct FactoryStats
    {
        size_t totalProcessed = 0;          ///< Всего обработано
        size_t successful = 0;              ///< Успешно создано
        size_t failed = 0;                  ///< Ошибки
        size_t skipped = 0;                 ///< Пропущено
        double averageProcessingTime = 0.0; ///< Среднее время обработки (сек)
        size_t totalMemoryUsed = 0;         ///< Использовано памяти (байты)
    };
    
    /**
     * @brief Добавить задачу на создание инструмента
     * @param path Путь к файлу или папке
     * @param priority Приоритет задачи (0-100)
     */
    void queueInstrument(const std::filesystem::path& path, uint8_t priority = 50);
    
    /**
     * @brief Запустить обработку очереди
     * @param config Конфигурация
     * @param progressCallback Callback прогресса
     * @param completionCallback Callback завершения
     */
    void processQueue(
        const AutoSampleConfig& config,
        std::function<void(size_t current, size_t total, const std::wstring& status)> progressCallback,
        std::function<void(const FactoryStats& stats)> completionCallback);
    
    /**
     * @brief Остановить обработку
     */
    void stopProcessing();
    
    /**
     * @brief Получить текущую статистику
     */
    const FactoryStats& getStats() const { return stats; }
    
    /**
     * @brief Получить созданные инструменты
     */
    const std::vector<std::unique_ptr<Sample::SampleInstrument>>& getCreatedInstruments() const;
    
private:
    struct QueuedTask
    {
        std::filesystem::path path;
        uint8_t priority;
        std::chrono::steady_clock::time_point queuedTime;
    };
    
    std::vector<QueuedTask> taskQueue;
    std::vector<std::unique_ptr<Sample::SampleInstrument>> createdInstruments;
    FactoryStats stats;
    std::atomic<bool> isProcessing{false};
    std::atomic<bool> shouldStop{false};
    
    AutoSampler sampler;
    
    void processTask(const QueuedTask& task, const AutoSampleConfig& config);
};

} // namespace Aurora::Importer
