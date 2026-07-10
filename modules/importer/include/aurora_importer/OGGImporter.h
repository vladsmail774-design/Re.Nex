/*
 * AuroraSynth - Professional VST3 Sampler & Synthesizer
 * Copyright (c) 2024 Aurora Audio Technologies. All rights reserved.
 * 
 * OGGImporter.h - Импорт и анализ формата OGG Vorbis
 * 
 * Этот модуль реализует:
 * - Декодирование OGG Vorbis файлов через libogg/libvorbis
 * - Извлечение метаданных (теги Vorbis Comment)
 * - Автоматическое определение root note по имени файла/тегам
 * - Анализ транзиентов для автоматического разбиения на зоны
 * - Поддержка потокового декодирования для больших файлов
 * 
 * Лицензия: BSD-style (libogg/libvorbis)
 * Автор: Aurora Audio Technologies Core Team
 */

#pragma once

#include "AuroraTypes.h"
#include "SampleLayer.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <vector>
#include <memory>
#include <string>
#include <optional>

namespace Aurora::Importer
{

/**
 * @brief Метаданные из OGG файла (Vorbis Comment)
 */
struct OGGMetadata
{
    std::wstring title;                 ///< Название трека/семпла
    std::wstring artist;                ///< Исполнитель/создатель
    std::wstring album;                 ///< Альбом/библиотека
    std::wstring genre;                 ///< Жанр/категория
    std::wstring comment;               ///< Комментарии
    
    // Специфичные теги для семплов
    std::optional<uint8_t> rootNote;    ///< Root note (если указан в тегах)
    std::optional<uint8_t> lowNote;     ///< Нижняя граница зоны
    std::optional<uint8_t> highNote;    ///< Верхняя граница зоны
    std::optional<uint8_t> lowVel;      ///< Минимальная velocity
    std::optional<uint8_t> highVel;     ///< Максимальная velocity
    
    // Loop информация из тегов
    std::optional<uint32_t> loopStart;  ///< Начало лупа (в сэмплах)
    std::optional<uint32_t> loopEnd;    ///< Конец лупа (в сэмплах)
    std::optional<bool> loopEnabled;    ///< Флаг включения лупа
    
    // Дополнительные теги
    std::map<std::wstring, std::wstring> customTags;
    
    // Техническая информация
    uint32_t sampleRate = 44100;        ///< Sample rate
    uint32_t channels = 2;              ///< Количество каналов
    uint64_t totalSamples = 0;          ///< Общее количество сэмплов
    double duration = 0.0;              ///< Длительность в секундах
    int bitrate = 0;                    ///< Bitrate (kbps)
};

/**
 * @brief Результат анализа транзиентов для авто-разбиения
 */
struct TransientAnalysis
{
    struct Transient
    {
        size_t samplePosition;          ///< Позиция в сэмплах
        double time;                    ///< Время в секундах
        float amplitude;                ///< Амплитуда
        float energy;                   ///< Энергия сигнала
    };
    
    std::vector<Transient> transients;  ///< Найденные транзиенты
    size_t recommendedZones = 0;        ///< Рекомендуемое количество зон
    std::vector<std::pair<size_t, size_t>> zoneBoundaries; ///< Границы зон (start, end)
    
    // Параметры анализа
    float threshold = 0.1f;             ///< Порог обнаружения (0.0-1.0)
    float minDistance = 0.01f;          ///< Минимальное расстояние между транзиентами (сек)
    float sensitivity = 0.5f;           ///< Чувствительность (0.0-1.0)
};

/**
 * @brief Основной класс импортера OGG
 */
class OGGImporter
{
public:
    OGGImporter() = default;
    ~OGGImporter() = default;
    
    // Запрет копирования
    OGGImporter(const OGGImporter&) = delete;
    OGGImporter& operator=(const OGGImporter&) = delete;
    
    // Разрешение перемещения
    OGGImporter(OGGImporter&&) noexcept = default;
    OGGImporter& operator=(OGGImporter&&) noexcept = default;
    
    /**
     * @brief Загрузить и декодировать OGG файл
     * @param filePath Путь к файлу
     * @return Result с декодированными данными (моно или стерео)
     */
    Result<std::vector<float>> decodeFile(const std::filesystem::path& filePath);
    
    /**
     * @brief Загрузить OGG файл с извлечением метаданных
     * @param filePath Путь к файлу
     * @return Pair с метаданными и аудио данными
     */
    Result<std::pair<OGGMetadata, std::vector<float>>> loadWithMetadata(
        const std::filesystem::path& filePath);
    
    /**
     * @brief Потоковое декодирование для больших файлов
     * @param filePath Путь к файлу
     * @param callback Callback для обработки чанков данных
     * @param chunkSize Размер чанка в сэмплах
     * @return Result успеха операции
     */
    Result<void> streamDecode(
        const std::filesystem::path& filePath,
        std::function<void(const float* data, size_t samples, uint32_t channels)> callback,
        size_t chunkSize = 4096);
    
