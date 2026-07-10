# AuroraSynth Voice Engine - Техническая документация

## Обзор модуля

**Voice Engine** — это ядро системы управления голосами синтезатора. Модуль отвечает за:
- Аллокацию и управление жизненным циклом голосов
- Обработку MIDI событий (Note On/Off)
- Генерацию и управление ADSR конвертами
- Voice stealing при исчерпании полифонии
- Статистику и диагностику производительности

## Архитектура

```
┌─────────────────────────────────────────────────────────────┐
│                      VoiceManager                            │
│  ┌──────────────────────────────────────────────────────┐   │
│  │                   VoicePool                           │   │
│  │  ┌─────────────┐ ┌─────────────┐ ┌─────────────┐     │   │
│  │  │ VoiceState  │ │ VoiceState  │ │ VoiceState  │ ... │   │
│  │  │   [0]       │ │   [1]       │ │   [2]       │     │   │
│  │  └─────────────┘ └─────────────┘ └─────────────┘     │   │
│  └──────────────────────────────────────────────────────┘   │
│                                                              │
│  ┌─────────────┐ ┌─────────────┐ ┌─────────────┐            │
│  │ ADSREnvelope│ │ ADSREnvelope│ │ ADSREnvelope│            │
│  │ (Amplitude) │ │  (Filter)   │ │   (Pitch)   │            │
│  └─────────────┘ └─────────────┘ └─────────────┘            │
└─────────────────────────────────────────────────────────────┘
```

## Компоненты

### 1. ADSREnvelope

Профессиональный ADSR конверт с поддержкой AHDSR.

#### Характеристики:
- **Стадии**: Idle → Attack → Hold → Decay → Sustain → Release → Finished
- **Типы кривых**: Linear, Exponential
- **SIMD оптимизация**: Пакетная обработка 8 семплов за такт (AVX2)
- **Плавное изменение параметров**: Без щелчков при изменении на лету

#### Параметры:
```cpp
struct Parameters {
    float attackTime{0.01f};      // 0.001s - 10s
    float holdTime{0.0f};         // 0.0s - 10s
    float decayTime{0.1f};        // 0.001s - 10s
    float sustainLevel{0.7f};     // 0.0 - 1.0
    float releaseTime{0.3f};      // 0.001s - 10s
    CurveType curveType{Exponential};
};
```

#### Методы:
| Метод | Описание |
|-------|----------|
| `initialize(sampleRate)` | Инициализация с частотой дискретизации |
| `startNote()` | Запуск конверта (Note On) |
| `stopNote()` | Запуск стадии Release (Note Off) |
| `processSample()` | Обработка одного семпла |
| `processBlock(output, numSamples)` | SIMD обработка блока |
| `setParameters(params)` | Плавное изменение параметров |
| `setParametersImmediate(params)` | Мгновенное изменение |

#### Алгоритм работы:

**Attack стадия:**
- Linear: `value += 1.0 / (attackTime * sampleRate)`
- Exponential: `value += coeff * (1.0 - value)`

**Decay стадия:**
- Linear: `value -= 1.0 / (decayTime * sampleRate)`
- Exponential: `value -= coeff * value`

**Release стадия:**
- Аналогично Decay, но до нуля

### 2. VoiceState

Структура состояния отдельного голоса (64 байта, выровнено по кэш-линии).

#### Поля:
```cpp
struct VoiceState {
    // Идентификация (16 байт)
    uint32_t voiceId;
    Status status;
    Priority priority;
    
    // Нотная информация (16 байт)
    uint8_t midiNote;
    float noteFrequency;
    uint8_t velocity;
    float normalizedVelocity;
    
    // Временные метки (24 байта)
    uint64_t noteOnTime;
    uint64_t noteOffTime;
    uint64_t age;
    
    // Воспроизведение (16 байт)
    double samplePosition;
    float playbackRate;
    float gain;
    float pan;
    
    // Конверты (встроенные)
    ADSREnvelope amplitudeEnvelope;
    ADSREnvelope filterEnvelope;
    ADSREnvelope pitchEnvelope;
    
    // Флаги (4 байта)
    bool isLooping;
    bool isReleaseSample;
    bool keySwitchActive;
    bool roundRobinCycle;
};
```

