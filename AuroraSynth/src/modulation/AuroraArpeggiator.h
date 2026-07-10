#pragma once

/**
 * @file AuroraArpeggiator.h
 * @brief Арпеджиатор с поддержкой аккордов, swing и различных режимов.
 * 
 * Особенности:
 * - Режимы: Up, Down, Up-Down, Random, Chord, Manual
 * - Диапазон: 1-3 октавы
 * - Swing (0-100%)
 * - Gate length (0-100%)
 * - Sync to host BPM
 * - Latch mode (удержание паттерна после отпускания клавиш)
 */

#include <JuceHeader.h>
#include "../Core/AuroraTypes.h"
#include "../Core/AuroraConstants.h"
#include <atomic>
#include <array>
#include <vector>
#include <algorithm>
#include <random>

namespace Aurora::Modulation
{

enum class ArpMode
{
    Up,             // Снизу вверх
    Down,           // Сверху вниз
    UpDown,         // Вверх-вниз
    DownUp,         // Вниз-вверх
    Random,         // Случайный порядок
    Chord,          // Все ноты одновременно
    Manual          // Пользовательский паттерн
};

enum class ArpOctaveRange
{
    One = 1,
    Two = 2,
    Three = 3
};

/**
 * @brief Конфигурация арпеджиатора
 */
struct ArpeggiatorConfig
{
    ArpMode mode{ArpMode::Up};
    ArpOctaveRange octaveRange{ArpOctaveRange::One};
    float swing{0.0f};           // 0..1 (0%..100%)
    float gateLength{0.5f};      // 0..1 (длительность ноты относительно шага)
    int stepResolution{4};       // 4 = 1/16 ноты, 8 = 1/32
    bool latchEnabled{false};    // Удержание паттерна
    float velocityScale{1.0f};   // Множитель velocity выходных нот
    int rootNote{60};            // Root note для транспонирования
    bool transpose{false};       // Транспонировать от root или от нажатых нот
};

/**
 * @brief Структура активной ноты в арпеджиаторе
 */
struct HeldNote
{
    int pitch{0};
    float velocity{0.0f};
    std::uint64_t timestamp{0};  // Время нажатия (в сэмплах)
};

/**
 * @brief Класс арпеджиатора
 * 
 * Генерирует MIDI события на основе нажатых нот.
 * Работает в реальном времени, синхронизируется с хостом.
 */
class Arpeggiator
{
public:
    static constexpr int MAX_HELD_NOTES = 128;
    static constexpr int MAX_PATTERN_STEPS = 64;

    Arpeggiator() noexcept
    {
        reset();
    }

    /**
     * @brief Сброс состояния
     */
    void reset() noexcept
    {
        currentStep.store(0, std::memory_order_relaxed);
        nextNoteTime.store(0.0, std::memory_order_relaxed);
        isPlaying.store(false, std::memory_order_relaxed);
        lastBeatPosition.store(0.0, std::memory_order_relaxed);
        
        numHeldNotes.store(0, std::memory_order_relaxed);
        for (int i = 0; i < MAX_HELD_NOTES; ++i)
        {
            heldNotes[i].pitch = -1;
            heldNotes[i].velocity = 0.0f;
        }
        
        currentOutputNote.store(-1, std::memory_order_relaxed);
    }

    /**
     * @brief Применение конфигурации
     */
    void setConfig(const ArpeggiatorConfig& config) noexcept
    {
        cfg = config;
    }

    /**
     * @brief Обработка Note On
     */
    void noteOn(int pitch, float velocity, std::uint64_t sampleTime) noexcept
    {
        if (velocity <= 0.0f)
        {
            noteOff(pitch, sampleTime);
            return;
        }

        int idx = numHeldNotes.load(std::memory_order_relaxed);
        if (idx >= MAX_HELD_NOTES)
            return;

        // Проверка на дубликат
        for (int i = 0; i < idx; ++i)
        {
            if (heldNotes[i].pitch == pitch)
            {
                heldNotes[i].velocity = velocity;
                return;
            }
        }

        heldNotes[idx].pitch = pitch;
        heldNotes[idx].velocity = velocity;
        heldNotes[idx].timestamp = sampleTime;
        numHeldNotes.store(idx + 1, std::memory_order_release);

        if (!cfg.latchEnabled)
        {
            sortHeldNotes();
        }

        // Запуск если это первая нота
        if (numHeldNotes.load(std::memory_order_relaxed) == 1 && !isPlaying.load(std::memory_order_relaxed))
        {
            isPlaying.store(true, std::memory_order_relaxed);
            currentStep.store(0, std::memory_order_relaxed);
        }
    }

