# AuroraSynth - Professional VST3 Sampler & Synthesizer

## Архитектурная Документация v1.0

---

## 1. Общее Описание

**AuroraSynth** - это профессиональный VST3-сэмплер и синтезатор промышленного уровня, разработанный с использованием современных технологий C++20, JUCE 8 и оптимизированный для Windows x64 с поддержкой SIMD AVX2.

### Цели Проекта
- Высокая производительность и минимальная задержка
- Модульная архитектура без монолитных зависимостей
- Поддержка Cubase 14 и других VST3-хостов
- Современный GPU-ускоренный интерфейс
- Полная локализация (RU/EN)
- Стабильность и отказоустойчивость

---

## 2. Архитектурные Принципы

### 2.1. SOLID Principles
- **Single Responsibility**: Каждый модуль отвечает за одну задачу
- **Open/Closed**: Расширяемость без модификации существующего кода
- **Liskov Substitution**: Взаимозаменяемость компонентов
- **Interface Segregation**: Специализированные интерфейсы
- **Dependency Inversion**: Зависимость от абстракций

### 2.2. Паттерны Проектирования
- **Factory Pattern**: Создание голосов, эффектов, модуляторов
- **Strategy Pattern**: Алгоритмы ресемплинга, аллокации
- **Observer Pattern**: Система уведомлений GUI/Audio
- **Command Pattern**: Undo/Redo система
- **State Pattern**: Управление состояниями движка
- **Pool Pattern**: Пулы голосов и буферов
- **Flyweight Pattern**: Общие данные семплов
- **Proxy Pattern**: Ленивая загрузка ресурсов

### 2.3. RAII и Smart Pointers
- Все ресурсы управляются через `std::unique_ptr`, `std::shared_ptr`
- Автоматическое освобождение памяти
- Исключение утечек ресурсов

---

## 3. UML Диаграммы

### 3.1. Общая Архитектура Системы

```
┌─────────────────────────────────────────────────────────────┐
│                      VST3 Plugin Entry                       │
│                    (AuroraSynthProcessor)                    │
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│                    Audio Processor Graph                     │
├─────────────────────────────────────────────────────────────┤
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐       │
│  │ Voice Manager│  │  DSP Engine  │  │ Effects Rack │       │
│  └──────────────┘  └──────────────┘  └──────────────┘       │
│         │                  │                  │              │
│         └──────────────────┼──────────────────┘              │
│                            ▼                                 │
│                   ┌─────────────────┐                        │
│                   │   Master Bus    │                        │
│                   └─────────────────┘                        │
└─────────────────────────────────────────────────────────────┘
                              │
        ┌─────────────────────┼─────────────────────┐
        ▼                     ▼                     ▼
┌───────────────┐   ┌─────────────────┐   ┌───────────────┐
│ Streaming     │   │ Modulation      │   │ Preset        │
│ Engine        │   │ Matrix          │   │ System        │
└───────────────┘   └─────────────────┘   └───────────────┘
        │                     │                     │
        ▼                     ▼                     ▼
┌───────────────┐   ┌─────────────────┐   ┌───────────────┐
│ Disk Cache    │   │ LFO/Envelope    │   │ Database      │
│ Memory Pool   │   │ Macro Engine    │   │ Browser       │
└───────────────┘   └─────────────────┘   └───────────────┘
```

### 3.2. Voice Management Hierarchy

```
VoiceManager
    │
    ├── VoiceAllocator (Strategy)
    │       ├── RoundRobinAllocator
    │       ├── OldestNoteOffAllocator
    │       └── PriorityAllocator
    │
    ├── VoicePool (Object Pool)
    │       └── Voice[] (pre-allocated)
    │
    └── Voice
            ├── SampleLayer[]
            │       ├── SampleReader
            │       ├── LoopController
            │       └── ADSR Envelope
            │
            ├── SynthesisEngine
            │       ├── WavetableOsc[]
            │       ├── FMOperator[]
            │       └── GranularProcessor
            │
            ├── ModulationSources[]
            │       ├── LFO
            │       ├── EnvelopeFollower
            │       └── MPEController
            │
            └── DSPChain[]
                    ├── Filter
                    ├── Distortion
                    └── EQ
```

### 3.3. Streaming Engine Architecture