#### Выравнивание:
- Структура выровнена по 64 байта (размер кэш-линии)
- Оптимизировано для cache-friendly доступа
- Минимизация cache miss при обработке множества голосов

### 3. VoicePool

Менеджер пула голосов с эффективной аллокацией.

#### Стратегии аллокации:

**AllocationStrategy:**
| Стратегия | Описание | Use Case |
|-----------|----------|----------|
| `FirstAvailable` | Первый свободный голос | Быстрая аллокация |
| `LowestVoice` | Самый низкий по номеру | Предсказуемость |
| `RoundRobin` | По кругу | Равномерный износ |
| `Random` | Случайный выбор | Естественное звучание |

**StealStrategy (при исчерпании):**
| Стратегия | Описание | Use Case |
|-----------|----------|----------|
| `OldestNoteOff` | Самый старый с отпущенной нотой | Стандартный |
| `OldestNoteOn` | Самая старая нота | Для длинных нот |
| `LowestVelocity` | Наименьшая громкость | Сохранение акцентов |
| `Random` | Случайный голос | Естественность |

#### Производительность:
- **O(1)** для FirstAvailable (bitset поиск)
- **O(n)** для RoundRobin/Random
- **Lock-free** атомарные счетчики
- **SpinLock** для потокобезопасности

### 4. VoiceManager

Центральный координатор всей системы голосов.

#### responsibilities:
1. **MIDI обработка**:
   - `handleNoteOn(midiNote, velocity, timestamp)`
   - `handleNoteOff(midiNote, velocity, timestamp)`
   - `handleAllNotesOff()`
   - `handleAllSoundOff()`

2. **Рендеринг**:
   - `renderBlock(buffer, numSamples)`
   - Обработка активных голосов
   - Применение конвертов
   - Voice lifecycle management

3. **Статистика**:
   ```cpp
   struct Statistics {
       size_t activeVoices;
       size_t maxPolyphonyReached;
       size_t voicesStolen;
       size_t notesPlayed;
       size_t voiceAllocations;
       double cpuLoadPercent;
       uint64_t totalSamplesProcessed;
   };
   ```

4. **Конфигурация**:
   - Динамическое изменение стратегий
   - Обновление максимальной полифонии
   - Настройка sample rate

## Использование

### Базовый пример:

```cpp
#include "VoiceEngine/VoiceManager.h"

using namespace Aurora::VoiceEngine;

// Создание и инициализация
VoiceManager::Config config;
config.maxVoices = 128;
config.sampleRate = 48000.0f;
config.allocStrategy = VoicePool::AllocationStrategy::RoundRobin;
config.stealStrategy = VoicePool::StealStrategy::OldestNoteOff;

auto manager = std::make_unique<VoiceManager>(config);
manager->initialize();

// Обработка MIDI
manager->handleNoteOn(60, 100, currentTime);  // C4, velocity 100
manager->handleNoteOn(64, 90, currentTime);   // E4
manager->handleNoteOn(67, 95, currentTime);   // G4

// Рендеринг аудио
juce::AudioBuffer<float> buffer(2, 512);  // Stereo, 512 samples
manager->renderBlock(buffer, 512);

// Note Off
manager->handleNoteOff(60, 0, currentTime);

// Получение статистики
auto stats = manager->getStatistics();
AURORA_LOG_INFO("Active voices: {}", stats.activeVoices);
```

### Продвинутое использование:

```cpp
// Настройка ADSR для конкретного голоса
auto* voice = manager->getVoicePool().allocateVoice(60, 100);
if (voice)
{
    ADSREnvelope::Parameters params;
    params.attackTime = 0.005f;    // 5ms атака
    params.decayTime = 0.2f;       // 200ms спад
    params.sustainLevel = 0.6f;    // 60% сустейн
    params.releaseTime = 0.5f;     // 500ms релиз
    params.curveType = ADSREnvelope::CurveType::Exponential;
    
    voice->amplitudeEnvelope.setParameters(params);
}

// Динамическое изменение стратегии
manager->updateConfig([](auto& config) {
    config.stealStrategy = VoicePool::StealStrategy::LowestVelocity;
});
```

