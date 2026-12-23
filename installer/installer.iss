; 选择困难症患者福音战士 - Inno Setup 安装脚本
; 需要 Inno Setup 6.4 或更高版本（在 6.4.3 上验证）。
; 版本号由 CMakeLists.txt 中的 project(VERSION ...) 同步而来；打包脚本会自动传入 /DMyAppVersion=...。

#define MyAppName "选择困难症患者福音战士"
#ifndef MyAppVersion
  #define MyAppVersion "0.1"
#endif
#ifndef MyAppVersionNumeric
  #define MyAppVersionNumeric "0.1.0.0"
#endif
#define MyAppPublisher "Choice Evangelion contributors"
#define MyAppExeName "ChoiceEvangelion.exe"
#define MyAppCliName "cev.exe"
#define MyAppId "{{9DC2F19B-9B07-462E-9D50-E0A04922C9AD}"

[Setup]
AppId={#MyAppId}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} v{#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppCopyright=Copyright (C) 2026 {#MyAppPublisher}
VersionInfoVersion={#MyAppVersionNumeric}
VersionInfoProductVersion={#MyAppVersionNumeric}
VersionInfoDescription={#MyAppName} 安装程序
VersionInfoProductName={#MyAppName}
VersionInfoCompany={#MyAppPublisher}
DefaultDirName={localappdata}\Programs\ChoiceEvangelion
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
OutputDir=..\dist
OutputBaseFilename=ChoiceEvangelion-v{#MyAppVersion}-Setup
SetupIconFile=..\assets\app.ico
UninstallDisplayIcon={app}\{#MyAppExeName}
UninstallDisplayName={#MyAppName} v{#MyAppVersion}
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
ShowLanguageDialog=no
ChangesEnvironment=yes
CloseApplications=yes
RestartApplications=no

[Languages]
Name: "chinesesimplified"; MessagesFile: "ChineseSimplified.isl"

[Tasks]
Name: "desktopicon"; Description: "创建桌面快捷方式"; GroupDescription: "附加图标："
Name: "addtopath"; Description: "将 cev 命令加入 PATH（重新打开终端后可直接使用）"; GroupDescription: "终端命令："

[Files]
Source: "..\dist\bin\{#MyAppExeName}"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\dist\bin\{#MyAppCliName}"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\CHANGELOG.md"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; WorkingDir: "{app}"; Comment: "打开 {#MyAppName}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; WorkingDir: "{app}"; Tasks: desktopicon; Comment: "打开 {#MyAppName}"

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "启动 {#MyAppName}"; Flags: nowait postinstall skipifsilent

[Code]
const
  EnvironmentKey = 'Environment';

function NormalizePathEntry(const Value: string): string;
var
  Text: string;
begin
  Text := Trim(Value);
  if (Length(Text) >= 2) and (Text[1] = '"') and (Text[Length(Text)] = '"') then
    Text := Copy(Text, 2, Length(Text) - 2);
  while (Length(Text) > 3) and (Text[Length(Text)] = '\') do
    Delete(Text, Length(Text), 1);
  Result := Text;
end;

function IsDirInPath(const PathValue, Dir: string): Boolean;
begin
  Result := Pos(';' + Uppercase(Dir) + ';', ';' + Uppercase(PathValue) + ';') > 0;
end;

procedure AddToUserPath();
var
  PathValue: string;
  Dir: string;
begin
  Dir := NormalizePathEntry(ExpandConstant('{app}'));
  if not RegQueryStringValue(HKCU, EnvironmentKey, 'Path', PathValue) then
    PathValue := '';

  // 去掉用户原有 PATH 首尾多余的分号，避免追加后出现 ";;"。
  while (Length(PathValue) > 0) and (PathValue[Length(PathValue)] = ';') do
    Delete(PathValue, Length(PathValue), 1);
  while (Length(PathValue) > 0) and (PathValue[1] = ';') do
    Delete(PathValue, 1, 1);

  if IsDirInPath(PathValue, Dir) then
    Exit;
  if PathValue <> '' then
    PathValue := PathValue + ';';
  PathValue := PathValue + Dir;
  RegWriteExpandStringValue(HKCU, EnvironmentKey, 'Path', PathValue);
end;

procedure RemoveFromUserPath();
var
  PathValue: string;
  Remaining: string;
  Dir: string;
  Part: string;
  Position: Integer;
  Removed: Boolean;
begin
  if not RegQueryStringValue(HKCU, EnvironmentKey, 'Path', PathValue) then
    Exit;

  Dir := NormalizePathEntry(ExpandConstant('{app}'));
  Remaining := '';
  Removed := False;

  while PathValue <> '' do
  begin
    Position := Pos(';', PathValue);
    if Position = 0 then
    begin
      Part := PathValue;
      PathValue := '';
    end
    else
    begin
      Part := Copy(PathValue, 1, Position - 1);
      Delete(PathValue, 1, Position);
    end;

    if CompareText(NormalizePathEntry(Part), Dir) = 0 then
      Removed := True
    else if Part <> '' then
    begin
      if Remaining <> '' then
        Remaining := Remaining + ';';
      Remaining := Remaining + Part;
    end;
  end;

  if Removed then
    RegWriteExpandStringValue(HKCU, EnvironmentKey, 'Path', Remaining);
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssPostInstall then
  begin
    if WizardIsTaskSelected('addtopath') then
      AddToUserPath();
  end;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if CurUninstallStep = usUninstall then
    RemoveFromUserPath();
end;
