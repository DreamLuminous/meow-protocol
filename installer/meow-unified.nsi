Unicode true
RequestExecutionLevel admin
ManifestDPIAware true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "nsDialogs.nsh"

!define PRODUCT "喵化协议"
!define REGKEY "Software\DreamWalk\MeowProtocol\Input"
!define UNINSTALL "Software\Microsoft\Windows\CurrentVersion\Uninstall\DreamWalk.MeowProtocol"

Name "${PRODUCT}"
OutFile "..\release-unified\meow-setup-v0.1-x64.exe"
InstallDir "$PROGRAMFILES64\DreamWalk\MeowProtocol"
InstallDirRegKey HKLM "${UNINSTALL}" "InstallLocation"
Icon "..\resources\meow.ico"
UninstallIcon "..\resources\meow.ico"
ShowInstDetails show
ShowUninstDetails show
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
UninstPage custom un.DataPage un.DataPageLeave
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "SimpChinese"

Var /GLOBAL RemovePersonalData
Var /GLOBAL RemoveDataCheckbox
Function un.DataPage
  nsDialogs::Create 1018
  Pop $0
  ${NSD_CreateLabel} 0 0 100% 32u "输入法与程序文件会卸载。个人设置、词库和档案默认保留，便于重新安装。"
  Pop $1
  ${NSD_CreateCheckbox} 0 44u 100% 24u "同时删除个人数据（不可恢复）"
  Pop $RemoveDataCheckbox
  nsDialogs::Show
FunctionEnd
Function un.DataPageLeave
  ${NSD_GetState} $RemoveDataCheckbox $RemovePersonalData
FunctionEnd

Section "喵化协议与输入法" Main
  SectionIn RO
  SetRegView 64
  ; Stop the desktop service before writing files. A loaded TSF DLL may still
  ; be held by a text application; in that case do not create a partial upgrade.
  ExecWait '"$SYSDIR\taskkill.exe" /F /IM meow.exe' $0
  ReadRegStr $2 HKLM "${REGKEY}" "WeaselRoot"
  ${If} $2 == ""
    StrCpy $2 "$INSTDIR\weasel"
  ${EndIf}
  IfFileExists "$2\WeaselServer.exe" 0 +2
  ExecWait '"$2\WeaselServer.exe" /q'
  ReadRegStr $4 HKLM "${REGKEY}" "ActiveTsf"
  ${If} $4 == ""
    StrCpy $4 "$2\meow-tsf.dll"
  ${EndIf}
  System::Call 'kernel32::GetTickCount() i .r1'
  StrCpy $3 "$INSTDIR\weasel\build-$1"
  ; Install the complete input runtime side by side. Other applications may
  ; keep the old TSF and its dependent DLLs loaded until they exit.
  SetOutPath "$INSTDIR"
  File "..\release-unified\meow.exe"
  File "..\release-unified\meow_migrate_native.exe"
  File "..\release-unified\WEASEL-LICENSE.txt"
  File "..\release-unified\LIBRIME-LICENSE.txt"
  File "..\release-unified\LICENSE.txt"
  File "..\release-unified\LICENSE_SCOPE.md"
  File "..\release-unified\NOTICE.txt"
  File "..\release-unified\SOURCE.md"
  File "..\release-unified\THIRD_PARTY_NOTICES.txt"
  File "..\release-unified\QRCODEGEN-LICENSE.txt"
  File "..\release-unified\LUNA-PINYIN-LICENSE.txt"
  File "..\release-unified\RIME-PRELUDE-LICENSE.txt"
  File "..\release-unified\BOOST-LICENSE.txt"
  File "..\release-unified\ARGON2-LICENSE.txt"
  File "..\release-unified\WEBVIEW2-LICENSE.txt"
  File "..\release-unified\7ZIP-LICENSE.txt"
  File "..\release-unified\CURL-LICENSE.txt"
  File "..\release-unified\WINSPARKLE-LICENSE.txt"
  File "..\release-unified\meow-weasel-source.zip"
  File "..\release-unified\librime-source.zip"
  SetOutPath "$INSTDIR\THIRD_PARTY_LICENSES"
  File /r "..\THIRD_PARTY_LICENSES\*.*"
  SetOutPath "$3"
  File /r /x meow-tsf.dll "..\release-unified\weasel\*.*"
  File "..\release-unified\weasel\meow-tsf.dll"
  IfFileExists "$4" 0 no_old_tsf
  ExecWait '"$WINDIR\Sysnative\regsvr32.exe" /s /u "$4"' $0
