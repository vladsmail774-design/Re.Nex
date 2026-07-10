# AuroraSynth AudioLoader Module

## Обзор

Модуль **AudioLoader** отвечает за загрузку аудиофайлов различных форматов и автоматический анализ семплов для создания маппинга. Это критически важный компонент сэмплера, обеспечивающий поддержку пользовательских библиотек и открытых форматов.

## Поддерживаемые форматы

### Основные форматы
- **WAV** - через JUCE AudioFormatManager
- **AIFF** - через JUCE AudioFormatManager
- **FLAC** - через JUCE AudioFormatManager

### Специальные форматы
- **OGG Vorbis** - нативная поддержка через `OggDecoder`
- **NKSF/NCW** - Native Instruments KONTAKT Sample Format через `NksfDecoder`

## Архитектура

```
┌─────────────────────────────────────────────────────────────┐
│                      AudioLoader                            │
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────────────┐ │
│  │NksfDecoder  │  │OggDecoder   │  │JUCE Basic Formats   │ │
│  │(NKSF, NCW)  │  │(OGG Vorbis) │  │(WAV, AIFF, FLAC)    │ │
│  └─────────────┘  └─────────────┘  └─────────────────────┘ │
└─────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────┐
│                     AutoMapper                              │
│  ┌──────────────────┐  ┌─────────────────────────────────┐ │
│  │  PitchDetector   │  │        LoopDetector             │ │
│  │(Autocorrelation) │  │(Energy Envelope + Zero Crossing)│ │
│  └──────────────────┘  └─────────────────────────────────┘ │
└─────────────────────────────────────────────────────────────┘
```

## Компоненты

### AudioLoader.h

#### SampleMetadata
Структура хранит метаданные загруженного семпла:
- `filePath`, `fileName` - путь и имя файла
- `sampleRate` - частота дискретизации
- `bitsPerSample` - разрядность (16/24/32 bit)
- `numChannels` - количество каналов
- `totalSamples` - общее количество сэмплов
- `lengthSeconds` - длительность в секундах
- `detectedRootNote` - определенная корневая нота (MIDI)
- `detectedLoopStart/End` - точки лупа
- `hasLoop` - флаг наличия лупа
- `isCompressedNCW` - флаг сжатия NCW (для NKSF)
- `originalName` - оригинальное имя из метаданных NKSF

#### FormatDecoder (абстрактный класс)
Интерфейс для декодеров форматов:
```cpp
virtual bool canDecode(const juce::File& file) const = 0;
virtual Result<std::unique_ptr<juce::AudioBuffer<float>>> decode(...) = 0;
virtual juce::String getFormatName() const = 0;
```

#### NksfDecoder
Декодер формата NKSF/NCW:
- Парсит RIFF структуру напрямую
- Извлекает чанки: `snAm` (имя), `srAt` (частота), `biDe` (битность), `chNo` (каналы), `daTa` (данные)
- Поддержка 16/24/32-bit PCM
- Обработка интерливных данных
- Предупреждение о сжатии NCW (требуется проприетарная библиотека NI для полной декомпрессии)

#### OggDecoder
Декодер OGG Vorbis:
- Использует JUCE OggVorbisAudioFormat
- Проверка доступности через `JUCE_USE_OGGVORBIS`
- Полная интеграция с JUCE AudioFormatManager

#### AudioLoader (фабрика)
Основной класс загрузки:
- Автоматический выбор декодера по расширению
- Fallback на стандартные форматы JUCE
- Возвращает пару: `(AudioBuffer<float>, SampleMetadata)`
- Обработка ошибок через Result pattern

### AutoMapper.h

#### AnalysisResult
Результат анализа семпла:
- `rootNote` - определенная корневая нота (0-127 MIDI)
- `detectedPitch` - частота в Гц
- `confidence` - уверенность алгоритма (0.0-1.0)
- `loopStart/End` - точки лупа в сэмплах
- `hasLoop` - найден ли луп
- `detectionMethod` - метод определения

#### PitchDetector
Детектор питча методом автокорреляции:
- Удаление DC offset
- Нормализация сигнала
- Автокорреляция с поиском первого значимого пика
- Диапазон обнаружения: 27.5Hz (A0) - 4186Hz (C8)
- Методы конвертации: `frequencyToMidiNote()`, `midiNoteToFrequency()`

#### LoopDetector
Детектор точек лупа:
- Анализ огибающей энергии (окна 10ms)
- Поиск области sustain (стабильная энергия)
- Точная настройка через zero-crossing detection
- Валидация точек лупа (проверка на резкие скачки)
- Корректировка для минимизации артефактов

#### AutoMapper
Главный класс авто-маппинга:
- `analyze(file)` - полный анализ файла
- `analyzeBuffer(buffer)` - анализ буфера без загрузки файла
- `createZoneRange(rootNote)` - создание диапазона зоны
- `distributeSamples(files)` - распределение нескольких семплов по клавиатуре

## Алгоритмы

### Определение питча (Autocorrelation)

1. **Предобработка**:
   - Вычисление среднего значения (DC offset)
   - Нормализация сигнала
   - Ограничение длины анализа (2-3 секунды)

2. **Автокорреляция**:
   ```
   R(lag) = Σ normalized[i] * normalized[i + lag] / (N - lag)
   ```

3. **Поиск пика**:
   - Ограничение диапазона лагов по частоте
   - Поиск локального максимума с порогом 0.3
   - Выбор лага с максимальной корреляцией

