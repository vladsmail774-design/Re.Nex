#include "SampleInstrument.h"
#include <algorithm>
#include <stdexcept>

namespace Aurora::Sampler
{
    using namespace Aurora::Core;

    //==============================================================================
    SampleInstrument::SampleInstrument(const std::string& name)
        : m_name(name)
        , m_activeKeySwitches()
        , m_roundRobinCounters()
        , m_noteCache()
        , m_cacheValid(false)
    {
        // Инициализация кэш-массива пустыми векторами
        for (auto& vec : m_noteCache)
        {
            vec.clear();
        }
    }

    //==============================================================================
    Result<ZoneID> SampleInstrument::addZone(std::shared_ptr<SampleZone> zone)
    {
        if (!zone)
        {
            return Error("SampleInstrument::addZone: nullptr zone");
        }

        if (!zone->layer)
        {
            return Error("SampleInstrument::addZone: zone has no layer");
        }

        // Генерируем уникальный ID
        ZoneID newId = m_nextZoneId.fetch_add(1);
        zone->id = newId;

        // Добавляем в коллекцию
        m_zones.emplace(newId, std::move(zone));

        // Инвалидируем кэш
        m_cacheValid = false;

        return Result<ZoneID>::success(newId);
    }

    //==============================================================================
    Result<void> SampleInstrument::removeZone(ZoneID zoneId)
    {
        auto it = m_zones.find(zoneId);
        if (it == m_zones.end())
        {
            return Error("SampleInstrument::removeZone: zone not found");
        }

        m_zones.erase(it);
        m_cacheValid = false;

        return Result<void>::success();
    }

    //==============================================================================
    std::vector<SampleZone*> SampleInstrument::getZonesForNote(
        uint8_t note,
        uint8_t velocity,
        const std::vector<int32_t>& activeKeySwitches)
    {
        std::vector<SampleZone*> result;

        // Если есть активные KS, используем их, иначе берем текущие
        const auto& ksToUse = activeKeySwitches.empty() 
            ? m_activeKeySwitches 
            : activeKeySwitches;

        // Проверяем кэш
        if (m_cacheValid && !m_noteCache[note].empty())
        {
            for (auto* zone : m_noteCache[note])
            {
                if (zone->contains(note, velocity) && isZoneActive(*zone))
                {
                    result.push_back(zone);
                }
            }
            
            if (!result.empty())
            {
                return result;
            }
        }

        // Если кэш не валиден или пуст, ищем по всем зонам
        for (auto& [id, zone] : m_zones)
        {
            if (zone->contains(note, velocity) && isZoneActive(*zone))
            {
                result.push_back(zone.get());
            }
        }

        // Сортируем по приоритету (выше приоритет = раньше в списке)
        std::sort(result.begin(), result.end(), 
            [](const SampleZone* a, const SampleZone* b) 
            {
                return a->priority > b->priority;
            });

        return result;
    }

    //==============================================================================
    std::vector<SampleZone*> SampleInstrument::getReleaseZonesForNote(uint8_t note)
    {
        std::vector<SampleZone*> result;

        for (auto& [id, zone] : m_zones)
        {
            if (zone->triggerMode == SampleZone::TriggerMode::Release &&
                zone->containsKey(note) &&
                isZoneActive(*zone))
            {
                result.push_back(zone.get());
            }
        }

        return result;
    }

    //==============================================================================
    std::vector<SampleZone*> SampleInstrument::getContinuousZones()
    {
        std::vector<SampleZone*> result;

        for (auto& [id, zone] : m_zones)
        {
            if (zone->triggerMode == SampleZone::TriggerMode::Continuous &&
                isZoneActive(*zone))
            {
                result.push_back(zone.get());
            }
        }

        return result;
    }

    //==============================================================================
    SampleZone* SampleInstrument::getNextRoundRobinZone(ZoneID zoneId)
    {
        auto it = m_zones.find(zoneId);
        if (it == m_zones.end())
        {
            return nullptr;
        }

        const auto& currentZone = it->second;
        int32_t groupId = currentZone->keySwitchGroup;
        
        if (groupId == NO_KEY_SWITCH)
        {
            // Нет группы, ищем все зоны с тем же диапазоном нот
            // Это упрощенная логика RR без явных групп
            std::vector<SampleZone*> similarZones;
            for (auto& [id, zone] : m_zones)
            {
                if (zone->keyMin == currentZone->keyMin &&
                    zone->keyMax == currentZone->keyMax &&
                    zone->velocityMin == currentZone->velocityMin &&
                    zone->velocityMax == currentZone->velocityMax &&
                    id != zoneId)
                {
                    similarZones.push_back(zone.get());
                }
            }

            if (similarZones.empty())
            {
                return nullptr;
            }

            // Получаем или инициализируем счетчик для этой "виртуальной" группы
            auto counterIt = m_roundRobinCounters.find(groupId);
            size_t currentIndex = (counterIt != m_roundRobinCounters.end()) 
                ? counterIt->second 
                : 0;

            size_t nextIndex = currentIndex % similarZones.size();
            m_roundRobinCounters[groupId] = currentIndex + 1;

            return similarZones[nextIndex];
        }
        else
        {
            // Явная группа
            std::vector<SampleZone*> groupZones;
            for (auto& [id, zone] : m_zones)
            {
                if (zone->keySwitchGroup == groupId && id != zoneId)
                {
                    groupZones.push_back(zone.get());
                }
            }

            if (groupZones.empty())
            {
                return nullptr;
            }

            auto counterIt = m_roundRobinCounters.find(groupId);
            size_t currentIndex = (counterIt != m_roundRobinCounters.end()) 
                ? counterIt->second 
                : 0;

            size_t nextIndex = currentIndex % groupZones.size();
            m_roundRobinCounters[groupId] = currentIndex + 1;

            return groupZones[nextIndex];
        }
    }