```
StreamingEngine
    │
    ├── StreamReader (Abstract)
    │       ├── WAVReader
    │       ├── AIFFReader
    │       ├── FLACReader
    │       └── OGGReader
    │
    ├── DiskStreamer
    │       ├── ReadAheadBuffer
    │       ├── AsyncFileLoader
    │       └── Priority Queue
    │
    ├── MemoryCache
    │       ├── LRUCache
    │       ├── SamplePool
    │       └── PreloadManager
    │
    └── SampleDatabase
            ├── SQLiteBackend
            ├── MetadataIndex
            └── PathResolver
```

### 3.4. Effects Chain

```
EffectsEngine
    │
    ├── EffectSlot[]
    │       └── IEffect (Interface)
    │               ├── Dynamics
    │               │       ├── Compressor
    │               │       ├── Limiter
    │               │       ├── Gate
    │               │       └── MultibandCompressor
    │               │
    │               ├── Filters
    │               │       ├── LowPass
    │               │       ├── HighPass
    │               │       ├── BandPass
    │               │       └── FormantFilter
    │               │
    │               ├── TimeBased
    │               │       ├── Delay
    │               │       ├── Reverb (Hall/Room/Plate)
    │               │       └── Convolution
    │               │
    │               ├── Modulation
    │               │       ├── Chorus
    │               │       ├── Flanger
    │               │       ├── Phaser
    │               │       └── AutoPan
    │               │
    │               ├── Distortion
    │               │       ├── Tube
    │               │       ├── Tape
    │               │       ├── Bitcrusher
    │               │       └── WaveShaper
    │               │
    │               └── Utility
    │                       ├── StereoWidener
    │                       ├── Exciter
    │                       ├── TransientDesigner
    │                       └── Cabinet
    │
    └── EffectPresetManager
```

### 3.5. Modulation Matrix

```
ModulationMatrix
    │
    ├── ModulationSource[]
    │       ├── LFO (Sync/Free)
    │       ├── Envelope (ADSR/AHDSR)
    │       ├── StepSequencer
    │       ├── RandomGenerator
    │       ├── MPEInput
    │       └── MIDIController
    │
    ├── ModulationDestination[]
    │       ├── Pitch
    │       ├── FilterCutoff
    │       ├── Amplitude
    │       ├── Pan
    │       ├── FX Parameters
    │       └── Macro Controls
    │
    └── ModulationRoute[]
            ├── Source
            ├── Destination
            ├── Amount
            ├── Curve
            └── Polarity
```

### 3.6. GUI Component Tree

```
PluginEditor
    │
    ├── TopBar
    │       ├── PresetBrowser
    │       ├── MenuButton
    │       └── CPULoadMeter
    │
    ├── MainArea
    │       ├── SamplerPanel
    │       │       ├── ZoneEditor
    │       │       ├── LayerView
    │       │       └── MappingEditor
    │       │
    │       ├── SynthesisPanel
    │       │       ├── OscillatorView
    │       │       ├── FMMatrix
    │       │       └── GranularControls
    │       │
    │       ├── EffectsPanel
    │       │       ├── RackView
    │       │       └── ParameterKnobs
    │       │
    │       └── ModulationPanel
    │               ├── MatrixView
    │               ├── LFOEditors
    │               └── EnvelopeEditors
    │
    ├── BrowserPanel (Collapsible)
    │       ├── LibraryTree
    │       ├── SearchField
    │       ├── TagCloud
    │       └── PreviewPlayer
    │
    └── BottomBar
            ├── MacroKnobs[]
            ├── ArpeggiatorPanel
            └── StepSequencer
```

---

## 4. Дерево Каталога Проекта