    /**
     * @brief Обработка Note Off
     */
    void noteOff(int pitch, std::uint64_t /*sampleTime*/) noexcept
    {
        int count = numHeldNotes.load(std::memory_order_relaxed);
        for (int i = 0; i < count; ++i)
        {
            if (heldNotes[i].pitch == pitch)
            {
                // Удаляем ноту сдвигом
                for (int j = i; j < count - 1; ++j)
                {
                    heldNotes[j] = heldNotes[j + 1];
                }
                numHeldNotes.store(count - 1, std::memory_order_release);
                
                if (!cfg.latchEnabled)
                {
                    sortHeldNotes();
                }
                
                // Если нот не осталось, останавливаем
                if (numHeldNotes.load(std::memory_order_relaxed) == 0)
                {
                    isPlaying.store(false, std::memory_order_relaxed);
                    currentOutputNote.store(-1, std::memory_order_relaxed);
                }
                return;
            }
        }
    }

    /**
     * @brief Обработка одного такта (вызывается по таймингу хоста)
     * @param currentBeat Позиция в долях (например, 0.0, 0.25, 0.5...)
     * @param bpm Темп хоста
     * @param sampleRate Частота дискретизации
     * @return pitch следующей ноты или -1 если нет ноты
     */
    int processBeat(double currentBeat, double bpm, double sampleRate) noexcept
    {
        if (!isPlaying.load(std::memory_order_relaxed))
            return -1;

        int count = numHeldNotes.load(std::memory_order_relaxed);
        if (count == 0)
            return -1;

        // Проверка на необходимость шага
        double stepInterval = 1.0 / static_cast<double>(cfg.stepResolution); // Например, 0.25 для 1/16
        
        // Применяем swing к каждой второй доле
        if (cfg.swing > 0.0f && (currentStep.load(std::memory_order_relaxed) % 2 == 1))
        {
            stepInterval *= (1.0f + cfg.swing);
        }

        double beatDiff = currentBeat - lastBeatPosition.load(std::memory_order_relaxed);
        
        if (beatDiff >= stepInterval - 0.001) // Небольшой допуск
        {
            lastBeatPosition.store(currentBeat, std::memory_order_relaxed);
            
            int notePitch = getNextNotePitch();
            
            // Инкремент шага
            int step = currentStep.load(std::memory_order_relaxed);
            step++;
            
            // Определение количества шагов в паттерне
            int totalSteps = count * static_cast<int>(cfg.octaveRange);
            if (cfg.mode == ArpMode::Chord)
                totalSteps = 1;
            else if (cfg.mode == ArpMode::Manual)
                totalSteps = MAX_PATTERN_STEPS;
            
            if (step >= totalSteps)
                step = 0;
            
            currentStep.store(step, std::memory_order_relaxed);
            
            return notePitch;
        }

        return -1;
    }

    /**
     * @brief Получение текущего output pitch
     */
    int getCurrentOutputNote() const noexcept
    {
        return currentOutputNote.load(std::memory_order_relaxed);
    }

    /**
     * @brief Получение velocity для текущей ноты
     */
    float getCurrentVelocity() const noexcept
    {
        return currentVelocity.load(std::memory_order_relaxed);
    }

    /**
     * @brief Проверка, играет ли арпеджиатор
     */
    bool isPlayingArp() const noexcept
    {
        return isPlaying.load(std::memory_order_relaxed);
    }

