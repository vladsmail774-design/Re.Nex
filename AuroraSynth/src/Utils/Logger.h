// ============================================================================
// Logger.h - Система логирования для AuroraSynth
// ============================================================================
// 
// Профессиональная система логирования с поддержкой:
// - Многопоточной безопасности
// - Ротации файлов
// - Различных уровней логирования
// - Асинхронной записи
// - Форматированного вывода
//
// @file Logger.h
// @module Utils
// @version 1.0.0
// ============================================================================

#pragma once

#include "AuroraTypes.h"
#include "AuroraConstants.h"
#include <string>
#include <string_view>
#include <memory>
#include <mutex>
#include <queue>
#include <thread>
#include <atomic>
#include <fstream>
#include <chrono>
#include <functional>
#include <source_location>

namespace aurora::utils {

/**
 * @brief Уровни важности логов
 */
using LogLevel = constants::LogLevel;

/**
 * @brief Структура сообщения лога
 */
struct LogMessage final
{
    LogLevel level;                                    ///< Уровень важности
    std::string message;                               ///< Текст сообщения
    std::string category;                              ///< Категория (модуль)
    std::chrono::system_clock::time_point timestamp;   ///< Временная метка
    std::source_location location;                     ///< Место вызова (файл, строка, функция)
    std::thread::id threadId;                          ///< ID потока
    
    LogMessage(
        LogLevel lvl,
        std::string msg,
        std::string cat = "Default",
        std::source_location loc = std::source_location::current()
    )
        : level(lvl)
        , message(std::move(msg))
        , category(std::move(cat))
        , timestamp(std::chrono::system_clock::now())
        , location(loc)
        , threadId(std::this_thread::get_id())
    {}
};

/**
 * @brief Интерфейс получателя логов (sink)
 */
class ILogSink
{
public:
    virtual ~ILogSink() = default;
    
    /**
     * @brief Записать сообщение лога
     * @param message Сообщение для записи
     */
    virtual void write(const LogMessage& message) = 0;
    
    /**
     * @brief Flush буферов
     */
    virtual void flush() = 0;
};

/**
 * @brief Получатель логов в файл с ротацией
 */
class FileLogSink final : public ILogSink
{
public:
    /**
     * @brief Конструктор
     * @param basePath Базовый путь для файлов лога
     * @param fileName Имя файла лога
     * @param maxFileSizeMB Максимальный размер файла в MB
     * @param rotationCount Количество файлов для ротации
     */
    explicit FileLogSink(
        const std::string& basePath,
        const std::string& fileName = "aurorasynth.log",
        size_t maxFileSizeMB = 10,
        uint8 rotationCount = 5
    );
    
    ~FileLogSink() override;
    
    AURORA_DISABLE_COPY(FileLogSink)
    AURORA_DEFAULT_MOVE(FileLogSink)
    
    void write(const LogMessage& message) override;
    void flush() override;

private:
    void rotateFiles();
    void openNewFile();
    [[nodiscard]] std::string generateFilename() const;
    [[nodiscard]] size_t getCurrentFileSize() const;
    
    std::string m_basePath;
    std::string m_fileName;
    size_t m_maxFileSizeBytes;
    uint8 m_rotationCount;
    
    std::ofstream m_currentFile;
    mutable std::mutex m_fileMutex;
    size_t m_currentFileSize{0};
};

/**
 * @brief Получатель логов в debug output (Windows OutputDebugString)
 */
class DebugOutputSink final : public ILogSink
{
public:
    void write(const LogMessage& message) override;
    void flush() override {}
};

/**
 * @brief Основной класс логгера
 * 
 * Реализует асинхронное логирование с использованием очереди сообщений
 * и выделенного потока для записи. Это минимизирует влияние на audio thread.
 */
class Logger final
{
public:
    /**
     * @brief Получить единственный экземпляр логгера (Singleton)
     * @return Ссылка на Logger
     */
    [[nodiscard]] static Logger& getInstance();
    
    ~Logger();
    
    AURORA_DISABLE_COPY(Logger)
    AURORA_DISABLE_MOVE(Logger)
    
    /**
     * @brief Инициализация логгера
     * @param logPath Путь для файлов лога
     * @param minLevel Минимальный уровень логирования
     * @param enableAsync Включить асинхронную запись
     * @return true если успешно
     */
    bool initialize(
        const std::string& logPath,
        LogLevel minLevel = constants::DEFAULT_LOG_LEVEL,
        bool enableAsync = true
    );
    
    /**
     * @brief Остановка логгера
     */
    void shutdown();
    
    /**
     * @brief Добавить получатель логов
     * @param sink Умный указатель на ILogSink
     */
    void addSink(std::unique_ptr<ILogSink> sink);
    
    /**
     * @brief Установить минимальный уровень логирования
     * @param level Минимальный уровень
     */
    void setMinLogLevel(LogLevel level);
    
    /**
     * @brief Получить текущий минимальный уровень
     * @return Текущий минимальный уровень
     */
    [[nodiscard]] LogLevel getMinLogLevel() const noexcept;
    
    /**
     * @brief Установить фильтр по категориям
     * @param categories Список разрешённых категорий
     */
    void setCategoryFilter(const std::vector<std::string>& categories);
    
    // =========================================================================
    // Методы логирования (основные)
    // =========================================================================
    
    /**
     * @brief Записать сообщение уровня Trace
     * @param message Текст сообщения
     * @param category Категория
     * @param location Информация о месте вызова (автоматически)
     */
    void trace(
        std::string_view message,
        const std::string& category = "Default",
        std::source_location location = std::source_location::current()
    );
    
    /**
     * @brief Записать сообщение уровня Debug
     */
    void debug(
        std::string_view message,
        const std::string& category = "Default",
        std::source_location location = std::source_location::current()
    );
    
