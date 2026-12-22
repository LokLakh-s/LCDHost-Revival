; Per-user installer of LCDHost for 64-bit Windows 10 and later, built by the
; CI with NSIS 3:
;
;   makensis -INPUTCHARSET UTF8 -DVERSION=<x.y.z[-suffix]> -DFILE_VERSION=<x.y.z.0>
;            -DAPP_DIR=<LCDHost.app> -DOUT_FILE=<setup.exe> installer.nsi
;
; It needs no administrator rights: LCDHost goes to
; %LOCALAPPDATA%\Programs\LCDHost, with a Start menu shortcut and, if chosen,
; a start with Windows. An upgrade replaces the previous files. Uninstalling
; keeps the layouts (Documents\LCDHost) and the settings, and leaves the G19
; driver to "Remove driver" in the settings of the G19 plugin.

Unicode true
SetCompressor /SOLID lzma
RequestExecutionLevel user
ManifestDPIAware true

!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "WinVer.nsh"
!include "x64.nsh"
!include "FileFunc.nsh"
!include "Sections.nsh"

!define APP "LCDHost"
!define EXE "bin\LCDHost.exe"
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\LCDHost"
!define RUN_KEY "Software\Microsoft\Windows\CurrentVersion\Run"
; makensis works from the folder of this script: APP_DIR and OUT_FILE must
; be absolute.
!define ICON "..\..\applications\LCDHost\images\LCDHost-Gray.ico"

Name "${APP} ${VERSION}"
OutFile "${OUT_FILE}"
InstallDir "$LOCALAPPDATA\Programs\${APP}"
InstallDirRegKey HKCU "${UNINSTALL_KEY}" "InstallLocation"

!define MUI_ICON "${ICON}"
!define MUI_UNICON "${ICON}"
!define MUI_ABORTWARNING
!define MUI_COMPONENTSPAGE_NODESC

!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\${EXE}"
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

; The language of Windows picks one of these.
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "French"

VIProductVersion "${FILE_VERSION}"
VIAddVersionKey /LANG=${LANG_ENGLISH} "ProductName" "${APP}"
VIAddVersionKey /LANG=${LANG_ENGLISH} "ProductVersion" "${VERSION}"
VIAddVersionKey /LANG=${LANG_ENGLISH} "FileVersion" "${VERSION}"
VIAddVersionKey /LANG=${LANG_ENGLISH} "FileDescription" "${APP} ${VERSION} setup"
VIAddVersionKey /LANG=${LANG_ENGLISH} "LegalCopyright" "GNU GPL v3 or later"

LangString NAME_AUTOSTART ${LANG_ENGLISH} "Start with Windows"
LangString NAME_AUTOSTART ${LANG_FRENCH} "Lancer avec Windows"
LangString MSG_WINDOWS ${LANG_ENGLISH} "LCDHost needs 64-bit Windows 10 or later."
LangString MSG_WINDOWS ${LANG_FRENCH} "LCDHost demande Windows 10 ou plus récent, en 64 bits."
LangString MSG_RUNNING ${LANG_ENGLISH} "LCDHost is running. Exit it (File > Exit, or the menu of its icon in the notification area), then click Retry."
LangString MSG_RUNNING ${LANG_FRENCH} "LCDHost est ouvert. Quittez-le (File > Exit, ou le menu de son icône dans la zone de notification), puis cliquez sur Réessayer."

; closeLCDHost: waits until LCDHost no longer runs from the install folder
; (its executable can only be deleted then), or aborts.
!macro CLOSE_LCDHOST un
Function ${un}closeLCDHost
    ${DoWhile} ${FileExists} "$INSTDIR\${EXE}"
        ClearErrors
        Delete "$INSTDIR\${EXE}"
        ${If} ${Errors}
        ${AndIf} ${Cmd} `MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "$(MSG_RUNNING)" /SD IDCANCEL IDCANCEL`
            Abort
        ${EndIf}
    ${Loop}
FunctionEnd
!macroend
!insertmacro CLOSE_LCDHOST ""
!insertmacro CLOSE_LCDHOST "un."

Function .onInit
    ${If} ${RunningX64}
    ${AndIf} ${AtLeastWin10}
    ${Else}
        MessageBox MB_OK|MB_ICONSTOP "$(MSG_WINDOWS)" /SD IDOK
        Abort
    ${EndIf}
FunctionEnd

Section "LCDHost" SecMain
    SectionIn RO
    Call closeLCDHost
    ; Nothing of the previous version stays: LCDHost loads every library of
    ; its bin folder as a possible plugin.
    RMDir /r "$INSTDIR\bin"
    RMDir /r "$INSTDIR\layouts"

    SetOutPath "$INSTDIR"
    File /r "${APP_DIR}\*.*"
    WriteUninstaller "$INSTDIR\uninstall.exe"

    SetShellVarContext current
    CreateShortcut "$SMPROGRAMS\${APP}.lnk" "$INSTDIR\${EXE}"

    WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayName" "${APP}"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayVersion" "${VERSION}"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "Publisher" "LCDHost Revival"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "URLInfoAbout" "https://github.com/LokLakh-s/LCDHost-Revival"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\${EXE}"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
    WriteRegStr HKCU "${UNINSTALL_KEY}" "QuietUninstallString" '"$INSTDIR\uninstall.exe" /S'
    WriteRegDWORD HKCU "${UNINSTALL_KEY}" "NoModify" 1
    WriteRegDWORD HKCU "${UNINSTALL_KEY}" "NoRepair" 1
    ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
    WriteRegDWORD HKCU "${UNINSTALL_KEY}" "EstimatedSize" $0
SectionEnd

; Minimised to the notification area (--hidden) when the session opens.
Section "$(NAME_AUTOSTART)" SecAutostart
    WriteRegStr HKCU "${RUN_KEY}" "${APP}" '"$INSTDIR\${EXE}" --hidden'
SectionEnd

; An upgrade without the start with Windows turns it off.
Section "-"
    ${IfNot} ${SectionIsSelected} ${SecAutostart}
        DeleteRegValue HKCU "${RUN_KEY}" "${APP}"
    ${EndIf}
SectionEnd

Section "Uninstall"
    Call un.closeLCDHost
    DeleteRegValue HKCU "${RUN_KEY}" "${APP}"
    SetShellVarContext current
    Delete "$SMPROGRAMS\${APP}.lnk"
    RMDir /r "$INSTDIR\bin"
    RMDir /r "$INSTDIR\layouts"
    Delete "$INSTDIR\uninstall.exe"
    RMDir "$INSTDIR"
    DeleteRegKey HKCU "${UNINSTALL_KEY}"
SectionEnd
