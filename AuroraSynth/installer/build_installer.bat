@echo off
REM ============================================================================
REM AuroraSynth Build Script for Windows
REM ============================================================================
REM Этот скрипт автоматически строит AuroraSynth и создает установщик
REM Запустите этот файл двойным кликом в проводнике Windows
REM ============================================================================

setlocal enabledelayedexpansion

echo.
echo ============================================================================
echo   AuroraSynth Build and Installer Creator
echo   Version 1.0.0
echo ============================================================================
echo.

REM Проверка наличия Visual Studio
echo [1/5] Checking for Visual Studio 2022...
if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" (
    set VS_PATH=C:\Program Files\Microsoft Visual Studio\2022\Community
    echo Found: Visual Studio 2022 Community
) else if exist "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat" (
    set VS_PATH=C:\Program Files\Microsoft Visual Studio\2022\Professional
    echo Found: Visual Studio 2022 Professional
) else if exist "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat" (
    set VS_PATH=C:\Program Files\Microsoft Visual Studio\2022\Enterprise
    echo Found: Visual Studio 2022 Enterprise
) else (
    echo ERROR: Visual Studio 2022 not found!
    echo Please install Visual Studio 2022 from: https://visualstudio.microsoft.com
    pause
    exit /b 1
)

REM Проверка CMake
echo.
echo [2/5] Checking for CMake...
where cmake >nul 2>&1
if %errorlevel% neq 0 (
    echo ERROR: CMake not found in PATH!
    echo Please install CMake 3.24+ from: https://cmake.org/download
    pause
    exit /b 1
)
cmake --version | findstr /C:"version"
if %errorlevel% neq 0 (
    echo WARNING: Could not determine CMake version
)

REM Проверка NSIS
echo.
echo [3/5] Checking for NSIS...
where makensis >nul 2>&1
if %errorlevel% neq 0 (
    echo WARNING: NSIS not found in PATH
    echo Installer will not be created automatically
    echo You can create it manually later using the .nsi script
) else (
    makensis /VERSION
    echo NSIS found - installer will be created
)

REM Создание директории сборки
echo.
echo [4/5] Creating build directory...
if not exist "build" mkdir build
cd build

REM Конфигурация CMake
echo.
echo [5/5] Configuring with CMake...
cmake .. -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Release
if %errorlevel% neq 0 (
    echo.
    echo ERROR: CMake configuration failed!
    echo Check the error messages above.
    cd ..
    pause
    exit /b 1
)

REM Сборка проекта
echo.
echo ============================================================================
echo   Building AuroraSynth...
echo ============================================================================
echo.
cmake --build . --config Release
if %errorlevel% neq 0 (
    echo.
    echo ERROR: Build failed!
    echo Check the error messages above.
    cd ..
    pause
    exit /b 1
)

echo.
echo ============================================================================
echo   Build completed successfully!
echo ============================================================================
echo.

cd ..

REM Создание установщика (если NSIS доступен)
where makensis >nul 2>&1
if %errorlevel% equ 0 (
    echo [BONUS] Creating installer...
    
    if not exist "installer" mkdir installer
    
    cd installer
    
    if exist "..\LICENSE" (
        set LICENSE_FILE=..\LICENSE
    ) else if exist "LICENSE.txt" (
        set LICENSE_FILE=LICENSE.txt
    ) else (
        set LICENSE_FILE=
    )
    
    makensis -DBUILD_DIR="..\build" -DLICENSE_FILE="%LICENSE_FILE%" AuroraSynth_Installer_Simple.nsi
    
    if %errorlevel% equ 0 (
        echo.
        echo ============================================================================
        echo   INSTALLER CREATED SUCCESSFULLY!
        echo   File: AuroraSynth_1.0.0_Setup.exe
        echo ============================================================================
        echo.
    ) else (
        echo.
        echo WARNING: Installer creation failed
        echo You can try creating it manually from the .nsi script
        echo.
    )
    
    cd ..
) else (
    echo.
    echo NOTE: To create the installer, install NSIS from:
    echo       https://sourceforge.net/projects/nsis/files
    echo.
    echo Then run: makensis -DBUILD_DIR="build" installer\AuroraSynth_Installer_Simple.nsi
    echo.
)

echo ============================================================================
echo   BUILD PROCESS COMPLETE
echo ============================================================================
echo.
echo Next steps:
echo 1. The compiled files are in the 'build' folder
echo 2. VST3 plugin: build\VST3\AuroraSynth.vst3
echo 3. Copy VST3 to your DAW's plugin folder or run the installer
echo.
echo For more information, see: installer\BUILD_AND_INSTALL_GUIDE.txt
echo.

pause
