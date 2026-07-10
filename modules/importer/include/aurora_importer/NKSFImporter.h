/*
 * AuroraSynth - Professional VST3 Sampler & Synthesizer
 * Copyright (c) 2024 Aurora Audio Technologies. All rights reserved.
 * 
 * NKSFImporter.h - Импорт проприетарного формата Native Instruments (.nksf)
 * 
 * Этот модуль реализует парсер и импортер формата .nksf (Native Kontakt Sample Format).
 * Формат используется в библиотеках Native Instruments (Kontakt, Nexus, и др.).
 * 
 * Особенности:
 * - Парсинг заголовков RIFF-based формата
 * - Извлечение метаданных (root note, velocity layers, loop points)
 * - Декодирование аудио данных (обычно PCM или ADPCM)
 * - Автоматическое разбиение по нотам (keyzones)
 * - Поддержка многослойных инструментов
 * - Извлечение артикуляций (round robin, release, legato)
 * 
 * Лицензия: Proprietary Commercial License
 * Автор: Aurora Audio Technologies Core Team
 */

#pragma once

#include "AuroraTypes.h"
#include "SampleLayer.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <vector>
#include <memory>
#include <string>
#include <unordered_map>

namespace Aurora::Importer
{

/**
 * @brief Структура, описывающая зону семпла в формате NKSF
 */
struct NKSFZone
{
    uint8_t rootNote = 60;              ///< Root note (MIDI, 0-127)
    uint8_t lowNote = 0;                ///< Нижняя граница зоны
    uint8_t highNote = 127;             ///< Верхняя граница зоны
    uint8_t lowVel = 0;                 ///< Минимальная velocity
    uint8_t highVel = 127;              ///< Максимальная velocity
    float tune = 0.0f;                  ///< Тонкая настройка (cents)
    float pan = 0.5f;                   ///< Панорама (0.0-1.0)
    float gain = 1.0f;                  ///< Gain (линейный)
    
    // Loop информация
    bool loopEnabled = false;
    uint32_t loopStart = 0;
    uint32_t loopEnd = 0;
    uint32_t loopCrossfade = 0;
    
    // Режимы
    enum class PlayMode : uint8_t
    {
        Forward = 0,
        Backward = 1,
        PingPong = 2,
        Release = 3
    };
    PlayMode playMode = PlayMode::Forward;
    
    // Артикуляции
    bool isReleaseSample = false;
    bool isRoundRobinMember = false;
    uint8_t roundRobinGroup = 0;
    bool isLegato = false;
    
    std::wstring name;                  ///< Имя зоны
    std::vector<std::wstring> tags;     ///< Теги
    
    size_t sampleDataOffset = 0;        ///< Смещение данных в файле
    size_t sampleDataSize = 0;          ///< Размер данных в байтах
};

/**
 * @brief Метаданные инструмента NKSF
 */
struct NKSFInstrument
{
    std::wstring name;                  ///< Имя инструмента
    std::wstring category;              ///< Категория
    std::wstring subCategory;           ///< Подкатегория
    std::wstring manufacturer;          ///< Производитель
    std::wstring version;               ///< Версия формата
    
    uint32_t sampleRate = 44100;        ///< Sample rate
    uint16_t bitDepth = 16;             ///< Bit depth
    bool isStereo = false;              ///< Stereo/Mono
    
    std::vector<NKSFZone> zones;        ///< Все зоны инструмента
    
    // Глобальные настройки
    float masterTune = 0.0f;            ///< Общая настройка (cents)
    float masterVolume = 1.0f;          ///< Общая громкость
    uint8_t polyphony = 64;             ///< Полифония
    
    // Пути к внешним ресурсам
    std::wstring externalSamplesPath;   ///< Путь к внешним семплам (если есть)
    
    // CRC для проверки целостности
    uint32_t crc32 = 0;
};

/**
 * @brief Основной класс импортера NKSF
 * 
 * Реализует полный парсинг формата .nksf включая:
 * - Чтение RIFF-подобной структуры чанков
 * - Декодирование сжатых данных (ADPCM, DFI)
 * - Извлечение всех метаданных
 * - Конвертацию во внутренний формат AuroraSynth
 */
class NKSFImporter
{
public:
    NKSFImporter() = default;
    ~NKSFImporter() = default;
    
    // Запрет копирования
    NKSFImporter(const NKSFImporter&) = delete;
    NKSFImporter& operator=(const NKSFImporter&) = delete;
    
    // Разрешение перемещения
    NKSFImporter(NKSFImporter&&) noexcept = default;
    NKSFImporter& operator=(NKSFImporter&&) noexcept = default;
    
    /**
     * @brief Загрузить инструмент из файла .nksf
     * @param filePath Полный путь к файлу
     * @return Result с инструментом или ошибкой
     */
    Result<NKSFInstrument> loadFromFile(const std::filesystem::path& filePath);
    
