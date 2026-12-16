#ifndef Version
#define Version "0.1.0"
#endif
#define Name "Grand Studio C5"
#define Site "https://github.com/qwqowoy/Grand-Studio-C5"
#define Lib "SalamanderGrandPianoV3_48khz24bit"
#define Assets GetEnv("GRAND_STUDIO_C5_DIR")
#ifdef QA
#define Common "{app}\QA-Common"
#define Data "{app}\QA-Data"
#define Desktop "{app}\QA-Desktop"
#define Menu "{app}\QA-Start\Grand Studio"
#else
#define Common "{commoncf64}"
#define Data "{commonappdata}"
#define Desktop "{commondesktop}"
#define Menu "{commonprograms}\Grand Studio"
#endif
#define Samples Data + "\Grand Studio\Grand Studio C5\Samples"
[Setup]
#ifdef QA
AppId=GrandStudioC5-Local-QA-010
PrivilegesRequired=lowest
OutputBaseFilename=Test-C5
#else
AppId={{F24E5162-D8E6-46B2-A3F7-B3689761CB25}
PrivilegesRequired=admin
OutputBaseFilename=GrandStudioC5-v{#Version}-Windows-x64-Setup
#endif
AppName={#Name}
AppVersion={#Version}
AppVerName={#Name} v{#Version} Developer Preview
VersionInfoVersion={#Version}.0
VersionInfoDescription={#Name} Developer Preview
AppPublisherURL={#Site}
DefaultDirName={autopf}\Grand Studio\Grand Studio C5
DisableDirPage=no
DisableWelcomePage=no
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
WizardStyle=modern
SetupIconFile=..\assets\Grand.ico
UninstallDisplayIcon={app}\Grand.ico
LicenseFile=..\build\stage\LICENSE
Compression=lzma2/fast
SolidCompression=no
OutputDir=..\build\out
CloseApplications=yes
RestartApplications=no
[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "zh"; MessagesFile: "ChineseTraditional.isl"
[Messages]
en.SelectDirDesc=Choose a program folder. Shared samples also require 1.96 GB on the system drive.
zh.SelectDirDesc=選擇程式目錄。共用採樣另需系統碟 1.96 GB 空間。
[CustomMessages]
en.AllParts=Complete
zh.AllParts=完整安裝
en.ChooseParts=Custom
zh.ChooseParts=自訂
en.App=Standalone
zh.App=獨立程式
en.Sample=Shared stereo piano samples (required, 1.96 GB)
zh.Sample=共用立體聲鋼琴採樣（必要，1.96 GB）
en.Factory=Factory sounds (built in)
zh.Factory=原廠音色（內建）
en.Guide=User guide
zh.Guide=使用手冊
en.Home=Project on GitHub
zh.Home=前往 GitHub 專案
en.Choose=Choose Standalone or VST3.
zh.Choose=請選擇獨立程式或 VST3。
[Types]
Name: full; Description: "{cm:AllParts}"
Name: custom; Description: "{cm:ChooseParts}"; Flags: iscustom
[Components]
Name: app; Description: "{cm:App}"; Types: full
Name: plugin; Description: "VST3"; Types: full
Name: samples; Description: "{cm:Sample}"; Types: full custom; Flags: fixed
Name: factory; Description: "{cm:Factory}"; Types: full custom; Flags: fixed
Name: docs; Description: "{cm:Guide}"; Types: full
[Tasks]
Name: desktopicon; Description: "{cm:CreateDesktopIcon}"; Components: app
[Files]
Source: "..\build\dist\C5Live_artefacts\Release\Grand Studio C5.exe"; DestDir: "{app}"; Components: app; Flags: ignoreversion
Source: "..\assets\Grand.ico"; DestDir: "{app}"; DestName: "Grand.ico"; Flags: ignoreversion
Source: "..\build\dist\C5_artefacts\Release\VST3\Grand Studio C5.vst3\*"; DestDir: "{#Common}\VST3\Grand Studio C5.vst3"; Components: plugin; Flags: recursesubdirs ignoreversion
Source: "..\build\stage\*"; DestDir: "{app}"; Excludes: "\docs\*"; Flags: recursesubdirs ignoreversion
Source: "..\build\stage\docs\*"; DestDir: "{app}\docs"; Components: docs; Flags: recursesubdirs ignoreversion
Source: "..\regions.txt"; DestDir: "{#Samples}"; Flags: ignoreversion
Source: "{#Assets}\{#Lib}\README"; DestDir: "{#Samples}\{#Lib}"; Flags: ignoreversion
Source: "{#Assets}\{#Lib}\SalamanderGrandPianoV3.sfz"; DestDir: "{#Samples}\{#Lib}"; Flags: ignoreversion
#include "..\build\waves.iss"
[Icons]
Name: "{#Menu}\{#Name}"; Filename: "{app}\{#Name}.exe"; WorkingDir: "{app}"; Components: app
Name: "{#Desktop}\{#Name}"; Filename: "{app}\{#Name}.exe"; WorkingDir: "{app}"; Tasks: desktopicon; Components: app
Name: "{#Menu}\Grand Studio C5 - Guide"; Filename: "{app}\docs\{code:Guide}"; Components: docs
Name: "{#Menu}\Uninstall Grand Studio C5"; Filename: "{uninstallexe}"
[Run]
Filename: "{app}\{#Name}.exe"; WorkingDir: "{app}"; Components: app; Flags: postinstall nowait skipifsilent
Filename: "{app}\docs\{code:Guide}"; Description: "{cm:Guide}"; Components: docs; Flags: shellexec postinstall nowait skipifsilent unchecked
Filename: "{#Site}"; Description: "{cm:Home}"; Flags: shellexec postinstall nowait skipifsilent unchecked
[Code]
function NeedWave(Name, Digest: String): Boolean;
var Path: String;
begin
  Path := ExpandConstant('{#Samples}\{#Lib}\48khz24bit\') + Name;
  Result := True;
  if FileExists(Path) then
    Result := CompareText(GetSHA256OfFile(Path), Digest) <> 0;
end;

function Guide(Param: String): String;
begin
  if ActiveLanguage = 'zh' then Result := 'QUICK_START.zh-TW.html' else Result := 'QUICK_START.en.html';
end;
function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  if not WizardIsComponentSelected('app or plugin') then Result := CustomMessage('Choose');
end;
