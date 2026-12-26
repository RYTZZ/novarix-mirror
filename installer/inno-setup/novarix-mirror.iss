[Setup]
AppId={{8F6C3B4D-2E9A-4D7B-9C1A-5B3E8D2A1F01}
AppName=NOVARIX Mirror
AppVersion=1.0.0
AppPublisher=NOVARIX Technologies, Inc.
DefaultDirName={autopf}\NOVARIX\Mirror
DefaultGroupName=NOVARIX Mirror
OutputDir=..\..\artifacts\release
OutputBaseFilename=NOVARIX.Mirror.Setup
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=lowest
UninstallDisplayIcon={app}\NOVARIX.Mirror.exe
LicenseFile=..\..\LICENSE

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "..\..\artifacts\app\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\NOVARIX Mirror"; Filename: "{app}\NOVARIX.Mirror.exe"
Name: "{autodesktop}\NOVARIX Mirror"; Filename: "{app}\NOVARIX.Mirror.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\NOVARIX.Mirror.exe"; Description: "{cm:LaunchProgram,NOVARIX Mirror}"; Flags: nowait postinstall skipifsilent
