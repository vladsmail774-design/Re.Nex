; ============================================================================
; AuroraSynth Installer Script - Simplified Version
; ============================================================================
; Профессиональный VST3 сэмплер и синтезатор
; Версия: 1.0.0
; Платформа: Windows x64
; 
; УПРОЩЕННАЯ ВЕРСИЯ - без внешних зависимостей
; Использование: makensis AuroraSynth_Installer_Simple.nsi
; ============================================================================

Unicode True
SetCompressor lzma
RequestExecutionLevel admin

; ----------------------------------------------------------------------------
; Информация о продукте
; ----------------------------------------------------------------------------

!define PRODUCT_NAME "AuroraSynth"
!define PRODUCT_VERSION "1.0.0"
!define PRODUCT_PUBLISHER "Aurora Audio Technologies"
!define PRODUCT_WEB_SITE "https://aurorasynth.com"
!define PRODUCT_DIR_REGKEY "Software\Microsoft\Windows\CurrentVersion\App Paths\${PRODUCT_NAME}"
!define PRODUCT_UNINST_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\${PRODUCT_NAME}"
!define PRODUCT_UNINST_ROOT_KEY "HKLM"

OutFile "AuroraSynth_${PRODUCT_VERSION}_Setup.exe"

; ----------------------------------------------------------------------------
; Настройки интерфейса
; ----------------------------------------------------------------------------

LoadLanguageFile "${NSISDIR}\Contrib\Language files\Russian.nlf"
LoadLanguageFile "${NSISDIR}\Contrib\Language files\English.nlf"

LangString ^WelcomeTitle ${LANG_RUSSIAN} "Добро пожаловать в мастер установки"
LangString ^WelcomeTitle ${LANG_ENGLISH} "Welcome to the Setup Wizard"

LangString ^WelcomeText ${LANG_RUSSIAN} "Этот мастер установит ${PRODUCT_NAME} v${PRODUCT_VERSION} на ваш компьютер.$\r$\n$\r$\n${PRODUCT_NAME} - профессиональный VST3 сэмплер и синтезатор.$\r$\n$\r$\nНажмите 'Далее' для продолжения."
LangString ^WelcomeText ${LANG_ENGLISH} "This wizard will install ${PRODUCT_NAME} v${PRODUCT_VERSION} on your computer.$\r$\n$\r$\n${PRODUCT_NAME} is a professional VST3 sampler and synthesizer.$\r$\n$\r$\nClick 'Next' to continue."

LangString ^DirTitle ${LANG_RUSSIAN} "Выберите папку для установки"
LangString ^DirTitle ${LANG_ENGLISH} "Choose Installation Folder"

LangString ^DirText ${LANG_RUSSIAN} "Установщик установит ${PRODUCT_NAME} в следующую папку:$\r$\n$\r$\n$INSTDIR$\r$\n$\r$\nНажмите 'Обзор' чтобы выбрать другую папку или 'Далее' для продолжения."
LangString ^DirText ${LANG_ENGLISH} "Setup will install ${PRODUCT_NAME} in the following folder:$\r$\n$\r$\n$INSTDIR$\r$\n$\r$\nClick 'Browse' to select a different folder or 'Next' to continue."

LangString ^InstallTitle ${LANG_RUSSIAN} "Установка"
LangString ^InstallTitle ${LANG_ENGLISH} "Installation"

LangString ^FinishTitle ${LANG_RUSSIAN} "Завершение установки"
LangString ^FinishTitle ${LANG_ENGLISH} "Installation Complete"

LangString ^FinishText ${LANG_RUSSIAN} "Установка ${PRODUCT_NAME} завершена успешно!$\r$\n$\r$\nТеперь вы можете использовать ${PRODUCT_NAME} в вашей DAW (Cubase, Logic, Ableton и др.).$\r$\n$\r$\nVST3 плагин установлен в:$\r$\n$INSTDIR\VST3$\r$\n$\r$\nНажмите 'Готово' для выхода."
LangString ^FinishText ${LANG_ENGLISH} "${PRODUCT_NAME} installation completed successfully!$\r$\n$\r$\nYou can now use ${PRODUCT_NAME} in your DAW (Cubase, Logic, Ableton, etc.).$\r$\n$\r$\nVST3 plugin installed to:$\r$\n$INSTDIR\VST3$\r$\n$\r$\nClick 'Finish' to exit."