```
AuroraSynth/
├── cmake/
│   ├── AuroraConfig.cmake
│   ├── FindJUCE.cmake
│   ├── CompilerWarnings.cmake
│   ├── Sanitizers.cmake
│   └── PlatformConfig.cmake
│
├── libs/
│   └── juce/ (git submodule)
│
├── src/
│   ├── Core/
│   │   ├── AuroraTypes.h
│   │   ├── AuroraConstants.h
│   │   ├── AuroraMacros.h
│   │   ├── ThreadSafeQueue.h
│   │   ├── SpinLock.h
│   │   ├── AtomicFlag.h
│   │   └── MemoryPool.h
│   │
│   ├── AudioEngine/
│   │   ├── VoiceManager/
│   │   │   ├── VoiceManager.h
│   │   │   ├── VoiceManager.cpp
│   │   │   ├── VoiceAllocator.h
│   │   │   ├── VoiceAllocator.cpp
│   │   │   ├── Voice.h
│   │   │   └── Voice.cpp
│   │   │
│   │   ├── Streaming/
│   │   │   ├── StreamingEngine.h
│   │   │   ├── StreamingEngine.cpp
│   │   │   ├── DiskStreamer.h
│   │   │   ├── DiskStreamer.cpp
│   │   │   ├── SampleCache.h
│   │   │   ├── SampleCache.cpp
│   │   │   ├── ReadAheadBuffer.h
│   │   │   └── ReadAheadBuffer.cpp
│   │   │
│   │   ├── Sampler/
│   │   │   ├── SampleLayer.h
│   │   │   ├── SampleLayer.cpp
│   │   │   ├── SampleZone.h
│   │   │   ├── SampleZone.cpp
│   │   │   ├── Instrument.h
│   │   │   ├── Instrument.cpp
│   │   │   ├── LoopController.h
│   │   │   └── LoopController.cpp
│   │   │
│   │   ├── Synthesis/
│   │   │   ├── WavetableEngine.h
│   │   │   ├── WavetableEngine.cpp
│   │   │   ├── FMEngine.h
│   │   │   ├── FMEngine.cpp
│   │   │   ├── GranularEngine.h
│   │   │   ├── GranularEngine.cpp
│   │   │   └── OscillatorBase.h
│   │   │
│   │   └── Effects/
│   │       ├── EffectsEngine.h
│   │       ├── EffectsEngine.cpp
│   │       ├── EffectBase.h
│   │       ├── EffectParameter.h
│   │       ├── Dynamics/
│   │       ├── Filters/
│   │       ├── TimeBased/
│   │       ├── Modulation/
│   │       ├── Distortion/
│   │       └── Utility/
│   │
│   ├── DSP/
│   │   ├── Resampler.h
│   │   ├── Resampler.cpp
│   │   ├── SIMDHelpers.h
│   │   ├── AVX2Functions.h
│   │   ├── Interpolation.h
│   │   ├── AntiAliasing.h
│   │   └── Oversampling.h
│   │
│   ├── Database/
│   │   ├── SampleDatabase.h
│   │   ├── SampleDatabase.cpp
│   │   ├── SQLiteBackend.h
│   │   ├── SQLiteBackend.cpp
│   │   ├── MetadataIndex.h
│   │   ├── MetadataIndex.cpp
│   │   └── PathResolver.h
│   │
│   ├── Browser/
│   │   ├── LibraryBrowser.h
│   │   ├── LibraryBrowser.cpp
│   │   ├── LibraryManager.h
│   │   ├── LibraryManager.cpp
│   │   ├── TagSystem.h
│   │   ├── SearchEngine.h
│   │   └── PreviewPlayer.h
│   │
│   ├── Preset/
│   │   ├── PresetManager.h
│   │   ├── PresetManager.cpp
│   │   ├── PresetSerializer.h
│   │   └── BankManager.h
│   │
│   ├── GUI/
│   │   ├── LookAndFeel/
│   │   │   ├── AuroraLookAndFeel.h
│   │   │   ├── AuroraLookAndFeel.cpp
│   │   │   ├── AuroraColours.h
│   │   │   └── AuroraFonts.h
│   │   │
│   │   ├── Components/
│   │   │   ├── AuroraKnob.h
│   │   │   ├── AuroraSlider.h
│   │   │   ├── AuroraButton.h
│   │   │   ├── AuroraWaveformDisplay.h
│   │   │   ├── AuroraSpectrumAnalyzer.h
│   │   │   └── AuroraKeyboard.h
│   │   │
│   │   ├── Editors/
│   │   │   ├── ZoneEditor.h
│   │   │   ├── MappingEditor.h
│   │   │   ├── ModMatrixEditor.h
│   │   │   └── EffectRackEditor.h
│   │   │
│   │   ├── PluginEditor.h
│   │   └── PluginEditor.cpp
│   │
│   ├── Modulation/
│   │   ├── ModulationMatrix.h
│   │   ├── ModulationMatrix.cpp
│   │   ├── LFO.h
│   │   ├── Envelope.h
│   │   ├── StepSequencer.h
│   │   ├── MacroEngine.h
│   │   └── Arpeggiator.h
│   │
│   ├── Sequencer/
│   │   ├── StepSequencerEngine.h
│   │   ├── TranceGate.h
│   │   └── PatternManager.h
│   │
│   ├── Utils/
│   │   ├── Logger.h
│   │   ├── Logger.cpp
│   │   ├── CrashReporter.h
│   │   ├── Diagnostics.h
│   │   ├── Benchmark.h
│   │   ├── Localizer.h
│   │   └── SettingsManager.h
│   │
│   └── Plugin/
│       ├── AuroraSynthProcessor.h
│       ├── AuroraSynthProcessor.cpp
│       ├── AuroraSynthController.h
│       ├── AuroraSynthController.cpp
│       └── PluginEntry.cpp
│
├── tests/
│   ├── UnitTests/
│   │   ├── TestVoiceAllocator.cpp
│   │   ├── TestResampler.cpp
│   │   ├── TestModMatrix.cpp
│   │   └── TestEffectChain.cpp
│   │
│   └── IntegrationTests/
│       ├── TestAudioGraph.cpp
│       └── TestStreamingEngine.cpp
│
├── resources/
│   ├── locales/
│   │   ├── en_US.json
│   │   └── ru_RU.json
│   ├── presets/
│   ├── samples/
│   └── images/
│
├── docs/
│   ├── Architecture.md
│   ├── API.md
│   ├── Building.md
│   └── UserManual.md
│
├── CMakeLists.txt
├── README.md
└── LICENSE
```

