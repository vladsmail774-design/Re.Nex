# AuroraSynth Installer

Это папка содержит все необходимые файлы для создания установщика AuroraSynth.

## Файлы

### Скрипты NSIS (.nsi)
- **AuroraSynth_Installer_Simple.nsi** - Упрощенная версия установщика (рекомендуется)
- **AuroraSynth_Installer.nsi** - Полная версия с дополнительными опциями

### Скрипты сборки
- **build_installer.bat** - Автоматическая сборка для Windows (двойной клик)
- **build_installer.sh** - Автоматическая сборка для Linux/WSL

### Документация
- **BUILD_AND_INSTALL_GUIDE.txt** - Подробное руководство по сборке и установке
- **LICENSE.txt** - Лицензионное соглашение

## Быстрый старт (для пользователей Windows)

### Вариант 1: Автоматическая сборка (Рекомендуется)

1. Убедитесь, что у вас установлены:
   - Visual Studio 2022 с C++ workload
   - CMake 3.24+
   - NSIS (опционально, для создания .exe установщика)

2. Просто запустите двойным кликом:
   ```
   build_installer.bat
   ```

3. Скрипт автоматически:
   - Проверит наличие необходимых инструментов
   - Сконфигурирует проект через CMake
   - Скомпилирует AuroraSynth
   - Создаст установщик (если NSIS установлен)

### Вариант 2: Ручная сборка

```cmd
cd C:\Projects\AuroraSynth
mkdir build
cd build
cmake .. -G "Visual Studio 17 2022" -A x64
cmake --build . --config Release

cd ..\installer
makensis -DBUILD_DIR="..\build" AuroraSynth_Installer_Simple.nsi
```

## Требования к системе

### Для сборки:
- **ОС**: Windows 10/11 x64 или Linux
- **Компилятор**: Visual Studio 2022 (MSVC 19.3+) или GCC 11+
- **CMake**: 3.24 или выше
- **Git**: Для получения субмодуля JUCE
- **NSIS**: 3.08 или выше (для создания установщика)

### Для установки и использования:
- **ОС**: Windows 10/11 x64
- **RAM**: 8 GB минимум, 16 GB рекомендуется
- **Место на диске**: 2 GB
- **DAW**: Cubase, Nuendo, Reaper, Ableton Live, FL Studio и др.

## Структура установщика

После установки файлы будут расположены следующим образом:

```
C:\Program Files\AuroraSynth\
├── AuroraSynth.exe          # Главное приложение (если есть)
├── uninst.exe               # Деинсталлятор
├── VST3\
│   └── AuroraSynth.vst3     # VST3 плагин
├── Bin\
│   ├── AuroraCore.dll
│   ├── AuroraDSP.dll
│   ├── AuroraUtils.dll
│   └── ... другие DLL
├── Resources\
│   └── ... ресурсы интерфейса
├── Presets\
│   └── ... пресеты звуков
└── Docs\
    ├── README.pdf
    └── LICENSE.txt
```

## Регистрация в DAW

Большинство современных DAW автоматически обнаруживают VST3 плагины в 
стандартной папке `C:\Program Files\Common Files\VST3`.

Если ваш плагин не появился:
1. Откройте настройки DAW
2. Найдите раздел "Plugins" или "VST"
3. Добавьте путь: `C:\Program Files\AuroraSynth\VST3`
4. Выполните сканирование плагинов

## Удаление

Для удаления AuroraSynth:
1. Откройте "Панель управления" → "Программы и компоненты"
2. Найдите "AuroraSynth" в списке
3. Нажмите "Удалить"

Или используйте деинсталлятор: `C:\Program Files\AuroraSynth\uninst.exe`

## Поддержка

- **Веб-сайт**: https://aurorasynth.com
- **Email**: support@aurorasynth.com
- **Документация**: См. папку `Docs` после установки

## Лицензия

© 2024 Aurora Audio Technologies. Все права защищены.

См. файл `LICENSE.txt` для полной информации о лицензировании.
