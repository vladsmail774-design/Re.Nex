#pragma once

#include "SampleZone.h"
#include "../Core/AuroraTypes.h"
#include <vector>
#include <memory>
#include <unordered_map>
#include <string>
#include <atomic>

namespace Aurora::Sampler
{
    using namespace Aurora::Core;

    /**
     * @brief Инструмент - коллекция зон, объединенных в единый playable объект.
     * 
     * SampleInstrument представляет собой законченный музыкальный инструмент,
     * состоящий из множества зон (SampleZone), которые могут быть распределены
     * по клавиатуре, velocity слоям, round robin группам и key switch группам.
     * 
     * Архитектура:
     * - Instrument содержит множество Group'ов (опционально)
     * - Group содержит множество Zone'ов
     * - Zone ссылается на SampleLayer с аудиоданными
     * 
     * Особенности:
     * - Поддержка неограниченного количества зон
     * - Группировка по Round Robin
     * - Key Switch группы для переключения артикуляций
     * - Velocity layers с crossfade
     * - Release samples
     * - Постоянные зоны (drone, ambient)
     */
    class SampleInstrument
    {
    public:
        /**
         * @brief Конструктор инструмента
         * @param name Имя инструмента
         */
        explicit SampleInstrument(const std::string& name = "Untitled Instrument");

        /**
         * @brief Деструктор
         */
        ~SampleInstrument() = default;

        // Запрет копирования, разрешение перемещения
        SampleInstrument(const SampleInstrument&) = delete;
        SampleInstrument& operator=(const SampleInstrument&) = delete;
        SampleInstrument(SampleInstrument&&) noexcept = default;
        SampleInstrument& operator=(SampleInstrument&&) noexcept = default;

        /**
         * @brief Добавление зоны в инструмент
         * @param zone Умный указатель на зону
         * @return ID добавленной зоны или Error при неудаче
         */
        Result<ZoneID> addZone(std::shared_ptr<SampleZone> zone);

        /**
         * @brief Удаление зоны по ID
         * @param zoneId ID зоны для удаления
         * @return Success или Error
         */
        Result<void> removeZone(ZoneID zoneId);

        /**
         * @brief Получение всех зон, подходящих для ноты и velocity
         * @param note MIDI нота (0-127)
         * @param velocity Velocity (0-127)
         * @param activeKeySwitches Активные key switch группы
         * @return Вектор указателей на подходящие зоны
         */
        std::vector<SampleZone*> getZonesForNote(
            uint8_t note,
            uint8_t velocity,
            const std::vector<int32_t>& activeKeySwitches = {});

        /**
         * @brief Получение release зон для ноты
         * @param note MIDI нота
         * @return Вектор release зон
         */
        std::vector<SampleZone*> getReleaseZonesForNote(uint8_t note);

        /**
         * @brief Получение continuous зон (постоянно играющих)
         * @return Вектор continuous зон
         */
        std::vector<SampleZone*> getContinuousZones();

        /**
         * @brief Выбор следующей зоны для Round Robin
         * @param zoneId Текущая зона
         * @return Следующая зона в RR группе или nullptr
         */
        SampleZone* getNextRoundRobinZone(ZoneID zoneId);

        /**
         * @brief Активация Key Switch группы
         * @param groupId ID группы
         */
        void activateKeySwitch(int32_t groupId);

        /**
         * @brief Деактивация Key Switch группы
         * @param groupId ID группы
         */
        void deactivateKeySwitch(int32_t groupId);

        /**
         * @brief Получение всех активных KS групп
         */
        [[nodiscard]] const std::vector<int32_t>& getActiveKeySwitches() const noexcept;

        /**
         * @brief Получение зоны по ID
         */
        SampleZone* getZoneById(ZoneID zoneId);
        const SampleZone* getZoneById(ZoneID zoneId) const;

        /**
         * @brief Получение всех зон
         */
        std::vector<SampleZone*> getAllZones();
        std::vector<const SampleZone*> getAllZones() const;

        /**
         * @brief Количество зон в инструменте
         */
        [[nodiscard]] size_t getZoneCount() const noexcept;

        /**
         * @brief Очистка всех зон
         */
        void clear();

        /**
         * @brief Получение имени инструмента
         */
        [[nodiscard]] const std::string& getName() const noexcept;

        /**
         * @brief Установка имени инструмента
         */
        void setName(const std::string& name);

        /**
         * @brief Проверка, есть ли зоны в инструменте
         */
        [[nodiscard]] bool isEmpty() const noexcept;

        /**
         * @brief Оптимизация структуры зон для быстрого поиска
         * Вызывать после массовых изменений
         */
        void optimize();

    private:
        std::string m_name;
        
        // Все зоны инструмента
        std::unordered_map<ZoneID, std::shared_ptr<SampleZone>> m_zones;

        // Генератор ID
        std::atomic<ZoneID> m_nextZoneId{1};

        // Активные Key Switch группы
        std::vector<int32_t> m_activeKeySwitches;

        // Round Robin счетчики (groupId -> current index)
        std::unordered_map<int32_t, size_t> m_roundRobinCounters;

        // Кэш для быстрого поиска по нотам (оптимизация)
        // note -> список зон для этой ноты
        std::array<std::vector<SampleZone*>, 128> m_noteCache;
        bool m_cacheValid{false};

        /**
         * @brief Построение кэша для быстрого поиска
         */
        void rebuildCache();

        /**
         * @brief Проверка, активна ли зона с учетом KS
         */
        bool isZoneActive(const SampleZone& zone) const;
    };

} // namespace Aurora::Sampler
