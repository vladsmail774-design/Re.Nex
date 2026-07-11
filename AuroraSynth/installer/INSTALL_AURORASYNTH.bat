@echo off
REM ============================================================================
REM AuroraSynth - Простой запуск установщика
REM ============================================================================
REM Этот скрипт проверяет, что вы на Windows, и запускает установщик
REM Просто дважды кликните по этому файлу!
REM ============================================================================

echo.
echo ===========================================================================
echo   AuroraSynth Installer Launcher
echo   Version 1.0.0
echo ===========================================================================
echo.

REM Проверка, что мы на Windows
if not defined ComSpec (
    echo ERROR: This script must be run on Windows
    pause
    exit /b 1
)

REM Проверка архитектуры
if "%PROCESSOR_ARCHITECTURE%"=="AMD64" (
    echo [OK] 64-bit Windows detected
) else if "%PROCESSOR_ARCHITEW6432%"=="AMD64" (
    echo [OK] 64-bit Windows detected
) else (
    echo ERROR: AuroraSynth requires 64-bit Windows
    echo Your system appears to be 32-bit
    pause
    exit /b 1
)

echo.
echo Запуск установщика...
echo.

REM Запуск установщика
if exist "AuroraSynth_1.0.0_Setup.exe" (
    start "" "AuroraSynth_1.0.0_Setup.exe"
    echo.
    echo Установщик запущен!
    echo Следуйте инструкциям на экране.
) else (
    echo ERROR: AuroraSynth_1.0.0_Setup.exe not found!
    echo Make sure this file is in the same folder as the launcher.
    pause
    exit /b 1
)

echo.
echo ===========================================================================
echo Для установки:
echo 1. Следуйте инструкциям мастера установки
echo 2. После установки откройте вашу DAW
echo 3. Найдите AuroraSynth в списке плагинов
echo ===========================================================================
echo.

pause