## Производительность

### Бенчмарки:

| Тест | Условия | Результат |
|------|---------|-----------|
| High Polyphony | 256 голосов, 8192 семпла | < 5ms |
| Rapid Note On/Off | 1000 пар | < 50ms |
| Voice Allocation | 64 голоса | O(1) |
| Envelope Processing | SIMD блок | 8 семплов/такт |

### Оптимизации:

1. **Cache-friendly layout**:
   - VoiceState выровнен по 64 байта
   - Sequential access при рендеринге
   - Minimizing cache misses

2. **SIMD обработка**:
   - AVX2 для обработки 8 семплов за такт
   - Векторные операции для конвертов
   - Выровненная память

3. **Lock-free структуры**:
   - Атомарные счетчики
   - Minimal locking
   - SpinLock вместо mutex

4. **Предвычисление коэффициентов**:
   - Коэффициенты конвертов считаются заранее
   - Update только при изменении параметров
   - Smooth transitions без overhead

## Thread Safety

### Модель потокобезопасности:

```
Audio Thread (Real-time):
  ├── renderBlock()
  ├── handleNoteOn/Off() (time-stamped)
  └── process envelopes

GUI Thread:
  ├── updateConfig()
  ├── getStatistics()
  └── parameter changes (smoothed)

Background Thread:
  └── Logging
```

### Защита:
- `juce::SpinLock` для критических секций
- Atomic operations для счетчиков
- Double buffering для параметров
- Lock-free queues для MIDI событий

## Расширение

### Добавление нового типа конверта:

```cpp
class AHDSREnvelope : public ADSREnvelope
{
public:
    struct ExtendedParameters : public Parameters {
        float delayTime{0.0f};    // Задержка перед атакой
        float holdDecayRate{0.5f}; // Скорость спада на hold
    };
    
    // Переопределение методов...
};
```

### Кастомная стратегия аллокации:

```cpp
class CustomAllocationStrategy : public VoicePool::AllocationStrategy
{
public:
    int32_t findVoice(VoicePool& pool) noexcept
    {
        // Логика поиска...
        // Например: приоритет голосам с низким velocity
    }
};
```

## Интеграция с другими модулями

### Зависимости:
```
VoiceEngine
├── Core (AuroraTypes, AuroraConstants)
├── DSP (SIMDHelpers)
└── JUCE (AudioBuffer, SpinLock)
```

### Используемые модулями:
```
SamplerEngine → VoiceManager (аллокация голосов)
FX Engine → ADSREnvelope (конверты эффектов)
Modulation → VoiceState (модуляционные параметры)
GUI → Statistics (отображение статистики)
```

## Тестирование

### Unit Tests покрывают:
- ✅ ADSR стадии и переходы
- ✅ Parameter smoothing
- ✅ Voice allocation/deallocation
- ✅ Voice stealing strategies
- ✅ Round Robin аллокация
- ✅ MIDI обработка
- ✅ Render block performance
- ✅ Statistics tracking

### Integration Tests:
- ✅ High polyphony stress test
- ✅ Rapid note on/off
- ✅ Config updates during playback
- ✅ Thread safety verification

## Будущие улучшения

### Планируется:
1. **MPE поддержка**: Per-note expression, pressure, timbre
2. **Microtonal tuning**: Custom scales, temperaments
3. **Advanced voice stealing**: Context-aware algorithms
4. **Voice grouping**: Layers, splits, key switches
5. **Modulation routing**: LFO → envelope parameters
6. **GPU acceleration**: Envelope processing on GPU

### Экспериментальные функции:
- Machine learning-based voice prediction
- Adaptive voice allocation based on playing style
- Real-time voice morphology

## Ссылки

- [Core Module Documentation](../Core/README.md)
- [DSP Module Documentation](../DSP/README.md)
- [Sampler Engine Specification](../SamplerEngine/SPEC.md)
- [Performance Benchmarks](../../benchmarks/voice_engine.md)
