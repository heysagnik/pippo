#ifndef Version
  #define Version "0.0.0"
#endif

[Setup]
AppId={{6F1C9B7A-4E2D-4C58-9A53-1D8E7B20C4F6}
AppName=pippo
AppVersion={#Version}
AppVerName=pippo
AppPublisher=heysagnik
AppPublisherURL=https://github.com/heysagnik/pippo
AppMutex=Local\PippoVoiceTyping
DefaultDirName={localappdata}\Programs\pippo
DisableDirPage=yes
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
SetupIconFile=..\assets\pippo.ico
UninstallDisplayIcon={app}\pippo.exe
WizardStyle=modern
Compression=lzma2
SolidCompression=yes
OutputBaseFilename=pippo-setup

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; Flags: unchecked

[Files]
Source: "..\pippo.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\THIRD_PARTY_NOTICES.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\assets\fonts\Inter-LICENSE.txt"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\pippo"; Filename: "{app}\pippo.exe"
Name: "{autodesktop}\pippo"; Filename: "{app}\pippo.exe"; Tasks: desktopicon

[Registry]
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueName: "pippo"; ValueType: none; Flags: dontcreatekey uninsdeletevalue

[Run]
Filename: "{app}\pippo.exe"; Description: "{cm:LaunchProgram,pippo}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
Type: files; Name: "{app}\*.old"