    //==============================================================================
    void SampleInstrument::activateKeySwitch(int32_t groupId)
    {
        // Проверяем, нет ли уже такой группы
        auto it = std::find(m_activeKeySwitches.begin(), 
                           m_activeKeySwitches.end(), 
                           groupId);
        
        if (it == m_activeKeySwitches.end())
        {
            m_activeKeySwitches.push_back(groupId);
        }
    }

    //==============================================================================
    void SampleInstrument::deactivateKeySwitch(int32_t groupId)
    {
        m_activeKeySwitches.erase(
            std::remove(m_activeKeySwitches.begin(), 
                       m_activeKeySwitches.end(), 
                       groupId),
            m_activeKeySwitches.end());
    }

    //==============================================================================
    const std::vector<int32_t>& SampleInstrument::getActiveKeySwitches() const noexcept
    {
        return m_activeKeySwitches;
    }

    //==============================================================================
    SampleZone* SampleInstrument::getZoneById(ZoneID zoneId)
    {
        auto it = m_zones.find(zoneId);
        return (it != m_zones.end()) ? it->second.get() : nullptr;
    }

    //==============================================================================
    const SampleZone* SampleInstrument::getZoneById(ZoneID zoneId) const
    {
        auto it = m_zones.find(zoneId);
        return (it != m_zones.end()) ? it->second.get() : nullptr;
    }

    //==============================================================================
    std::vector<SampleZone*> SampleInstrument::getAllZones()
    {
        std::vector<SampleZone*> result;
        result.reserve(m_zones.size());

        for (auto& [id, zone] : m_zones)
        {
            result.push_back(zone.get());
        }

        return result;
    }

    //==============================================================================
    std::vector<const SampleZone*> SampleInstrument::getAllZones() const
    {
        std::vector<const SampleZone*> result;
        result.reserve(m_zones.size());

        for (const auto& [id, zone] : m_zones)
        {
            result.push_back(zone.get());
        }

        return result;
    }

    //==============================================================================
    size_t SampleInstrument::getZoneCount() const noexcept
    {
        return m_zones.size();
    }

    //==============================================================================
    void SampleInstrument::clear()
    {
        m_zones.clear();
        m_activeKeySwitches.clear();
        m_roundRobinCounters.clear();
        m_cacheValid = false;

        for (auto& vec : m_noteCache)
        {
            vec.clear();
        }
    }

    //==============================================================================
    const std::string& SampleInstrument::getName() const noexcept
    {
        return m_name;
    }

    //==============================================================================
    void SampleInstrument::setName(const std::string& name)
    {
        m_name = name;
    }

    //==============================================================================
    bool SampleInstrument::isEmpty() const noexcept
    {
        return m_zones.empty();
    }

    //==============================================================================
    void SampleInstrument::optimize()
    {
        rebuildCache();
    }

    //==============================================================================
    void SampleInstrument::rebuildCache()
    {
        // Очищаем кэш
        for (auto& vec : m_noteCache)
        {
            vec.clear();
        }

        // Заполняем кэш для каждой ноты
        for (const auto& [id, zone] : m_zones)
        {
            for (int note = zone->keyMin; note <= zone->keyMax; ++note)
            {
                if (note >= 0 && note < 128)
                {
                    m_noteCache[note].push_back(zone.get());
                }
            }
        }

        // Сортируем каждый список по приоритету
        for (auto& vec : m_noteCache)
        {
            std::sort(vec.begin(), vec.end(),
                [](const SampleZone* a, const SampleZone* b)
                {
                    return a->priority > b->priority;
                });
        }

        m_cacheValid = true;
    }

    //==============================================================================
    bool SampleInstrument::isZoneActive(const SampleZone& zone) const
    {
        // Если зона не привязана к KS группе, она всегда активна
        if (zone.keySwitchGroup == NO_KEY_SWITCH)
        {
            return true;
        }

        // Проверяем, активна ли нужная KS группа
        return std::find(m_activeKeySwitches.begin(), 
                        m_activeKeySwitches.end(),
                        zone.keySwitchGroup) != m_activeKeySwitches.end();
    }

} // namespace Aurora::Sampler