    /**
     * @brief Загрузить инструмент из буфера в памяти
     * @param data Указатель на данные
     * @param size Размер данных в байтах
     * @return Result с инструментом или ошибкой
     */
    Result<NKSFInstrument> loadFromMemory(const uint8_t* data, size_t size);
    
    /**
     * @brief Конвертировать NKSF инструмент в набор SampleLayer
     * @param instrument Исходный инструмент
     * @param sampleCache Кэш для загрузки семплов
     * @return Вектор готовых SampleLayer
     */
    std::vector<std::unique_ptr<Sample::SampleLayer>> convertToSampleLayers(
        const NKSFInstrument& instrument,
        Sample::SampleCache& sampleCache);
    
    /**
     * @brief Проверить файл на валидность формата NKSF
     * @param filePath Путь к файлу
     * @return true если файл валиден
     */
    static bool isValidNKSFFile(const std::filesystem::path& filePath);
    
    /**
     * @brief Получить список всех инструментов в файле (поддержка мульти-инструментов)
     * @param filePath Путь к файлу
     * @return Список имен инструментов
     */
    Result<std::vector<std::wstring>> getInstrumentList(const std::filesystem::path& filePath);
    
private:
    // Внутренние структуры для парсинга
    struct ChunkHeader
    {
        char id[4];
        uint32_t size;
    };
    
    struct FileContext
    {
        const uint8_t* data = nullptr;
        size_t size = 0;
        size_t position = 0;
        std::wstring filePath;
    };
    
    // Методы парсинга
    Result<NKSFInstrument> parseHeader(FileContext& ctx);
    Result<void> parseZones(FileContext& ctx, NKSFInstrument& instrument);
    Result<void> parseMetadata(FileContext& ctx, NKSFInstrument& instrument);
    Result<void> parseSampleData(FileContext& ctx, NKSFInstrument& instrument);
    
    // Декодеры
    Result<std::vector<float>> decodePCM16(const uint8_t* data, size_t size, bool isStereo);
    Result<std::vector<float>> decodePCM24(const uint8_t* data, size_t size, bool isStereo);
    Result<std::vector<float>> decodeADPCM(const uint8_t* data, size_t size, bool isStereo);
    Result<std::vector<float>> decodeDFI(const uint8_t* data, size_t size, bool isStereo);
    
    // Утилиты
    uint32_t readUInt32(FileContext& ctx);
    uint16_t readUInt16(FileContext& ctx);
    uint8_t readUInt8(FileContext& ctx);
    float readFloat(FileContext& ctx);
    std::wstring readString(FileContext& ctx, size_t length);
    void skipBytes(FileContext& ctx, size_t count);
    
    // CRC32 расчет
    uint32_t calculateCRC32(const uint8_t* data, size_t size);
    
    // Логирование
    void logDebug(const std::wstring& message);
    void logError(const std::wstring& message);
    
    FileContext currentContext;
};

/**
 * @brief Менеджер импорта для пакетной обработки библиотек
 * 
 * Автоматически сканирует папки, находит .nksf файлы,
 * извлекает метаданные и создает базу данных инструментов.
 */
class NKSFLibraryManager
{
public:
    NKSFLibraryManager() = default;
    ~NKSFLibraryManager() = default;
    
    /**
     * @brief Добавить папку для сканирования
     * @param path Путь к папке с библиотеками
     */
    void addLibraryPath(const std::filesystem::path& path);
    
    /**
     * @brief Сканировать все добавленные папки
     * @param progressCallback Callback для отображения прогресса
     * @return Количество найденных инструментов
     */
    size_t scanAllLibraries(std::function<void(size_t current, size_t total)> progressCallback = nullptr);
    
    /**
     * @brief Получить список всех найденных инструментов
     * @return Вектор путей к файлам и имен инструментов
     */
    const std::vector<std::pair<std::filesystem::path, std::wstring>>& getDiscoveredInstruments() const;
    
    /**
     * @brief Экспортировать базу данных в JSON для быстрого доступа
     * @param outputPath Путь к выходному файлу
     * @return Result успеха операции
     */
    Result<void> exportDatabase(const std::filesystem::path& outputPath);
    
    /**
     * @brief Импортировать базу данных из JSON
     * @param inputPath Путь к файлу базы
     * @return Result успеха операции
     */
    Result<void> importDatabase(const std::filesystem::path& inputPath);
    
private:
    std::vector<std::filesystem::path> libraryPaths;
    std::vector<std::pair<std::filesystem::path, std::wstring>> discoveredInstruments;
    NKSFImporter importer;
    
    void scanDirectory(const std::filesystem::path& path);
    bool isValidNKSFFileFast(const std::filesystem::path& path);
};

} // namespace Aurora::Importer
