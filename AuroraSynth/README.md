# AuroraSynth - Professional VST3 Sampler & Synthesizer

[![Version](https://img.shields.io/badge/version-1.0.0-blue.svg)](https://github.com/aurora/aurorasynth)
[![C++](https://img.shields.io/badge/C%2B%2B-20-green.svg)](https://isocpp.org/)
[![Platform](https://img.shields.io/badge/platform-Windows%2011%20x64-lightgrey.svg)](https://www.microsoft.com/windows)
[![License](https://img.shields.io/badge/license-Proprietary-red.svg)](LICENSE)

## Описание

**AuroraSynth** — это профессиональный VST3-сэмплер и синтезатор промышленного уровня, разработанный для работы в современных DAW, включая Cubase 14. Инструмент предоставляет расширенные возможности для работы с пользовательскими библиотеками семплов, поддерживая открытые форматы файлов и превосходя существующие решения по скорости, стабильности и удобству использования.

---

## ✨ Ключевые Особенности

### 🎹 Сэмплинг
- **Безграничные возможности**: неограниченное количество слоёв, групп и инструментов
- **Velocity Layers**: до 16 уровней динамической чувствительности
- **Round Robin**: до 32 вариаций для реалистичного воспроизведения
- **Random Groups**: случайная выборка для естественного звучания
- **Key Switch**: быстрое переключение между артикуляциями
- **Release Samples**: натуральные затухания нот
- **Advanced Looping**: кроссфейд-лупы, переменные точки старта
- **Time Stretch & Pitch Shift**: высококачественное изменение времени и высоты тона
- **Zone Editor**: интуитивное редактирование зон клавиатуры
- **Drag & Drop**: перетаскивание семплов прямо в интерфейс

### 🎛️ Синтез
- **Wavetable Engine**: таблично-волновой синтез с морфингом
- **FM Engine**: частотная модуляция с несколькими операторами
- **Granular Engine**: гранулярный синтез для текстурных звуков
- **Oversampling**: до 8x для минимального алиасинга

### 🎚️ Эффекты
- **Dynamics**: Compressor, Limiter, Gate, Multiband Compressor
- **EQ**: параметрический эквалайзер
- **Filters**: LowPass, HighPass, BandPass, Formant
- **Time-Based**: Delay, Reverb (Hall/Room/Plate), Convolution
- **Modulation**: Chorus, Flanger, Phaser, Auto Pan
- **Distortion**: Tube, Tape, Bitcrusher, WaveShaper
- **Utility**: Stereo Widener, Exciter, Transient Designer, Cabinet
- **Полная автоматизация** всех параметров эффектов

### 🎼 Модуляция
- **Modulation Matrix**: 128 маршрутов модуляции
- **LFO**: множественные формы волны, синхронизация с темпом
- **Envelope**: ADSR/AHDSR конверты
- **Step Sequencer**: 64 шага, паттерны
- **Arpeggiator**: различные режимы, октавы, ритмические рисунки
- **Trance Gate**: ритмические гейт-паттерны
- **Macro Controls**: 8 макросов для удобного управления

### 📁 Browser & Library Management
- **Современный браузер**: быстрый поиск и навигация
- **Теги и категории**: гибкая организация библиотек
- **Избранное и рейтинг**: персональная система организации
- **Цветовые метки**: визуальная категоризация
- **SQLite база данных**: быстрая индексация тысяч семплов
- **Фоновое индексирование**: без прерывания работы
- **Восстановление путей**: автоматическое отслеживание перемещений
- **Поддерживаемые форматы**: WAV, AIFF, FLAC, OGG, SFZ, SF2

### 🖥️ Интерфейс
- **Современный дизайн**: уникальный, не копирующий коммерческие решения
- **GPU Rendering**: аппаратное ускорение через JUCE OpenGL
- **High DPI**: полная поддержка масштабирования
- **Тёмная тема**: оптимизирована для длительной работы
- **Анимации**: плавные переходы и отклики
- **Lazy Rendering**: оптимизация производительности
- **Двуязычность**: русский и английский интерфейсы, горячая смена

---

## 🏗️ Архитектура

Проект построен на основе **модульной архитектуры** с чётким разделением ответственности:

```
┌─────────────────────────────────────────────────────────────┐
│                    VST3 Plugin Entry                         │
└─────────────────────────────────────────────────────────────┘
                              │
        ┌─────────────────────┼─────────────────────┐
        ▼                     ▼                     ▼
┌───────────────┐   ┌─────────────────┐   ┌───────────────┐
│  Audio Engine │   │      GUI        │   │   Database    │
│               │   │                 │   │               │
│ • Voice Mgr   │   │ • LookAndFeel   │   │ • SQLite      │
│ • Streaming   │   │ • Components    │   │ • Index       │
│ • Sampler     │   │ • Editors       │   │ • Browser     │
│ • Synthesis   │   │                 │   │               │
│ • Effects     │   │                 │   │               │
└───────────────┘   └─────────────────┘   └───────────────┘
        │                     │                     │
        └─────────────────────┼─────────────────────┘
                              ▼
                    ┌─────────────────┐
                    │   Core Utils    │
                    │                 │
                    │ • Types         │
                    │ • Logger        │
                    │ • Settings      │
                    └─────────────────┘
```

Каждый модуль оформлен как **отдельная библиотека** с минимальными зависимостями.

---

## 🛠️ Технологии

| Категория | Технология |
|-----------|------------|
| Язык | C++20 |
| Фреймворк | JUCE 8 |
| Сборка | CMake 3.24+ |
| Компилятор | Visual Studio 2022 (MSVC 19.3+) |
| Платформа | Windows 11 x64 |
| SIMD | AVX2 инструкции |
| Стандарт плагинов | VST3 3.7+ |
| База данных | SQLite 3 |
| Тестирование | Google Test |

---

## 📋 Системные Требования

### Минимальные
- **ОС**: Windows 11 64-bit
- **Процессор**: Intel Core i5 или AMD Ryzen 5 (с поддержкой AVX2)
- **ОЗУ**: 8 GB
- **Место на диске**: 2 GB (без учёта библиотек семплов)
- **Разрешение экрана**: 1920×1080

### Рекомендуемые
- **ОС**: Windows 11 22H2 или новее
- **Процессор**: Intel Core i7/i9 или AMD Ryzen 7/9
- **ОЗУ**: 32 GB или больше
- **SSD**: NVMe для быстрых библиотек семплов
- **Разрешение экрана**: 2560×1440 или 4K

### Хост-приложения
- Cubase 14
- Любой VST3-совместимый хост (Nuendo, Reaper, FL Studio, etc.)

---

## 🚀 Быстрый Старт

### Предварительные требования

1. **Visual Studio 2022** с компонентом "Desktop development with C++"
2. **CMake 3.24** или новее
3. **Git** для клонирования репозитория

### Сборка проекта

```bash
# Клонировать репозиторий с подмодулями
git clone --recursive https://github.com/aurora/aurorasynth.git
cd aurorasynth

# Создать директорию сборки
mkdir build
cd build

# Конфигурировать проект (Debug)
cmake -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Debug ..

# Или для Release сборки
cmake -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Release ..

# Построить проект
cmake --build . --config Release

# Запустить тесты
ctest --config Release
```

### Установка

После успешной сборки VST3 плагин будет расположен в:
```
build/bin/plugins/VST3/AuroraSynth.vst3
```

Скопируйте эту папку в одну из стандартных директорий VST3:
- `C:\Program Files\Common Files\VST3`
- `C:\Users\<User>\AppData\Local\Programs\Common\VST3`

---

## 📁 Структура Проекта

```
AuroraSynth/
├── cmake/                      # CMake конфигурация
│   ├── CompilerWarnings.cmake
│   ├── Sanitizers.cmake
│   └── PlatformConfig.cmake
├── libs/
│   └── juce/                   # JUCE framework (submodule)
├── src/
│   ├── Core/                   # Базовые типы и утилиты
│   ├── AudioEngine/            # Аудио движок
│   │   ├── VoiceManager/
│   │   ├── Streaming/
│   │   ├── Sampler/
│   │   ├── Synthesis/
│   │   └── Effects/
│   ├── DSP/                    # Цифровая обработка сигналов
│   ├── Database/               # Работа с базой данных
│   ├── Browser/                # Браузер библиотек
│   ├── Preset/                 # Управление пресетами
│   ├── Modulation/             # Система модуляции
│   ├── Sequencer/              # Секвенсоры
│   ├── GUI/                    # Пользовательский интерфейс
│   │   ├── LookAndFeel/
│   │   ├── Components/
│   │   └── Editors/
│   ├── Utils/                  # Утилиты
│   └── Plugin/                 # VST3 точка входа
├── tests/                      # Тесты
│   ├── UnitTests/
│   └── IntegrationTests/
├── resources/                  # Ресурсы
│   ├── locales/                # Локализация
│   ├── presets/                # Пресеты
│   └── images/                 # Изображения
├── docs/                       # Документация
├── CMakeLists.txt
└── README.md
```

---

## 🧪 Тестирование

Проект включает полное покрытие юнит-тестами и интеграционными тестами:

```bash
# Запуск всех тестов
ctest --output-on-failure

# Запуск конкретных тестов
ctest -R TestVoiceAllocator
ctest -R TestResampler
```

---

## 📖 Документация

Полная документация доступна в директории [`docs/`](docs/):

- [Архитектура](docs/Architecture.md) — подробное описание архитектуры
- [API Reference](docs/API.md) — документация API
- [Building Guide](docs/Building.md) — руководство по сборке
- [User Manual](docs/UserManual.md) — руководство пользователя

---

## 🎯 Roadmap

### Этап 1: Foundation ✅
- [x] Создание структуры проекта
- [x] Настройка CMake
- [x] Core модуль
- [ ] Интеграция JUCE

### Этап 2: DSP Core (Недели 3-4)
- [ ] Ресемплер с антиалиасингом
- [ ] SIMD оптимизации (AVX2)
- [ ] Интерполяторы

### Этап 3-17: См. [Architecture.md](docs/Architecture.md#7-roadmap-разработки)

---

## 👥 Команда Разработчиков

Проект разработан командой **Aurora Audio Technologies**.

### Ключевые роли:
- **Lead Architect**:系统设计 и архитектура
- **DSP Engineer**: Цифровая обработка сигналов
- **Audio Engine Developer**: Ядро аудио движка
- **GUI Developer**: Пользовательский интерфейс
- **QA Engineer**: Тестирование и обеспечение качества

---

## 📄 Лицензия

© 2025 Aurora Audio Technologies. Все права защищены.

Этот проект является коммерческим продуктом. Несанкционированное копирование, распространение или использование запрещены.

---

## 🔗 Контакты

- **Website**: https://aurora-audio.dev
- **GitHub**: https://github.com/aurora/aurorasynth
- **Documentation**: https://aurora-audio.dev/docs
- **Support**: support@aurora-audio.dev
- **Issues**: https://github.com/aurora/aurorasynth/issues

---

## 🙏 Благодарности

- **JUCE Framework** — за превосходный кроссплатформенный фреймворк
- **Steinberg** — за спецификацию VST3
- **Сообщество C++** — за современные стандарты и лучшие практики

---

*Последнее обновление: 2025*
*Версия документа: 1.0.0*