---

## 5. Зависимости Модулей

### 5.1. Dependency Graph

```
Plugin (AuroraSynthProcessor)
    │
    ├── AudioEngine
    │       ├── DSP
    │       ├── VoiceManager
    │       ├── Streaming
    │       └── Effects
    │
    ├── GUI
    │       ├── Preset
    │       ├── Browser
    │       └── Modulation
    │
    ├── Database
    │       └── Utils (Logger)
    │
    ├── Modulation
    │       └── DSP
    │
    └── Utils
            └── Core
```

### 5.2. Библиотечные Зависимости

| Модуль | Зависимости |
|--------|-------------|
| Core | None (header-only) |
| DSP | Core |
| AudioEngine | Core, DSP |
| Database | Core, Utils |
| Browser | Database, Utils, AudioEngine |
| Preset | Core, Database |
| Modulation | Core, DSP |
| Sequencer | Core, Modulation |
| GUI | Core, AudioEngine, Preset, Browser, Utils |
| Plugin | All modules |
| Utils | Core |

---

## 6. Описание Модулей

### 6.1. Core
**Назначение**: Базовые типы, утилиты, примитивы синхронизации
**Ключевые компоненты**:
- Типы данных фиксированного размера
- Thread-safe очереди
- Lock-free структуры
- Пулы памяти
- Атомарные операции

### 6.2. DSP
**Назначение**: Цифровая обработка сигналов
**Ключевые компоненты**:
- Высококачественный ресемплер (Sinc, Lagrange)
- SIMD оптимизации (AVX2)
- Антиалиасинг фильтры
- Интерполяция (Hermite, Sinc)
- Оверсэмплинг

### 6.3. AudioEngine
**Назначение**: Основной аудио движок
**Подмодули**:
- **VoiceManager**: Управление голосами, аллокация
- **Streaming**: Дисковый стриминг, кэширование
- **Sampler**: Слои, зоны, инструменты
- **Synthesis**: Wavetable, FM, Granular
- **Effects**: Процессоры эффектов

### 6.4. Database
**Назначение**: Хранение метаданных семплов
**Ключевые компоненты**:
- SQLite бэкенд
- Индексация метаданных
- Разрешение путей
- Фоновое индексирование

### 6.5. Browser
**Назначение**: Навигация по библиотекам
**Ключевые компоненты**:
- Менеджер библиотек
- Система тегов
- Поисковый движок
- Предпрослушивание

### 6.6. Preset
**Назначение**: Управление пресетами
**Ключевые компоненты**:
- Сериализация/десериализация
- Менеджмент банков
- JSON/XML парсинг

### 6.7. GUI
**Назначение**: Пользовательский интерфейс
**Подмодули**:
- **LookAndFeel**: Стиль приложения
- **Components**: Кастомные контролы
- **Editors**: Редакторы параметров

### 6.8. Modulation
**Назначение**: Система модуляции
**Ключевые компоненты**:
- Матрица модуляции
- LFO генераторы
- Конверты ADSR/AHDSR
- Макро контролы

