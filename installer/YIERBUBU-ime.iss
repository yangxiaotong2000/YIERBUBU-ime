; YIERBUBU IME + companion pet — per-user installer (does not modify original YIERBUBU).
; Override version from CI: ISCC /DMyAppVersion=1.2.3
#define MyAppName "YIERBUBU IME"
#ifndef MyAppVersion
#define MyAppVersion "0.1.0"
#endif
#define MyAppPublisher "YIERBUBU"
#define MyAppURL "https://github.com/yangxiaotong2000/YIERBUBU-ime"
#define PayloadDir "payload"

[Setup]
AppId={{7E8B9C0D-1A2B-4C5D-9E8F-0A1B2C3D4E5F}}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
DefaultDirName={localappdata}\YIERBUBU-ime
DefaultGroupName=YIERBUBU-ime
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
OutputDir=output
OutputBaseFilename=YIERBUBU-ime-Setup-{#MyAppVersion}
SetupIconFile=icon.ico
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
UninstallDisplayIcon={app}\pet\yierbubu.exe
InfoBeforeFile=
CloseApplications=force
RestartApplications=no
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "创建桌面快捷方式（联动桌宠）"; GroupDescription: "附加选项:"; Flags: unchecked
Name: "startpet"; Description: "安装后启动联动桌宠"; GroupDescription: "附加选项:"; Flags: checkedonce

[Files]
; Staged by scripts\pack_installer.ps1 into installer\payload\
Source: "{#PayloadDir}\yierbubu_ime.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PayloadDir}\rime.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PayloadDir}\register_host.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PayloadDir}\finish_install.ps1"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PayloadDir}\finish_uninstall.ps1"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PayloadDir}\rime_data\*"; DestDir: "{app}\rime_data"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#PayloadDir}\pet\yierbubu.exe"; DestDir: "{app}\pet"; Flags: ignoreversion

[Icons]
Name: "{group}\YIERBUBU-ime Companion Pet"; Filename: "{app}\pet\yierbubu.exe"; WorkingDir: "{app}\pet"
Name: "{group}\卸载 YIERBUBU IME"; Filename: "{uninstallexe}"
Name: "{autodesktop}\YIERBUBU-ime Companion Pet"; Filename: "{app}\pet\yierbubu.exe"; WorkingDir: "{app}\pet"; Tasks: desktopicon

[Run]
; 1) Register TSF DLL (HKCU)
Filename: "{app}\register_host.exe"; Parameters: """{app}\yierbubu_ime.dll"""; StatusMsg: "正在注册输入法…"; Flags: waituntilterminated
; 2) Tip + linked_pet
Filename: "powershell.exe"; Parameters: "-NoProfile -ExecutionPolicy Bypass -File ""{app}\finish_install.ps1"""; StatusMsg: "正在完成配置…"; Flags: waituntilterminated runhidden
; 3) Optional pet launch
Filename: "{app}\pet\yierbubu.exe"; WorkingDir: "{app}\pet"; StatusMsg: "启动联动桌宠…"; Flags: nowait; Tasks: startpet

[UninstallRun]
Filename: "{app}\register_host.exe"; Parameters: """{app}\yierbubu_ime.dll"" --unregister"; RunOnceId: "UnregIme"; Flags: waituntilterminated
Filename: "powershell.exe"; Parameters: "-NoProfile -ExecutionPolicy Bypass -File ""{app}\finish_uninstall.ps1"""; RunOnceId: "UnregTip"; Flags: waituntilterminated runhidden

[Code]
function InitializeSetup(): Boolean;
begin
  Result := True;
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssPostInstall then
  begin
    // Extra safety: ensure companion link file exists even if PS was blocked.
    // (finish_install.ps1 is the primary path.)
  end;
end;