4. **Конвертация**:
   ```
   frequency = sampleRate / bestLag
   midiNote = 69 + 12 * log2(frequency / 440)
   ```

### Поиск лупа

1. **Энергетическая огибающая**:
   - Разбиение на окна 10ms
   - Вычисление средней энергии в окне

2. **Поиск sustain области**:
   - Порог: 30% от начальной энергии
   - Фиксация начала и конца области

3. **Zero-crossing refinement**:
   - Поиск ближайшего пересечения нуля
   - Раздельно для start и end точек

4. **Валидация**:
   - Проверка разницы амплитуд в точках (< 0.1)
   - Проверка наклона сигнала (< 0.05)
   - Корректировка при необходимости

### Распределение семплов

1. **Анализ всех файлов**:
   - Попытка определения root note
   - Fallback на парсинг имени файла

2. **Сортировка** по root note

3. **Назначение диапазонов**:
   - Первый семпл: 0 до середины между текущим и следующим
   - Последний семпл: середина между предыдущим и текущим до 127
   - Средние семплы: середина между соседними нотами

## Использование

### Загрузка файла
```cpp
#include "AudioLoader/AudioLoader.h"

Aurora::Audio::AudioLoader loader;
auto result = loader.load(juce::File("/path/to/sample.nksf"));

if (result.succeeded())
{
    const auto& [buffer, metadata] = result.value();
    LOG_INFO("Loaded: " << metadata.fileName.toStdString());
    LOG_INFO("Sample rate: " << metadata.sampleRate);
    LOG_INFO("Root note: " << metadata.detectedRootNote);
}
```

### Авто-маппинг
```cpp
#include "AudioLoader/AutoMapper.h"

// Анализ одного файла
auto analysis = Aurora::Mapper::AutoMapper::analyze(sampleFile);
if (analysis.succeeded())
{
    int rootNote = analysis.value().rootNote;
    bool hasLoop = analysis.value().hasLoop;
    // ...
}

// Распределение группы семплов
std::vector<juce::File> files = { /* список файлов */ };
auto zones = Aurora::Mapper::AutoMapper::distributeSamples(files);

for (const auto& [file, root, low, high] : zones)
{
    LOG_INFO("Zone: " << file.getFileName() 
                      << " Root=" << root 
                      << " Range=" << low << "-" << high);
}
```

## Производительность

### Оптимизации
- **Ленивая загрузка**: Метаданные читаются перед загрузкой аудио
- **Ограничение анализа**: Питч детектируется по первым 2-3 секундам
- **SIMD**: Конвертация форматов оптимизирована через AVX2 (в реализации)
- **Кэширование**: Результаты анализа могут быть закэшированы в БД

### Сложность алгоритмов
| Алгоритм | Временная сложность | Пространственная сложность |
|----------|---------------------|----------------------------|
| Pitch Detection | O(N) | O(N) |
| Loop Detection | O(N) | O(N/windowSize) |
| Sample Distribution | O(M * N) | O(M) |

Где N - количество сэмплов, M - количество файлов

## Расширяемость

### Добавление нового формата
1. Создать класс наследник `FormatDecoder`
2. Реализовать `canDecode()`, `decode()`, `getFormatName()`
3. Зарегистрировать в конструкторе `AudioLoader`

```cpp
class MyFormatDecoder : public FormatDecoder
{
    bool canDecode(const juce::File& file) const override
    {
        return file.hasFileExtension("myfmt");
    }
    
    Result<std::unique_ptr<juce::AudioBuffer<float>>> decode(...) override
    {
        // Реализация
    }
    
    juce::String getFormatName() const override { return "MyFormat"; }
};

// В AudioLoader::AudioLoader()
decoders.push_back(std::make_unique<MyFormatDecoder>());
```

## Интеграция с другими модулями

```
AudioLoader ──► Sampler Engine (SampleLayer)
     │
     ├──► Core (Result pattern, Logger)
     ├──► Utils (Logging)
     │
     └──► Database (кэширование метаданных)
          │
          └──► Browser (быстрый поиск)
```

## Тестирование

### Unit тесты (планируются)
- Загрузка файлов всех поддерживаемых форматов
- Корректность чтения метаданных NKSF
- Точность определения питча (синусоидальные сигналы)
- Надежность поиска лупа (тестовые волны)
- Распределение семплов с различными root notes

### Integration тесты
- Загрузка реальных библиотек семплов
- Стресс-тест с большим количеством файлов
- Проверка памяти при загрузке больших файлов

## Будущие улучшения

1. **NCW Decompression**: Интеграция библиотеки декомпрессии NI (при наличии лицензии)
2. **SFZ/SF2 Support**: Парсинг структур семплирования
3. **Batch Processing**: Массовый анализ папок с прогрессом
4. **Machine Learning**: ML-модель для более точного определения питча
5. **Cloud Metadata**: Загрузка метаданных из онлайн-базы
6. **Waveform Preview**: Генерация миниатюр для браузера

## Зависимости

- **JUCE 8+**: AudioBuffer, File, AudioFormatManager
- **C++17**: std::optional, structured bindings
- **Core Module**: Result pattern, Logger macros

## Лицензирование

Формат NKSF является проприетарным форматом Native Instruments. 
Данный декодер реализует базовую поддержку PCM данных без нарушения прав.
Для полной поддержки сжатия NCW требуется лицензия от Native Instruments.
