; Devil-DJ installer (P8-06) - Inno Setup 6.
;
; Per-user: no administrator rights, installed to %LOCALAPPDATA%\Programs\Devil-DJ, Start menu entry (and a
; desktop one if asked), .ddjbeat (Beat Maker projects) opens in Devil-DJ. The uninstaller removes the program and
; asks whether to delete the library and settings too (no by default; a silent uninstall keeps them). The user's own
; files in Documents\Devil-DJ (beats, edits, renders, recordings) are never touched.
;
; Built by tools/build_installer.ps1 (Release build, notices, then ISCC). By hand:
;   ISCC.exe /DAppVersion=0.1.0 /DBuildDir=..\build\windows-x64 installer\DevilDJ.iss

#ifndef AppVersion
  #define AppVersion "0.1.0"
#endif
; P8-11: Windows' file version must be numbers only ("1.0.0-rc.1" -> "1.0.0").
#ifndef NumericVersion
  #define NumericVersion AppVersion
#endif
#ifndef BuildDir
  #define BuildDir "..\build\windows-x64"
#endif
#define AppExe "Devil-DJ.exe"
#define BinDir BuildDir + "\src\app\DevilDJ_artefacts\Release"

[Setup]
AppId={{D1DBB092-1C1B-4BAF-B6B5-2A6E0783E014}
AppName=Devil-DJ
AppVersion={#AppVersion}
AppVerName=Devil-DJ {#AppVersion}
AppPublisher=Devil-DJ
VersionInfoVersion={#NumericVersion}
VersionInfoProductName=Devil-DJ
DefaultDirName={localappdata}\Programs\Devil-DJ
DefaultGroupName=Devil-DJ
DisableProgramGroupPage=yes
DisableDirPage=auto
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763
ChangesAssociations=yes
CloseApplications=yes
RestartApplications=no
SetupIconFile=..\devil_dj.ico
UninstallDisplayIcon={app}\{#AppExe}
UninstallDisplayName=Devil-DJ
WizardStyle=modern
Compression=lzma2/max
SolidCompression=yes
OutputDir={#BuildDir}\installer
OutputBaseFilename=Devil-DJ-{#AppVersion}-setup

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "korean"; MessagesFile: "compiler:Languages\Korean.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "{#BinDir}\{#AppExe}"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#BinDir}\onnxruntime.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#BinDir}\onnxruntime_providers_shared.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#BinDir}\DirectML.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#BuildDir}\installer\THIRD_PARTY_NOTICES.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#BuildDir}\installer\user-guide\*"; DestDir: "{app}\user-guide"; Flags: ignoreversion recursesubdirs

[Icons]
Name: "{autoprograms}\Devil-DJ"; Filename: "{app}\{#AppExe}"
Name: "{autodesktop}\Devil-DJ"; Filename: "{app}\{#AppExe}"; Tasks: desktopicon
Name: "{autoprograms}\Devil-DJ user guide"; Filename: "{app}\user-guide\index.html"

[Registry]
; .ddjbeat -> Devil-DJ (per user: HKCU\Software\Classes; removed by the uninstaller).
Root: HKA; Subkey: "Software\Classes\.ddjbeat"; ValueType: string; ValueName: ""; ValueData: "DevilDJ.BeatProject"; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKA; Subkey: "Software\Classes\.ddjbeat\OpenWithProgids"; ValueType: string; ValueName: "DevilDJ.BeatProject"; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKA; Subkey: "Software\Classes\DevilDJ.BeatProject"; ValueType: string; ValueName: ""; ValueData: "Devil-DJ Beat Maker project"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\DevilDJ.BeatProject\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\{#AppExe},0"
Root: HKA; Subkey: "Software\Classes\DevilDJ.BeatProject\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#AppExe}"" ""%1"""
Root: HKA; Subkey: "Software\Classes\Applications\{#AppExe}"; Flags: uninsdeletekeyifempty
Root: HKA; Subkey: "Software\Classes\Applications\{#AppExe}\SupportedTypes"; ValueType: string; ValueName: ".ddjbeat"; ValueData: ""; Flags: uninsdeletekey

[Run]
Filename: "{app}\{#AppExe}"; Description: "{cm:LaunchProgram,Devil-DJ}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
; Nothing of the user's by default - see [Code].

[Code]
var
  DeleteUserData: Boolean;

function InitializeUninstall(): Boolean;
begin
  DeleteUserData := False;
  if not UninstallSilent then
    DeleteUserData := MsgBox('Also delete your Devil-DJ library and settings?' + #13#10 + #13#10 +
      'This removes the track library (cues, grids, playlists, history), the settings and the logs ' +
      '(' + ExpandConstant('{userappdata}\Devil-DJ') + ' and ' + ExpandConstant('{localappdata}\Devil-DJ') + ').' + #13#10 +
      'Your music, and your beats, edits and recordings in Documents\Devil-DJ, are not touched.' + #13#10 + #13#10 +
      'Choose No to keep them for a later install.', mbConfirmation, MB_YESNO or MB_DEFBUTTON2) = IDYES;
  Result := True;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if (CurUninstallStep = usPostUninstall) and DeleteUserData then
  begin
    DelTree(ExpandConstant('{userappdata}\Devil-DJ'), True, True, True);
    DelTree(ExpandConstant('{localappdata}\Devil-DJ'), True, True, True);
  end;
end;
