; kerosampler installer for OpenUtau (NSIS 3, Unicode). Build with ./build.sh, which gathers
; kerosampler.exe, kerosampler.yaml, OpenUtauKero.dll, README.md and LICENSE.txt (the license
; followed by the third-party notices, UTF-8 with BOM for the license page) into build/ and
; runs makensis there.

Unicode true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "FileFunc.nsh"
!include "x64.nsh"

!define PRODUCT_NAME "kerosampler for OpenUtau"
!define /file PRODUCT_VERSION "VERSION"   ; OpenUtau version + release number
!define UNINST_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Kerosampler"
!define OLD_UNINST_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\OpenUtauAutotune"
!define OU_UNINST_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\OpenUtau"

Name "${PRODUCT_NAME} ${PRODUCT_VERSION}"
OutFile "kerosampler-setup.exe"   ; fixed name so releases/latest/download/kerosampler-setup.exe works
RequestExecutionLevel user        ; writes only to the OpenUtau data folder, LocalAppData and HKCU
InstallDir ""
ShowInstDetails show

Var DataDir                       ; OpenUtau data folder (Resamplers lives here)
; The uninstaller lives outside Resamplers: OpenUtau lists every exe there as a resampler.
!define UNINST_DIR "$LOCALAPPDATA\Kerosampler"
!define OLD_UNINST_DIR "$LOCALAPPDATA\OpenUtauAutotune"

!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TEXT "This installs kerosampler ${PRODUCT_VERSION}, a hard-tune resampler for OpenUtau.$\r$\n$\r$\nAfter installing, set a track's renderer to CLASSIC and its resampler to kerosampler to pitch-snap every note. Per-part settings are in the piano roll under Batch Edits > External > Kero settings.$\r$\n$\r$\nAn earlier 'OpenUtau autotune' install is replaced.$\r$\n$\r$\nClose OpenUtau before continuing."
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "LICENSE.txt"
!define MUI_DIRECTORYPAGE_TEXT_TOP "Select the folder that contains OpenUtau.exe. An installed OpenUtau is found automatically; for the portable version, select its folder."
!define MUI_DIRECTORYPAGE_TEXT_DESTINATION "OpenUtau folder"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TEXT "Installation complete.$\r$\n$\r$\nStart OpenUtau, then:$\r$\n  Track header: click the renderer name and choose CLASSIC$\r$\n  Track settings (gear): Resampler kerosampler\kerosampler.exe$\r$\n$\r$\nPer-part settings: piano roll > Batch Edits > External > Kero settings.$\r$\n$\r$\nTracks that used the old autotune resampler need kerosampler selected again."
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"

; Installed OpenUtau: its uninstaller path, in the 32- or 64-bit registry view.
Function FindOpenUtau
  ReadRegStr $0 HKLM "${OU_UNINST_KEY}" "UninstallString"
  ${If} $0 == ""
  ${AndIf} ${RunningX64}
    SetRegView 64
    ReadRegStr $0 HKLM "${OU_UNINST_KEY}" "UninstallString"
    SetRegView 32
  ${EndIf}
  ${If} $0 == ""
    ReadRegStr $0 HKCU "${OU_UNINST_KEY}" "UninstallString"
  ${EndIf}
  ${If} $0 != ""
    ${GetParent} $0 $0
    StrCpy $INSTDIR $0
  ${ElseIf} ${FileExists} "$PROGRAMFILES64\OpenUtau\OpenUtau.exe"
    StrCpy $INSTDIR "$PROGRAMFILES64\OpenUtau"
  ${EndIf}
FunctionEnd

Function .onInit
  Call FindOpenUtau
FunctionEnd

; Next is enabled only for a folder that contains OpenUtau.exe.
Function .onVerifyInstDir
  ${IfNot} ${FileExists} "$INSTDIR\OpenUtau.exe"
    Abort
  ${EndIf}
FunctionEnd