no_old_tsf:
  WriteRegStr HKLM "${REGKEY}" "WeaselRoot" "$3"
  WriteRegStr HKLM "${REGKEY}" "Version" "0.1"
  ; 桌面程序会以当前用户身份再次校正；这里先准备同一用户的 Rime 数据目录，
  ; 避免首次从语言栏启用输入法时落到小狼毫的 %APPDATA%\Rime。
  CreateDirectory "$APPDATA\DreamWalk\MeowProtocol\Rime"
  WriteRegStr HKCU "Software\DreamWalk\MeowProtocol\Input" "RimeUserDir" "$APPDATA\DreamWalk\MeowProtocol\Rime"
  ClearErrors
  ExecWait '"$WINDIR\Sysnative\regsvr32.exe" /s "$3\meow-tsf.dll"' $0
  IfErrors 0 +2
  StrCpy $0 -1
  ${If} $0 != 0
    WriteRegStr HKLM "${REGKEY}" "WeaselRoot" "$2"
    IfFileExists "$4" 0 +2
    ExecWait '"$WINDIR\Sysnative\regsvr32.exe" /s "$4"'
    MessageBox MB_ICONSTOP "输入法注册失败（代码 $0）。安装未完成。"
    Abort
  ${EndIf}
  WriteRegStr HKLM "${REGKEY}" "ActiveTsf" "$3\meow-tsf.dll"
  GetFullPathName $5 "$2"
  GetFullPathName $6 "$INSTDIR\weasel"
  StrLen $0 "$6\build-"
  StrCpy $7 $5 $0
  ${If} $7 == "$6\build-"
    ${If} $5 != "$3"
      RMDir /r /REBOOTOK "$5"
    ${EndIf}
  ${Else}
    Delete /REBOOTOK "$4"
  ${EndIf}
  ExecWait '"$INSTDIR\meow_migrate_native.exe"' $0
  CreateDirectory "$SMPROGRAMS\喵化协议"
  CreateShortcut "$SMPROGRAMS\喵化协议\喵化协议.lnk" "$INSTDIR\meow.exe"
  CreateShortcut "$SMPROGRAMS\喵化协议\卸载喵化协议.lnk" "$INSTDIR\uninstall.exe"
  WriteRegStr HKLM "${UNINSTALL}" "DisplayName" "喵化协议"
  WriteRegStr HKLM "${UNINSTALL}" "DisplayVersion" "0.1"
  WriteRegStr HKLM "${UNINSTALL}" "Publisher" "DreamWalk"
  WriteRegStr HKLM "${UNINSTALL}" "URLInfoAbout" "https://DreamWalk.top"
  WriteRegStr HKLM "${UNINSTALL}" "HelpLink" "https://github.com/DreamLuminous?tab=repositories"
  WriteRegStr HKLM "${UNINSTALL}" "DisplayIcon" "$INSTDIR\meow.exe"
  WriteRegStr HKLM "${UNINSTALL}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "${UNINSTALL}" "UninstallString" '"$INSTDIR\uninstall.exe"'
  WriteRegDWORD HKLM "${UNINSTALL}" "NoModify" 1
  WriteUninstaller "$INSTDIR\uninstall.exe"
SectionEnd

Section /o "创建桌面快捷方式" SEC_DESKTOP
  SetShellVarContext current
  CreateShortcut "$DESKTOP\喵化协议.lnk" "$INSTDIR\meow.exe"
SectionEnd

Section /o "开机启动喵化协议" SEC_STARTUP
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "MeowProtocol" '"$INSTDIR\meow.exe" --background'
SectionEnd

Section "Uninstall"
  SetRegView 64
  ExecWait '"$SYSDIR\taskkill.exe" /F /IM meow.exe' $0
  ReadRegStr $2 HKLM "${REGKEY}" "WeaselRoot"
  ${If} $2 == ""
    StrCpy $2 "$INSTDIR\weasel"
  ${EndIf}
  IfFileExists "$2\WeaselServer.exe" 0 +2
  ExecWait '"$2\WeaselServer.exe" /q'
  ReadRegStr $3 HKLM "${REGKEY}" "ActiveTsf"
  ${If} $3 == ""
    StrCpy $3 "$2\meow-tsf.dll"
  ${EndIf}
  IfFileExists "$3" 0 no_tsf_file
  ExecWait '"$WINDIR\Sysnative\regsvr32.exe" /s /u "$3"' $0
no_tsf_file:
  ExecWait '"$INSTDIR\meow_migrate_native.exe" --uninstall-current' $0
  ExecWait '"$INSTDIR\meow_migrate_native.exe" --uninstall' $0
  DeleteRegValue HKLM "Software\Microsoft\Windows\CurrentVersion\Run" "DreamWalkMeowInput"
  DeleteRegValue HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "MeowProtocol"
  DeleteRegKey HKLM "${REGKEY}"
  DeleteRegKey HKLM "Software\DreamWalk\MeowProtocol"
  DeleteRegKey HKCU "Software\DreamWalk\MeowProtocol\Input"
  DeleteRegKey HKLM "${UNINSTALL}"
  Delete "$SMPROGRAMS\喵化协议\喵化协议.lnk"
  Delete "$DESKTOP\喵化协议.lnk"
  Delete "$SMPROGRAMS\喵化协议\卸载喵化协议.lnk"
  RMDir "$SMPROGRAMS\喵化协议"
  RMDir /r /REBOOTOK "$INSTDIR"
  ; 已被资源管理器/微信等进程加载的旧 DLL 无法立刻删除，登记到重启后清理。
  Delete /REBOOTOK "$INSTDIR\weasel\weaselx64.dll"
  Delete /REBOOTOK "$INSTDIR\weasel\meow-tsf.dll"
  Delete /REBOOTOK "$3"
  RMDir /REBOOTOK "$INSTDIR\weasel"
  RMDir /REBOOTOK "$INSTDIR"
  ${If} $RemovePersonalData == ${BST_CHECKED}
    RMDir /r "$LOCALAPPDATA\DreamWalk\MeowProtocol"
    RMDir /r "$APPDATA\DreamWalk\MeowProtocol"
  ${EndIf}
  IfRebootFlag 0 +2
  MessageBox MB_ICONINFORMATION "有输入法文件仍被系统使用，Windows 会在重启后完成清理。重新安装前请先重启。"
SectionEnd