### 6.9. Sequencer
**Назначение**: Секвенсоры и паттерны
**Ключевые компоненты**:
- Step sequencer
- Trance gate
- Арпеджиатор
- Менеджер паттернов

### 6.10. Utils
**Назначение**: Утилиты и сервисы
**Ключевые компоненты**:
- Логирование
- Отчетность о крашах
- Диагностика
- Бенчмаркинг
- Локализация
- Настройки

### 6.11. Plugin
**Назначение**: Точка входа VST3
**Ключевые компоненты**:
- AudioProcessor
- AudioProcessorEditor
- Controller
- Plugin entry point

---

## 7. Roadmap Разработки

### Этап 1: Foundation (Недели 1-2)
- [x] Создание структуры проекта
- [ ] Настройка CMake и сборочной системы
- [ ] Интеграция JUCE как submodule
- [ ] Базовая конфигурация компилятора (C++20, AVX2)
- [ ] Core модуль (типы, утилиты)
- [ ] Система логирования

### Этап 2: DSP Core (Недели 3-4)
- [ ] Ресемплер с антиалиасингом
- [ ] SIMD оптимизации (AVX2)
- [ ] Интерполяторы
- [ ] Оверсэмплинг
- [ ] Юнит тесты для DSP

### Этап 3: Voice Engine (Недели 5-6)
- [ ] Voice класс
- [ ] VoiceAllocator (стратегии)
- [ ] VoiceManager
- [ ] Пул голосов
- [ ] Интеграционные тесты

### Этап 4: Sampling Engine (Недели 7-9)
- [ ] SampleLayer
- [ ] SampleZone
- [ ] Instrument
- [ ] Loop контроллер
- [ ] Velocity layers
- [ ] Round robin
- [ ] Release samples

### Этап 5: Streaming System (Недели 10-12)
- [ ] DiskStreamer
- [ ] ReadAheadBuffer
- [ ] MemoryCache (LRU)
- [ ] Async file loading
- [ ] Префлоад менеджер

### Этап 6: Database & Browser (Недели 13-15)
- [ ] SQLite бэкенд
- [ ] MetadataIndex
- [ ] LibraryManager
- [ ] TagSystem
- [ ] SearchEngine
- [ ] PreviewPlayer

### Этап 7: Synthesis Engines (Недели 16-18)
- [ ] WavetableEngine
- [ ] FMEngine
- [ ] GranularEngine
- [ ] OscillatorBase

### Этап 8: Effects System (Недели 19-22)
- [ ] EffectBase и параметры
- [ ] Dynamics (Compressor, Limiter, Gate)
- [ ] Filters
- [ ] TimeBased (Delay, Reverb)
- [ ] Modulation FX
- [ ] Distortion
- [ ] Utility FX

### Этап 9: Modulation System (Недели 23-24)
- [ ] ModulationMatrix
- [ ] LFO
- [ ] Envelope
- [ ] MacroEngine
- [ ] Arpeggiator

### Этап 10: Sequencer (Недели 25-26)
- [ ] StepSequencerEngine
- [ ] TranceGate
- [ ] PatternManager

### Этап 11: GUI Framework (Недели 27-30)
- [ ] AuroraLookAndFeel
- [ ] Компоненты (Knob, Slider, Button)
- [ ] WaveformDisplay
- [ ] SpectrumAnalyzer
- [ ] Keyboard

### Этап 12: Editors (Недели 31-33)
- [ ] ZoneEditor
- [ ] MappingEditor
- [ ] ModMatrixEditor
- [ ] EffectRackEditor

### Этап 13: Plugin Integration (Недели 34-35)
- [ ] AuroraSynthProcessor
- [ ] AuroraSynthController
- [ ] PluginEditor
- [ ] VST3 entry point
- [ ] Параметрическая автоматизация

### Этап 14: Preset & Localization (Недели 36-37)
- [ ] PresetManager
- [ ] PresetSerializer
- [ ] BankManager
- [ ] Localizer (RU/EN)
- [ ] SettingsManager

### Этап 15: Stability & Optimization (Недели 38-40)
- [ ] CrashReporter
- [ ] Diagnostics
- [ ] Benchmark
- [ ] Профилирование производительности
- [ ] Оптимизация памяти
- [ ] Стресс тесты

