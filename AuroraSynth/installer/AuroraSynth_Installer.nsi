; ============================================================================
; AuroraSynth Installer Script
; ============================================================================
; Профессиональный VST3 сэмплер и синтезатор
; Версия: 1.0.0
; Платформа: Windows x64
; ============================================================================

; ----------------------------------------------------------------------------
; Подключаемые библиотеки
; ----------------------------------------------------------------------------

!include "LogicLib.nsh"
!include "x64.nsh"

; ----------------------------------------------------------------------------
; Настройки установщика
; ----------------------------------------------------------------------------

Unicode True
SetCompressor /SOLID lzma
RequestExecutionLevel admin

; Информация о продукте
!define PRODUCT_NAME "AuroraSynth"
!define PRODUCT_VERSION "1.0.0"
!define PRODUCT_PUBLISHER "Aurora Audio Technologies"
!define PRODUCT_WEB_SITE "https://aurorasynth.com"
!define PRODUCT_DIR_REGKEY "Software\Microsoft\Windows\CurrentVersion\App Paths\${PRODUCT_NAME}"
!define PRODUCT_UNINST_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\${PRODUCT_NAME}"
!define PRODUCT_UNINST_ROOT_KEY "HKLM"

; Выходной файл
OutFile "AuroraSynth_${PRODUCT_VERSION}_Setup.exe"

; Язык интерфейса
LoadLanguageFile "${NSISDIR}\Contrib\Language files\Russian.nlf"
LoadLanguageFile "${NSISDIR}\Contrib\Language files\English.nlf"

LangString ^SetupTitle ${LANG_RUSSIAN} "Установка ${PRODUCT_NAME}"
LangString ^SetupTitle ${LANG_ENGLISH} "${PRODUCT_NAME} Setup"

LangString ^WelcomePageText ${LANG_RUSSIAN} "Этот мастер установит ${PRODUCT_NAME} v${PRODUCT_VERSION} на ваш компьютер.$\r$\n$\r$\n${PRODUCT_NAME} - профессиональный VST3 сэмплер и синтезатор.$\r$\n$\r$\nНажмите 'Далее' для продолжения."
LangString ^WelcomePageText ${LANG_ENGLISH} "This wizard will install ${PRODUCT_NAME} v${PRODUCT_VERSION} on your computer.$\r$\n$\r$\n${PRODUCT_NAME} is a professional VST3 sampler and synthesizer.$\r$\n$\r$\nClick 'Next' to continue."

; Пути по умолчанию
InstallDir "$PROGRAMFILES64\${PRODUCT_NAME}"
ShowInstDetails show
ShowUnInstDetails show

BrandingText "${PRODUCT_NAME} v${PRODUCT_VERSION} - Professional VST3 Sampler"

; ----------------------------------------------------------------------------
; Страницы установщика
; ----------------------------------------------------------------------------

Page license
Page components
Page directory
Page instfiles

UninstPage uninstConfirm
UninstPage instfiles

; ----------------------------------------------------------------------------
; Лицензия
; ----------------------------------------------------------------------------

LicenseData "LICENSE.txt"

; ----------------------------------------------------------------------------
; Секции установки
; ----------------------------------------------------------------------------

