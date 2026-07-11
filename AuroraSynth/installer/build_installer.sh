#!/bin/bash
# ============================================================================
# AuroraSynth Build Script for Linux/WSL
# ============================================================================
# Этот скрипт строит AuroraSynth в среде Linux или WSL
# Запустите: ./build_installer.sh
# ============================================================================

set -e

echo ""
echo "============================================================================"
echo "  AuroraSynth Build Script"
echo "  Version 1.0.0"
echo "============================================================================"
echo ""

# Проверка зависимостей
echo "[1/4] Checking dependencies..."

if ! command -v cmake &> /dev/null; then
    echo "ERROR: CMake not found!"
    echo "Install with: sudo apt-get install cmake"
    exit 1
fi

cmake_version=$(cmake --version | head -n1)
echo "Found: $cmake_version"

if ! command -v g++ &> /dev/null; then
    echo "ERROR: g++ not found!"
    echo "Install with: sudo apt-get install build-essential"
    exit 1
fi

g++_version=$(g++ --version | head -n1)
echo "Found: $g++_version"

NSIS_AVAILABLE=false
if command -v makensis &> /dev/null; then
    nsis_version=$(makensis -VERSION)
    echo "Found: NSIS $nsis_version"
    NSIS_AVAILABLE=true
else
    echo "NOTE: NSIS not found (optional, for Windows installer)"
fi

# Создание директории сборки
echo ""
echo "[2/4] Creating build directory..."
mkdir -p build
cd build

# Конфигурация CMake
echo ""
echo "[3/4] Configuring with CMake..."
cmake .. -DCMAKE_BUILD_TYPE=Release \
         -DCMAKE_CXX_COMPILER=g++ \
         -DCMAKE_C_COMPILER=gcc

# Сборка проекта
echo ""
echo "[4/4] Building AuroraSynth..."
cmake --build . -j$(nproc)

echo ""
echo "============================================================================"
echo "  Build completed successfully!"
echo "============================================================================"
echo ""

cd ..

# Создание установщика (если NSIS доступен)
if [ "$NSIS_AVAILABLE" = true ]; then
    echo "[BONUS] Creating installer..."
    
    mkdir -p installer
    
    LICENSE_FILE=""
    if [ -f "../LICENSE" ]; then
        LICENSE_FILE="../LICENSE"
    elif [ -f "installer/LICENSE.txt" ]; then
        LICENSE_FILE="installer/LICENSE.txt"
    fi
    
    cd installer
    
    if [ -n "$LICENSE_FILE" ]; then
        makensis -DBUILD_DIR="../build" -DLICENSE_FILE="$LICENSE_FILE" AuroraSynth_Installer_Simple.nsi
    else
        makensis -DBUILD_DIR="../build" AuroraSynth_Installer_Simple.nsi
    fi
    
    if [ $? -eq 0 ]; then
        echo ""
        echo "============================================================================"
        echo "  INSTALLER CREATED SUCCESSFULLY!"
        echo "  File: AuroraSynth_1.0.0_Setup.exe"
        echo "============================================================================"
        echo ""
    else
        echo ""
        echo "WARNING: Installer creation failed"
        echo ""
    fi
    
    cd ..
fi

echo "============================================================================"
echo "  BUILD PROCESS COMPLETE"
echo "============================================================================"
echo ""
echo "Next steps:"
echo "1. The compiled files are in the 'build' folder"
echo "2. VST3 plugin: build/VST3/AuroraSynth.vst3"
echo ""
echo "For more information, see: installer/BUILD_AND_INSTALL_GUIDE.txt"
echo ""