; ----------------------------------------------------------------------------
; Параметры установки
; ----------------------------------------------------------------------------

InstallDir "$PROGRAMFILES64\${PRODUCT_NAME}"
InstallDirRegKey HKLM "${PRODUCT_DIR_REGKEY}" ""
ShowInstDetails show
ShowUnInstDetails show

BrandingText "${PRODUCT_NAME} v${PRODUCT_VERSION}"

; ----------------------------------------------------------------------------
; Лицензия (встроенная) - должна быть до страниц
; ----------------------------------------------------------------------------

LicenseText "Лицензионное соглашение" "License Agreement"
LicenseData "${LICENSE_FILE}"

; ----------------------------------------------------------------------------
; Страницы
; ----------------------------------------------------------------------------

Page license
Page directory
Page instfiles

UninstPage uninstConfirm
UninstPage instfiles

; ----------------------------------------------------------------------------
; Установка
; ----------------------------------------------------------------------------

Section "!${PRODUCT_NAME} (Required)" SecCore
    SectionIn RO
    
    SetOutPath "$INSTDIR"
    SetOverwrite ifnewer
    
    ; Главный файл (опционально)
    ; File /oname=${PRODUCT_NAME}.exe "${BUILD_DIR}\bin\${PRODUCT_NAME}.exe"
    
    ; VST3 плагин
    SetOutPath "$INSTDIR\VST3"
    ; File /oname=${PRODUCT_NAME}.vst3 "${BUILD_DIR}\VST3\${PRODUCT_NAME}.vst3"
    
    ; DLL библиотеки
    SetOutPath "$INSTDIR\Bin"
    ; File /oname=AuroraCore.dll "${BUILD_DIR}\bin\AuroraCore.dll"
    ; File /oname=AuroraDSP.dll "${BUILD_DIR}\bin\AuroraDSP.dll"
    ; File /oname=AuroraUtils.dll "${BUILD_DIR}\bin\AuroraUtils.dll"
    ; File /oname=AuroraDatabase.dll "${BUILD_DIR}\bin\AuroraDatabase.dll"
    ; File /oname=AuroraVoiceManager.dll "${BUILD_DIR}\bin\AuroraVoiceManager.dll"
    ; File /oname=AuroraStreaming.dll "${BUILD_DIR}\bin\AuroraStreaming.dll"
    ; File /oname=AuroraSampler.dll "${BUILD_DIR}\bin\AuroraSampler.dll"
    ; File /oname=AuroraEffects.dll "${BUILD_DIR}\bin\AuroraEffects.dll"
    ; File /oname=AuroraModulation.dll "${BUILD_DIR}\bin\AuroraModulation.dll"
    ; File /oname=AuroraGUI.dll "${BUILD_DIR}\bin\AuroraGUI.dll"
    ; File /oname=AuroraBrowser.dll "${BUILD_DIR}\bin\AuroraBrowser.dll"
    ; File /oname=AuroraPreset.dll "${BUILD_DIR}\bin\AuroraPreset.dll"
    
    ; Ресурсы
    SetOutPath "$INSTDIR\Resources"
    ; File /r "${BUILD_DIR}\resources\*.*"
    
    ; Пресеты
    SetOutPath "$INSTDIR\Presets"
    ; File /r "${BUILD_DIR}\presets\*.*"
    
    ; Документация
    SetOutPath "$INSTDIR\Docs"
    File "${LICENSE_FILE}"
    
    ; Создаем пустые директории для демонстрации
    CreateDirectory "$INSTDIR\VST3"
    CreateDirectory "$INSTDIR\Bin"
    CreateDirectory "$INSTDIR\Resources"
    CreateDirectory "$INSTDIR\Presets"
    
    ; Ярлыки
    CreateDirectory "$SMPROGRAMS\${PRODUCT_NAME}"
    CreateShortCut "$SMPROGRAMS\${PRODUCT_NAME}\Uninstall.lnk" "$INSTDIR\uninst.exe"
    CreateShortCut "$DESKTOP\${PRODUCT_NAME}.lnk" "$INSTDIR"
    
    ; Регистрация VST3
    WriteRegStr HKLM "Software\VST" "VSTPluginsPath" "$INSTDIR\VST3"
    