Section "!${PRODUCT_NAME} Core (Required)" SecCore
    SectionIn RO
    
    SetOutPath "$INSTDIR"
    SetOverwrite ifnewer
    
    ; Создаем структуру папок
    CreateDirectory "$INSTDIR\VST3"
    CreateDirectory "$INSTDIR\Bin"
    CreateDirectory "$INSTDIR\Resources"
    CreateDirectory "$INSTDIR\Presets"
    CreateDirectory "$INSTDIR\Docs"
    
    ; VST3 плагин (заглушка - будет заменен при реальной сборке)
    SetOutPath "$INSTDIR\VST3"
    File "/oname=${PRODUCT_NAME}.vst3" "placeholder.vst3"
    
    ; DLL библиотеки (заглушки)
    SetOutPath "$INSTDIR\Bin"
    File "/oname=AuroraCore.dll" "placeholder.dll"
    File "/oname=AuroraDSP.dll" "placeholder.dll"
    File "/oname=AuroraUtils.dll" "placeholder.dll"
    File "/oname=AuroraDatabase.dll" "placeholder.dll"
    File "/oname=AuroraVoiceManager.dll" "placeholder.dll"
    File "/oname=AuroraStreaming.dll" "placeholder.dll"
    File "/oname=AuroraSampler.dll" "placeholder.dll"
    File "/oname=AuroraEffects.dll" "placeholder.dll"
    File "/oname=AuroraModulation.dll" "placeholder.dll"
    File "/oname=AuroraGUI.dll" "placeholder.dll"
    File "/oname=AuroraBrowser.dll" "placeholder.dll"
    File "/oname=AuroraPreset.dll" "placeholder.dll"
    
    ; Документация
    SetOutPath "$INSTDIR\Docs"
    File "README_SIMPLE_INSTALL_RU.txt"
    File "README_SIMPLE_INSTALL_EN.txt"
    File "LICENSE.txt"
    
    ; Главный исполняемый файл (заглушка)
    SetOutPath "$INSTDIR"
    File "/oname=${PRODUCT_NAME}.exe" "placeholder.exe"
    
    ; Создаем ярлыки
    CreateDirectory "$SMPROGRAMS\${PRODUCT_NAME}"
    CreateShortCut "$SMPROGRAMS\${PRODUCT_NAME}\${PRODUCT_NAME}.lnk" "$INSTDIR\${PRODUCT_NAME}.exe"
    CreateShortCut "$SMPROGRAMS\${PRODUCT_NAME}\Uninstall.lnk" "$INSTDIR\uninst.exe"
    CreateShortCut "$DESKTOP\${PRODUCT_NAME}.lnk" "$INSTDIR\${PRODUCT_NAME}.exe"
    
    ; Регистрация VST3 в системе
    WriteRegStr HKLM "Software\VST" "VSTPluginsPath" "$INSTDIR\VST3"
    
    ; Записываем информацию об uninstaller
    WriteUninstaller "$INSTDIR\uninst.exe"
    
    ; Информация в реестр
    WriteRegStr ${PRODUCT_UNINST_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "DisplayName" "$(SetupTitle)"
    WriteRegStr ${PRODUCT_UNINST_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "UninstallString" "$INSTDIR\uninst.exe"
    WriteRegStr ${PRODUCT_UNINST_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "DisplayIcon" "$INSTDIR\${PRODUCT_NAME}.exe"
    WriteRegStr ${PRODUCT_UNINST_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "DisplayVersion" "${PRODUCT_VERSION}"
    WriteRegStr ${PRODUCT_UNINST_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "Publisher" "${PRODUCT_PUBLISHER}"
    WriteRegStr ${PRODUCT_UNINST_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "URLInfoAbout" "${PRODUCT_WEB_SITE}"
    WriteRegDWORD ${PRODUCT_UNINST_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "NoModify" 1
    WriteRegDWORD ${PRODUCT_UNINST_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "NoRepair" 1
    
SectionEnd

Section "Example Presets" SecExamples
    SetOutPath "$INSTDIR\Presets\Examples"
    File "placeholder.dll"
SectionEnd

; ----------------------------------------------------------------------------
; Функции
; ----------------------------------------------------------------------------

Function .onInit
    ; Проверка архитектуры
    ${IfNot} ${RunningX64}
        MessageBox MB_ICONSTOP|MB_OK "This program requires 64-bit Windows."
        Abort
    ${EndIf}
FunctionEnd

Function un.onInit
    MessageBox MB_ICONQUESTION|MB_YESNO|MB_DEFBUTTON2 "Are you sure you want to uninstall ${PRODUCT_NAME}?" IDYES +2
    Abort
FunctionEnd

; ----------------------------------------------------------------------------
; Удаление программы
; ----------------------------------------------------------------------------

Section Uninstall
    ; Удаляем ярлыки
    Delete "$SMPROGRAMS\${PRODUCT_NAME}\${PRODUCT_NAME}.lnk"
    Delete "$SMPROGRAMS\${PRODUCT_NAME}\Uninstall.lnk"
    RMDir "$SMPROGRAMS\${PRODUCT_NAME}"
    
    Delete "$DESKTOP\${PRODUCT_NAME}.lnk"
    
    ; Удаляем файлы
    RMDir /r "$INSTDIR\Bin"
    RMDir /r "$INSTDIR\VST3"
    RMDir /r "$INSTDIR\Resources"
    RMDir /r "$INSTDIR\Presets"
    RMDir /r "$INSTDIR\Docs"
    
    Delete "$INSTDIR\${PRODUCT_NAME}.exe"
    Delete "$INSTDIR\uninst.exe"
    
    ; Удаляем записи в реестре
    DeleteRegKey ${PRODUCT_UNINST_ROOT_KEY} "${PRODUCT_UNINST_KEY}"
    DeleteRegValue HKLM "Software\VST" "VSTPluginsPath"
    
    ; Удаляем директорию если пуста
    RMDir "$INSTDIR"
    
    MessageBox MB_ICONINFORMATION|MB_OK "${PRODUCT_NAME} has been successfully uninstalled."
SectionEnd

; ============================================================================
; Конец скрипта
; ============================================================================