    /**
     * @brief Записать сообщение уровня Info
     */
    void info(
        std::string_view message,
        const std::string& category = "Default",
        std::source_location location = std::source_location::current()
    );
    
    /**
     * @brief Записать сообщение уровня Warning
     */
    void warning(
        std::string_view message,
        const std::string& category = "Default",
        std::source_location location = std::source_location::current()
    );
    
    /**
     * @brief Записать сообщение уровня Error
     */
    void error(
        std::string_view message,
        const std::string& category = "Default",
        std::source_location location = std::source_location::current()
    );
    
    /**
     * @brief Записать сообщение уровня Fatal
     */
    void fatal(
        std::string_view message,
        const std::string& category = "Default",
        std::source_location location = std::source_location::current()
    );
    
    // =========================================================================
    // Методы логирования с форматированием
    // =========================================================================
    
    /**
     * @brief Записать форматированное сообщение
     * @tparam Args Типы аргументов
     * @param level Уровень логирования
     * @param format Строка формата
     * @param args Аргументы
     */
    template<typename... Args>
    void logFormatted(
        LogLevel level,
        std::string_view format,
        Args&&... args
    );
    
    // =========================================================================
    // Статистика
    // =========================================================================
    
    /**
     * @brief Получить количество записанных сообщений
     * @return Общее количество сообщений
     */
    [[nodiscard]] uint64 getMessageCount() const noexcept;
    
    /**
     * @brief Получить количество сообщений по уровням
     * @return Массив количеств по уровням
     */
    [[nodiscard]] std::array<uint64, 6> getMessagesByLevel() const noexcept;
    
    /**
     * @brief Проверить, работает ли логгер
     * @return true если логгер активен
     */
    [[nodiscard]] bool isRunning() const noexcept;

private:
    Logger() = default;
    
    void workerThreadFunc();
    void enqueueMessage(LogMessage message);
    [[nodiscard]] std::string formatMessage(const LogMessage& message) const;
    [[nodiscard]] std::string levelToString(LogLevel level) const;
    [[nodiscard]] std::string timePointToString(const std::chrono::system_clock::time_point& tp) const;
    
    std::vector<std::unique_ptr<ILogSink>> m_sinks;
    std::queue<LogMessage> m_messageQueue;
    mutable std::mutex m_queueMutex;
    std::condition_variable m_queueCondition;
    
    std::thread m_workerThread;
    std::atomic<bool> m_running{false};
    std::atomic<bool> m_shutdownRequested{false};
    
    std::atomic<LogLevel> m_minLogLevel{constants::DEFAULT_LOG_LEVEL};
    std::vector<std::string> m_categoryFilter;
    mutable std::mutex m_filterMutex;
    
    std::array<std::atomic<uint64>, 6> m_messageCounts{};
};

// ============================================================================
// Макросы для удобного логирования
// ============================================================================

#define AURORA_LOG_TRACE(msg) \
    aurora::utils::Logger::getInstance().trace(msg, __func__)

#define AURORA_LOG_DEBUG(msg) \
    aurora::utils::Logger::getInstance().debug(msg, __func__)

#define AURORA_LOG_INFO(msg) \
    aurora::utils::Logger::getInstance().info(msg, __func__)

#define AURORA_LOG_WARNING(msg) \
    aurora::utils::Logger::getInstance().warning(msg, __func__)

#define AURORA_LOG_ERROR(msg) \
    aurora::utils::Logger::getInstance().error(msg, __func__)

#define AURORA_LOG_FATAL(msg) \
    aurora::utils::Logger::getInstance().fatal(msg, __func__)

#define AURORA_LOG_CATEGORY_TRACE(cat, msg) \
    aurora::utils::Logger::getInstance().trace(msg, cat)

#define AURORA_LOG_CATEGORY_DEBUG(cat, msg) \
    aurora::utils::Logger::getInstance().debug(msg, cat)

#define AURORA_LOG_CATEGORY_INFO(cat, msg) \
    aurora::utils::Logger::getInstance().info(msg, cat)

#define AURORA_LOG_CATEGORY_WARNING(cat, msg) \
    aurora::utils::Logger::getInstance().warning(msg, cat)

#define AURORA_LOG_CATEGORY_ERROR(cat, msg) \
    aurora::utils::Logger::getInstance().error(msg, cat)

#define AURORA_LOG_CATEGORY_FATAL(cat, msg) \
    aurora::utils::Logger::getInstance().fatal(msg, cat)

// ============================================================================
// RAII обёртка для логирования времени выполнения
// ============================================================================

/**
 * @brief RAII класс для логирования времени выполнения блока кода
 */
class ScopedTimer final
{
public:
    /**
     * @brief Конструктор
     * @param operationName Название операции для логирования
     * @param category Категория лога
     * @param level Уровень логирования
     */
    explicit ScopedTimer(
        std::string_view operationName,
        const std::string& category = "Performance",
        LogLevel level = LogLevel::Info
    );
    
    /**
     * @brief Деструктор - логирует время выполнения
     */
    ~ScopedTimer();
    
    AURORA_DISABLE_COPY(ScopedTimer)
    AURORA_DISABLE_MOVE(ScopedTimer)

private:
    std::string m_operationName;
    std::string m_category;
    LogLevel m_level;
    std::chrono::steady_clock::time_point m_startTime;
};

// Макрос для удобного использования
#define AURORA_SCOPED_TIMER(operation) \
    const aurora::utils::ScopedTimer AURORA_CONCAT(timer_, __LINE__)(operation)

#define AURORA_SCOPED_TIMER_CATEGORY(operation, cat) \
    const aurora::utils::ScopedTimer AURORA_CONCAT(timer_, __LINE__)(operation, cat)

} // namespace aurora::utils