; The product was called "OpenUtau autotune" before; both plugin DLLs loaded together would
; each add a menu item and a part sync, so the old files and its uninstall entry go first.
Function RemoveOldAutotune
  Delete "$DataDir\Plugins\OpenUtauAutotune.dll"
  Delete "$DataDir\Resamplers\autotune\autotune.exe"
  Delete "$DataDir\Resamplers\autotune\autotune.yaml"
  Delete "$DataDir\Resamplers\autotune\README.md"
  Delete "$DataDir\Resamplers\autotune\THIRD_PARTY_NOTICES.txt"
  Delete "$DataDir\Resamplers\autotune\uninstall.exe"
  RMDir "$DataDir\Resamplers\autotune"
  Delete "${OLD_UNINST_DIR}\uninstall.exe"
  RMDir "${OLD_UNINST_DIR}"
  DeleteRegKey HKCU "${OLD_UNINST_KEY}"
FunctionEnd

Function WarnIfRunning
  retry:
  nsExec::ExecToStack 'tasklist /FI "IMAGENAME eq OpenUtau.exe" /NH'
  Pop $0
  Pop $1
  StrCpy $2 0
  StrCpy $4 0
  ${Do}
    StrCpy $3 $1 12 $2
    ${If} $3 == "OpenUtau.exe"
      StrCpy $4 1
      ${Break}
    ${EndIf}
    ${If} $3 == ""
      ${Break}
    ${EndIf}
    IntOp $2 $2 + 1
  ${Loop}
  ${If} $4 == 1
    MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "OpenUtau is running. Close it, then press Retry." IDRETRY retry
    Abort "Installation cancelled because OpenUtau is running."
  ${EndIf}
FunctionEnd

Section "kerosampler" SecMain
  SectionIn RO
  Call WarnIfRunning

  ; OpenUtau keeps its data next to the exe (portable) or in Documents\OpenUtau (installed.txt).
  ${If} ${FileExists} "$INSTDIR\installed.txt"
    StrCpy $DataDir "$DOCUMENTS\OpenUtau"
  ${Else}
    StrCpy $DataDir "$INSTDIR"
  ${EndIf}

  Call RemoveOldAutotune
  SetOutPath "$DataDir\Resamplers\kerosampler"
  File "kerosampler.exe"
  File "kerosampler.yaml"
  File "README.md"
  File "LICENSE.txt"
  SetOutPath "$DataDir\Plugins"
  File "OpenUtauKero.dll"
  CreateDirectory "${UNINST_DIR}"
  WriteUninstaller "${UNINST_DIR}\uninstall.exe"
  WriteRegStr HKCU "${UNINST_KEY}" "DataDir" "$DataDir"

  WriteRegStr HKCU "${UNINST_KEY}" "DisplayName" "${PRODUCT_NAME}"
  WriteRegStr HKCU "${UNINST_KEY}" "DisplayVersion" "${PRODUCT_VERSION}"
  WriteRegStr HKCU "${UNINST_KEY}" "InstallLocation" "$DataDir\Resamplers\kerosampler"
  WriteRegStr HKCU "${UNINST_KEY}" "UninstallString" '"${UNINST_DIR}\uninstall.exe"'
  WriteRegDWORD HKCU "${UNINST_KEY}" "NoModify" 1
  WriteRegDWORD HKCU "${UNINST_KEY}" "NoRepair" 1
  DetailPrint "Installed to $DataDir\Resamplers\kerosampler"
SectionEnd

Section "Uninstall"
  ReadRegStr $0 HKCU "${UNINST_KEY}" "DataDir"
  ${If} $0 != ""
    Delete "$0\Plugins\OpenUtauKero.dll"
    Delete "$0\Resamplers\kerosampler\kerosampler.exe"
    Delete "$0\Resamplers\kerosampler\kerosampler.yaml"
    Delete "$0\Resamplers\kerosampler\README.md"
    Delete "$0\Resamplers\kerosampler\LICENSE.txt"
    RMDir "$0\Resamplers\kerosampler"
  ${EndIf}
  Delete "$INSTDIR\uninstall.exe"
  RMDir "$INSTDIR"
  DeleteRegKey HKCU "${UNINST_KEY}"
SectionEnd