    /**
     * @brief Извлечь только метаданные без декодирования аудио
     * @param filePath Путь к файлу
     * @return Result с метаданными
     */
    Result<OGGMetadata> extractMetadata(const std::filesystem::path& filePath);
    
    /**
     * @brief Автоматически определить root note из имени файла
     * @param filename Имя файла
     * @return Определенный root note или nullopt
     */
    static std::optional<uint8_t> detectRootNoteFromFilename(const std::wstring& filename);
    
    /**
     * @brief Проанализировать транзиенты для авто-разбиения на зоны
     * @param audioData Аудио данные (моно)
     * @param sampleRate Sample rate
     * @param parameters Параметры анализа
     * @return Результат анализа
     */
    TransientAnalysis analyzeTransients(
        const std::vector<float>& audioData,
        uint32_t sampleRate,
        float threshold = 0.1f,
        float minDistance = 0.01f,
        float sensitivity = 0.5f);
    
    /**
     * @brief Создать SampleLayer из OGG файла с авто-конфигурацией
     * @param filePath Путь к файлу
     * @param useTransientAnalysis Использовать ли анализ транзиентов
     * @return Уникальный указатель на SampleLayer или nullptr при ошибке
     */
    std::unique_ptr<Sample::SampleLayer> createSampleLayer(
        const std::filesystem::path& filePath,
        bool useTransientAnalysis = false);
    
    /**
     * @brief Проверить файл на валидность формата OGG
     * @param filePath Путь к файлу
     * @return true если файл валиден
     */
    static bool isValidOGGFile(const std::filesystem::path& filePath);
    
private:
    // Парсинг Vorbis Comment
    Result<OGGMetadata> parseVorbisComment(const uint8_t* data, size_t size);
    
    // Детектирование паттернов в имени файла
    static std::optional<uint8_t> parseNoteFromPattern(const std::wstring& str, const std::wstring& pattern);
    
    // Алгоритм обнаружения транзиентов
    std::vector<size_t> detectTransientPeaks(
        const std::vector<float>& audioData,
        float threshold,
        size_t minDistanceSamples);
    
    // Расчет энергии сигнала в окне
    float calculateEnergy(const std::vector<float>& audioData, size_t start, size_t length);
    
    // Логирование
    void logDebug(const std::wstring& message);
    void logError(const std::wstring& message);
};

/**
 * @brief Менеджер для пакетной обработки OGG библиотек
 * 
 * Автоматически сканирует папки, группирует файлы по инструментам,
 * определяет зоны и создает готовые инструменты.
 */
class OGGLibraryManager
{
public:
    OGGLibraryManager() = default;
    ~OGGLibraryManager() = default;
    
    /**
     * @brief Конфигурация для авто-группировки
     */
    struct GroupingConfig
    {
        bool groupByDirectory = true;           ///< Группировать по папкам
        bool groupByPrefix = true;              ///< Группировать по префиксу имени
        bool autoDetectVelocityLayers = true;   ///< Авто-детект velocity слоев
        bool autoDetectRoundRobin = true;       ///< Авто-детект round robin
        bool analyzeTransients = false;         ///< Анализировать транзиенты
        
        std::wstring velocityPattern = L"_vel"; ///< Паттерн для velocity (напр. "_vel1")
        std::wstring roundRobinPattern = L"_rr";///< Паттерн для RR (напр. "_rr1")
    };
    
    /**
     * @brief Добавить папку для сканирования
     */
    void addLibraryPath(const std::filesystem::path& path);
    
    /**
     * @brief Сканировать и сгруппировать OGG файлы
     * @param config Конфигурация группировки
     * @param progressCallback Callback прогресса
     * @return Количество найденных групп (инструментов)
     */
    size_t scanAndGroup(const GroupingConfig& config, 
                        std::function<void(size_t current, size_t total)> progressCallback = nullptr);
    
    /**
     * @brief Получить список сгруппированных инструментов
     */
    const std::map<std::wstring, std::vector<std::filesystem::path>>& getGroupedInstruments() const;
    
    /**
     * @brief Экспортировать структуру инструментов в JSON
     */
    Result<void> exportStructure(const std::filesystem::path& outputPath);
    
private:
    std::vector<std::filesystem::path> libraryPaths;
    std::map<std::wstring, std::vector<std::filesystem::path>> groupedInstruments;
    OGGImporter importer;
    
    std::wstring extractGroupName(const std::filesystem::path& filePath, const GroupingConfig& config);
    std::wstring extractPrefix(const std::wstring& filename);
    std::optional<uint8_t> extractVelocity(const std::wstring& filename, const std::wstring& pattern);
    std::optional<uint8_t> extractRoundRobin(const std::wstring& filename, const std::wstring& pattern);
};

} // namespace Aurora::Importer