### Этап 16: Testing & Documentation (Недели 41-42)
- [ ] Полное покрытие юнит тестами
- [ ] Интеграционные тесты
- [ ] Документация API
- [ ] Руководство пользователя
- [ ] Инструкция по сборке

### Этап 17: Packaging (Недели 43-44)
- [ ] Installer
- [ ] Updater
- [ ] Signing
- [ ] Final release build

---

## 8. Технические Требования

### 8.1. Компилятор
- Visual Studio 2022 (MSVC 19.3+)
- C++20 стандарт
- AVX2 инструкции
- Оптимизация: /O2, /GL

### 8.2. Платформа
- Windows 11 x64
- VST3 SDK 3.7+
- JUCE 8.x

### 8.3. Производительность
- Задержка: < 5ms @ 44.1kHz
- CPU usage: < 5% @ 256 voices
- RAM usage: < 500MB base
- Stream voices: 256+ simultaneous

### 8.4. Качество Звука
- Internal processing: 64-bit float
- Sample rate support: 44.1kHz - 384kHz
- Dynamic range: > 140dB
- THD+N: < 0.0001%

---

## 9. Стандарты Кода

### 9.1. Naming Conventions
```cpp
// Classes: PascalCase
class VoiceManager;

// Functions: camelCase
void processBlock();

// Variables: camelCase
float sampleRate;

// Members: m_ prefix
float m_sampleRate;

// Constants: UPPER_SNAKE_CASE
constexpr int MAX_VOICES = 256;

// Namespaces: lowercase
namespace aurora::dsp;

// Files: PascalCase.h/.cpp
VoiceManager.h
```

### 9.2. Documentation
```cpp
/**
 * @brief Высококачественный полифонический ресемплер
 * 
 * Использует оконный sinc-фильтр с Kaiser-Bessel окном
 * для минимального алиасинга при питч-шифтинге.
 * 
 * @tparam FilterOrder Порядок фильтра (должен быть четным)
 * @tparam OversampleFactor Коэффициент оверсэмплинга
 * 
 * @note Требует выравнивания памяти на 32 байта для AVX2
 */
template<int FilterOrder, int OversampleFactor>
class Resampler final { ... };
```

### 9.3. Error Handling
```cpp
// Использовать std::optional для ожидаемых неудач
std::optional<SampleData> loadSample(const Path& path);

// Использовать std::expected (C++23) или результат
Result<void, ErrorCode> initialize();

// Исключения только для критических ошибок
throw CriticalFailureException("DSP engine initialization failed");
```

---

## 10. Тестирование

### 10.1. Unit Tests
- Покрытие всех критических модулей
- Google Test framework
- Автоматизация в CI/CD

### 10.2. Integration Tests
- Тестирование аудио графа
- Тестирование стриминга под нагрузкой
- Тестирование GUI responsiveness

### 10.3. Performance Tests
- Бенчмарки DSP функций
- Профилирование использования памяти
- Стресс тесты с максимальным количеством голосов

### 10.4. Compatibility Tests
- Тестирование в Cubase 14
- Тестирование в других VST3 хостах
- Тестирование на разных частотах дискретизации

---

## 11. Безопасность и Стабильность

### 11.1. Crash Protection
- Автономный crash reporter
- Автоматическое восстановление состояния
- Защита от зависаний в audio thread

### 11.2. Memory Safety
- RAII для всех ресурсов
- Smart pointers вместо сырых указателей
- Регулярные проверки на утечки

### 11.3. Thread Safety
- Lock-free очереди для audio/UI коммуникации
- Атомарные операции для общих данных
- Избегание блокировок в audio thread

---

## 12. Сборка и Развертывание

### 12.1. Build Configuration
```bash
# Debug build
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build

# Release build
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

### 12.2. Dependencies Installation
```bash
# Clone repository with submodules
git clone --recursive https://github.com/aurora/aurorasynth.git

# Install JUCE dependencies (Windows)
# Visual Studio 2022 with C++ desktop development
```

---

## 13. Лицензирование

Проект распространяется под лицензией, определяемой в файле LICENSE.
Все права защищены © 2025 Aurora Audio Technologies.

---

## 14. Контакты и Поддержка

- GitHub: https://github.com/aurora/aurorasynth
- Documentation: https://aurora-audio.dev/docs
- Issues: https://github.com/aurora/aurorasynth/issues

---

*Документация актуальна на момент версии 1.0*
*Последнее обновление: 2025*