    /**
     * @brief Принудительная установка позиции шага
     */
    void setStep(int step) noexcept
    {
        currentStep.store(step, std::memory_order_relaxed);
    }

private:
    void sortHeldNotes() noexcept
    {
        int count = numHeldNotes.load(std::memory_order_relaxed);
        if (count <= 1)
            return;

        // Сортировка по pitch (bubble sort для простоты, в продакшене quicksort)
        for (int i = 0; i < count - 1; ++i)
        {
            for (int j = 0; j < count - i - 1; ++j)
            {
                bool shouldSwap = false;
                
                switch (cfg.mode)
                {
                    case ArpMode::Up:
                    case ArpMode::UpDown:
                        shouldSwap = heldNotes[j].pitch > heldNotes[j + 1].pitch;
                        break;
                    case ArpMode::Down:
                    case ArpMode::DownUp:
                        shouldSwap = heldNotes[j].pitch < heldNotes[j + 1].pitch;
                        break;
                    default:
                        break;
                }
                
                if (shouldSwap)
                {
                    auto temp = heldNotes[j];
                    heldNotes[j] = heldNotes[j + 1];
                    heldNotes[j + 1] = temp;
                }
            }
        }
    }

    int getNextNotePitch() noexcept
    {
        int count = numHeldNotes.load(std::memory_order_relaxed);
        if (count == 0)
            return -1;

        int step = currentStep.load(std::memory_order_relaxed);
        int pitch = 0;

        switch (cfg.mode)
        {
            case ArpMode::Up:
            {
                int noteIndex = step % count;
                int octave = step / count;
                pitch = heldNotes[noteIndex].pitch + octave * 12;
                currentVelocity = heldNotes[noteIndex].velocity * cfg.velocityScale;
                break;
            }

            case ArpMode::Down:
            {
                int noteIndex = (count - 1) - (step % count);
                int octave = step / count;
                pitch = heldNotes[noteIndex].pitch - octave * 12;
                currentVelocity = heldNotes[noteIndex].velocity * cfg.velocityScale;
                break;
            }

            case ArpMode::UpDown:
            {
                int cycle = count * 2 - 2;
                if (cycle <= 0) cycle = 1;
                int pos = step % cycle;
                int noteIndex = (pos < count) ? pos : (cycle - pos);
                int octave = step / cycle;
                pitch = heldNotes[noteIndex].pitch + octave * 12;
                currentVelocity = heldNotes[noteIndex].velocity * cfg.velocityScale;
                break;
            }

            case ArpMode::Random:
            {
                // Простой PRNG
                static std::uint32_t seed = 12345;
                seed = seed * 1664525u + 1013904223u;
                int noteIndex = seed % count;
                int octave = (seed / count) % static_cast<int>(cfg.octaveRange);
                pitch = heldNotes[noteIndex].pitch + octave * 12;
                currentVelocity = heldNotes[noteIndex].velocity * cfg.velocityScale;
                break;
            }

            case ArpMode::Chord:
            {
                // Возвращаем все ноты аккорда (обработка снаружи)
                // Здесь возвращаем первую ноту, остальные обрабатываются отдельно
                pitch = heldNotes[0].pitch;
                currentVelocity = heldNotes[0].velocity * cfg.velocityScale;
                break;
            }

            default:
                pitch = heldNotes[step % count].pitch;
                currentVelocity = heldNotes[step % count].velocity * cfg.velocityScale;
                break;
        }

        currentOutputNote.store(pitch, std::memory_order_relaxed);
        return pitch;
    }

    // State
    std::atomic<int> currentStep{0};
    std::atomic<double> nextNoteTime{0.0};
    std::atomic<bool> isPlaying{false};
    std::atomic<double> lastBeatPosition{0.0};
    std::atomic<int> numHeldNotes{0};
    std::atomic<int> currentOutputNote{-1};
    std::atomic<float> currentVelocity{0.0f};

    // Held notes buffer
    std::array<HeldNote, MAX_HELD_NOTES> heldNotes;

    // Config
    ArpeggiatorConfig cfg;
};

} // namespace Aurora::Modulation
