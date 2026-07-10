#pragma once

#include "SampleLayer.h"
#include "../Core/AuroraTypes.h"
#include "../Core/AuroraConstants.h"
#include <vector>
#include <memory>
#include <algorithm>
#include <cmath>

namespace Aurora::Sampler
{
    using namespace Aurora::Core;
    using namespace Aurora::Audio;

    /**
     * @brief Определяет зону воспроизведения сэмпла.
     * 
     * Зона - это базовая единица маппинга в сэмплере. Она связывает диапазон MIDI-клавиш
     * и диапазон скоростей нажатия (velocity) с конкретным аудиосэмплом.
     * 
     * Особенности:
     * - Поддержка перекрывающихся зон (для слоёв velocity или crossfade)
     * - Настройка Root Key для питч-шифтинга
     * - Fine tune и глобальный gain
     * - Режимы триггера (Attack, Release)
     */
    struct SampleZone
    {
        // Идентификатор зоны
        ZoneID id;

        // Ссылка на слой с данными сэмпла
        std::shared_ptr<SampleLayer> layer;

        // Диапазон MIDI нот [min, max]
        uint8_t keyMin;
        uint8_t keyMax;

        // Диапазон Velocity [min, max]
        uint8_t velocityMin;
        uint8_t velocityMax;

        // Root key сэмпла (нота, при которой питч оригинальный)
        uint8_t rootKey;

        // Настройки воспроизведения
        float fineTune;       // Цент (1/100 полутона)
        float gaindB;         // Громкость в дБ
        bool  reverse;        // Воспроизведение назад
        float sampleStart;    // Начало сэмпла (0.0 - 1.0)
        float sampleEnd;      // Конец сэмпла (0.0 - 1.0)

        // Режим триггера
        enum class TriggerMode
        {
            Attack,           // Обычное воспроизведение при нажатии
            Release,          // Воспроизведение при отпускании (release samples)
            Continuous        // Для лупов, которые играют постоянно (drone)
        };
        TriggerMode triggerMode;

        // Key Switch группа (опционально)
        // Если != NO_KEY_SWITCH, зона активна только когда активна эта KS группа
        int32_t keySwitchGroup; 

        // Приоритет зоны (важно при пересечении зон)
        int32_t priority;

        // Crossfade параметры для velocity
        bool useVelocityCrossfade;
        float crossfadeMin;
        float crossfadeMax;

        SampleZone()
            : id(0)
            , layer(nullptr)
            , keyMin(0)
            , keyMax(127)
            , velocityMin(0)
            , velocityMax(127)
            , rootKey(60) // C4
            , fineTune(0.0f)
            , gaindB(0.0f)
            , reverse(false)
            , sampleStart(0.0f)
            , sampleEnd(1.0f)
            , triggerMode(TriggerMode::Attack)
            , keySwitchGroup(NO_KEY_SWITCH)
            , priority(0)
            , useVelocityCrossfade(false)
            , crossfadeMin(0.0f)
            , crossfadeMax(0.0f)
        {}

        /**
         * @brief Проверка, попадает ли нота и velocity в эту зону
         */
        [[nodiscard]] inline bool contains(uint8_t note, uint8_t vel) const noexcept
        {
            return (note >= keyMin && note <= keyMax) &&
                   (vel >= velocityMin && vel <= velocityMax);
        }

        /**
         * @brief Проверка только по ноте (для release триггеров)
         */
        [[nodiscard]] inline bool containsKey(uint8_t note) const noexcept
        {
            return (note >= keyMin && note <= keyMax);
        }

        /**
         * @brief Расчет коэффициента питча на основе сыгранной ноты
         * @param playedNote Сыгранная MIDI нота
         * @return Множитель частоты (семплы/сэмпл)
         */
        [[nodiscard]] inline float calculatePitchRatio(uint8_t playedNote) const noexcept
        {
            // Базовый расчет: 2 ^ ((playedNote - rootKey) / 12)
            const int semitones = static_cast<int>(playedNote) - static_cast<int>(rootKey);
            float ratio = std::pow(2.0f, static_cast<float>(semitones) / 12.0f);

            // Добавляем Fine Tune
            if (fineTune != 0.0f)
            {
                ratio *= std::pow(2.0f, fineTune / 1200.0f);
            }

            return ratio;
        }

        /**
         * @brief Расчет_gain линейного коэффициента из дБ
         */
        [[nodiscard]] inline float calculateLinearGain() const noexcept
        {
            if (gaindB <= -96.0f) return 0.0f;
            return std::pow(10.0f, gaindB / 20.0f);
        }

        /**
         * @brief Расчет веса для velocity crossfade (0.0 - 1.0)
         */
        [[nodiscard]] inline float calculateVelocityWeight(uint8_t vel) const noexcept
        {
            if (!useVelocityCrossfade)
            {
                return (vel >= velocityMin && vel <= velocityMax) ? 1.0f : 0.0f;
            }

            float normVel = static_cast<float>(vel) / 127.0f;
            float minNorm = crossfadeMin;
            float maxNorm = crossfadeMax;

            if (normVel <= minNorm) return 0.0f;
            if (normVel >= maxNorm) return 1.0f;

            // Плавная кривая (sinusoidal)
            float t = (normVel - minNorm) / (maxNorm - minNorm);
            return 0.5f * (1.0f - std::cos(t * static_cast<float>(M_PI)));
        }
    };

    /**
     * @brief Менеджер активной зоны для конкретного голоса
     * 
     * Хранит состояние воспроизведения конкретной зоны внутри голоса.
     * Используется VoiceManager'ом для управления жизненным циклом.
     */
    struct ActiveZoneState
    {
        const SampleZone* zone;
        std::unique_ptr<LayerPlayer> player;
        bool isReleased;
        float currentGain;

        ActiveZoneState()
            : zone(nullptr)
            , player(nullptr)
            , isReleased(false)
            , currentGain(0.0f)
        {}

        ActiveZoneState(const SampleZone* z, std::unique_ptr<LayerPlayer> p)
            : zone(z)
            , player(std::move(p))
            , isReleased(false)
            , currentGain(1.0f)
        {}

        // Move constructor
        ActiveZoneState(ActiveZoneState&& other) noexcept
            : zone(other.zone)
            , player(std::move(other.player))
            , isReleased(other.isReleased)
            , currentGain(other.currentGain)
        {}

        // Move assignment
        ActiveZoneState& operator=(ActiveZoneState&& other) noexcept
        {
            if (this != &other)
            {
                zone = other.zone;
                player = std::move(other.player);
                isReleased = other.isReleased;
                currentGain = other.currentGain;
            }
            return *this;
        }

        // Запрет копирования
        ActiveZoneState(const ActiveZoneState&) = delete;
        ActiveZoneState& operator=(const ActiveZoneState&) = delete;
    };

} // namespace Aurora::Sampler