SectionEnd

Section "Example Projects" SecExamples
    SetOutPath "$INSTDIR\Examples"
    ; File /r "${BUILD_DIR}\examples\*.*"
SectionEnd

Section -Post
    WriteUninstaller "$INSTDIR\uninst.exe"
    
    WriteRegStr ${PRODUCT_UNINST_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "DisplayName" "$(^Name)"
    WriteRegStr ${PRODUCT_UNINST_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "UninstallString" "$INSTDIR\uninst.exe"
    WriteRegStr ${PRODUCT_UNINST_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "DisplayIcon" "$INSTDIR\${PRODUCT_NAME}.exe"
    WriteRegStr ${PRODUCT_UNINST_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "DisplayVersion" "${PRODUCT_VERSION}"
    WriteRegStr ${PRODUCT_UNINST_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "Publisher" "${PRODUCT_PUBLISHER}"
    WriteRegStr ${PRODUCT_UNINST_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "URLInfoAbout" "${PRODUCT_WEB_SITE}"
    WriteRegDWORD ${PRODUCT_UNINST_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "NoModify" 1
    WriteRegDWORD ${PRODUCT_UNINST_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "NoRepair" 1
    
SectionEnd

; ----------------------------------------------------------------------------
; Функции
; ----------------------------------------------------------------------------

!include "LogicLib.nsh"
!include "x64.nsh"

Function .onInit
    ${If} ${RunningX64}
        ; 64-bit OK
    ${Else}
        MessageBox MB_ICONSTOP|MB_OK "This program requires 64-bit Windows."
        Abort
    ${EndIf}
FunctionEnd

Function un.onInit
    ReadRegStr $INSTDIR ${PRODUCT_UNINST_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "UninstallString"
    StrCpy $INSTDIR "$INSTDIR"
    
    MessageBox MB_ICONQUESTION|MB_YESNO|MB_DEFBUTTON2 "Do you really want to uninstall ${PRODUCT_NAME}?" IDYES +2
    Abort
FunctionEnd

; ----------------------------------------------------------------------------
; Удаление
; ----------------------------------------------------------------------------

Section Uninstall
    RMDir /r "$INSTDIR\Bin"
    RMDir /r "$INSTDIR\VST3"
    RMDir /r "$INSTDIR\Resources"
    RMDir /r "$INSTDIR\Presets"
    RMDir /r "$INSTDIR\Docs"
    RMDir /r "$INSTDIR\Examples"
    
    Delete "$INSTDIR\${PRODUCT_NAME}.exe"
    Delete "$INSTDIR\uninst.exe"
    
    Delete "$SMPROGRAMS\${PRODUCT_NAME}\${PRODUCT_NAME}.lnk"
    Delete "$SMPROGRAMS\${PRODUCT_NAME}\Uninstall.lnk"
    RMDir "$SMPROGRAMS\${PRODUCT_NAME}"
    
    Delete "$DESKTOP\${PRODUCT_NAME}.lnk"
    
    DeleteRegKey ${PRODUCT_UNINST_ROOT_KEY} "${PRODUCT_UNINST_KEY}"
    DeleteRegValue HKLM "Software\VST" "VSTPluginsPath"
    
    RMDir "$INSTDIR"
    
    MessageBox MB_ICONINFORMATION|MB_OK "${PRODUCT_NAME} has been uninstalled."
SectionEnd

; ============================================================================
; End of Script
; ============================================================================
