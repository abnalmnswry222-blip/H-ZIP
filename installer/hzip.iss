; H-ZIP Inno Setup Installer Script — AlHamza Apps
#define MyAppName "H-ZIP"
#define MyAppVersion "1.0.0"
#define MyAppPublisher "AlHamza Apps (تطبيقات الحمزه)"
#define MyAppExeName "H-ZIP.exe"

[Setup]
AppId={{8F3B5D9E-4B12-4F99-A8C1-77D90A1047E2}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\H-ZIP
DefaultGroupName={#MyAppName}
AllowNoIcons=yes
OutputDir=..\dist
OutputBaseFilename=H-ZIP-Setup-x64
SetupIconFile=..\assets\hzip.ico
UninstallDisplayIcon={app}\{#MyAppExeName}
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=lowest

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"
Name: "contextmenu"; Description: "Enable H-ZIP Windows Right-Click Context Menu"; GroupDescription: "Windows Integration"
Name: "fileassoc"; Description: "Associate archive formats (.7z, .zip, .rar, .zst, ...) with H-ZIP"; GroupDescription: "Windows Integration"

[Files]
Source: "..\dist\portable\H-ZIP.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\dist\portable\7z.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\assets\hzip.svg"; DestDir: "{app}\assets"; Flags: ignoreversion
Source: "..\assets\hzip.ico"; DestDir: "{app}\assets"; Flags: ignoreversion
Source: "..\assets\hzip-archive.ico"; DestDir: "{app}\assets"; Flags: ignoreversion

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Registry]
; Optional Right-Click Context Menu (HKCU)
Root: HKCU; Subkey: "Software\Classes\*\shell\HZIP"; ValueType: string; ValueName: "MUIVerb"; ValueData: "H-ZIP"; Tasks: contextmenu; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\*\shell\HZIP"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\H-ZIP.exe"",0"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\*\shell\HZIP"; ValueType: string; ValueName: "ExtendedSubCommandsKey"; ValueData: "HZIP.ContextMenu"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\Directory\shell\HZIP"; ValueType: string; ValueName: "MUIVerb"; ValueData: "H-ZIP"; Tasks: contextmenu; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\Directory\shell\HZIP"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\H-ZIP.exe"",0"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\Directory\shell\HZIP"; ValueType: string; ValueName: "ExtendedSubCommandsKey"; ValueData: "HZIP.DirMenu"; Tasks: contextmenu

Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\01ExtractHere"; ValueType: string; ValueName: "MUIVerb"; ValueData: "H-ZIP -> Extract Here"; Tasks: contextmenu; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\01ExtractHere\command"; ValueType: string; ValueData: """{app}\H-ZIP.exe"" --extract-here ""%1"""; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\02ExtractFolder"; ValueType: string; ValueName: "MUIVerb"; ValueData: "H-ZIP -> Extract to Separate Folder"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\02ExtractFolder\command"; ValueType: string; ValueData: """{app}\H-ZIP.exe"" --extract-folder ""%1"""; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\03AddArchive"; ValueType: string; ValueName: "MUIVerb"; ValueData: "H-ZIP -> Add to Archive..."; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\03AddArchive\command"; ValueType: string; ValueData: """{app}\H-ZIP.exe"" --gui-add ""%1"""; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\04Quick7z"; ValueType: string; ValueName: "MUIVerb"; ValueData: "H-ZIP -> Quick Compress to .7z"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\04Quick7z\command"; ValueType: string; ValueData: """{app}\H-ZIP.exe"" --quick-7z ""%1"""; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\05QuickZip"; ValueType: string; ValueName: "MUIVerb"; ValueData: "H-ZIP -> Quick Compress to .zip"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\05QuickZip\command"; ValueType: string; ValueData: """{app}\H-ZIP.exe"" --quick-zip ""%1"""; Tasks: contextmenu

Root: HKCU; Subkey: "Software\Classes\HZIP.DirMenu\shell\01AddArchive"; ValueType: string; ValueName: "MUIVerb"; ValueData: "H-ZIP -> Add to Archive..."; Tasks: contextmenu; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\HZIP.DirMenu\shell\01AddArchive\command"; ValueType: string; ValueData: """{app}\H-ZIP.exe"" --gui-add ""%1"""; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.DirMenu\shell\02Quick7z"; ValueType: string; ValueName: "MUIVerb"; ValueData: "H-ZIP -> Quick Compress to .7z"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.DirMenu\shell\02Quick7z\command"; ValueType: string; ValueData: """{app}\H-ZIP.exe"" --quick-7z ""%1"""; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.DirMenu\shell\03QuickZip"; ValueType: string; ValueName: "MUIVerb"; ValueData: "H-ZIP -> Quick Compress to .zip"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.DirMenu\shell\03QuickZip\command"; ValueType: string; ValueData: """{app}\H-ZIP.exe"" --quick-zip ""%1"""; Tasks: contextmenu

; Optional File Associations
Root: HKCU; Subkey: "Software\Classes\HZIP.Archive"; ValueType: string; ValueData: "H-ZIP Archive"; Tasks: fileassoc; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\HZIP.Archive\DefaultIcon"; ValueType: string; ValueData: """{app}\H-ZIP.exe"",1"; Tasks: fileassoc
Root: HKCU; Subkey: "Software\Classes\HZIP.Archive\shell\open\command"; ValueType: string; ValueData: """{app}\H-ZIP.exe"" ""%1"""; Tasks: fileassoc
Root: HKCU; Subkey: "Software\Classes\.7z"; ValueType: string; ValueData: "HZIP.Archive"; Tasks: fileassoc
Root: HKCU; Subkey: "Software\Classes\.zip"; ValueType: string; ValueData: "HZIP.Archive"; Tasks: fileassoc
Root: HKCU; Subkey: "Software\Classes\.rar"; ValueType: string; ValueData: "HZIP.Archive"; Tasks: fileassoc
Root: HKCU; Subkey: "Software\Classes\.zst"; ValueType: string; ValueData: "HZIP.Archive"; Tasks: fileassoc
Root: HKCU; Subkey: "Software\Classes\.tar"; ValueType: string; ValueData: "HZIP.Archive"; Tasks: fileassoc
Root: HKCU; Subkey: "Software\Classes\.gz"; ValueType: string; ValueData: "HZIP.Archive"; Tasks: fileassoc
Root: HKCU; Subkey: "Software\Classes\.bz2"; ValueType: string; ValueData: "HZIP.Archive"; Tasks: fileassoc
Root: HKCU; Subkey: "Software\Classes\.xz"; ValueType: string; ValueData: "HZIP.Archive"; Tasks: fileassoc
Root: HKCU; Subkey: "Software\Classes\.wim"; ValueType: string; ValueData: "HZIP.Archive"; Tasks: fileassoc

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#StringChange(MyAppName, '&', '&&')}}"; Flags: nowait postinstall skipifsilent
