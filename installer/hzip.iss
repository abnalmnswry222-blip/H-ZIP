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
Name: "contextmenu"; Description: "تفعيل قائمة كليك يمين العربية (H-ZIP Context Menu)"; GroupDescription: "Windows Integration"
Name: "fileassoc"; Description: "ربط صيغ الأرشيف (.7z, .zip, .rar, .zst, ...) بأيقونة H-ZIP"; GroupDescription: "Windows Integration"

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
; Arabic Unicode Right-Click Context Menu (HKCU)
Root: HKCU; Subkey: "Software\Classes\*\shell\HZIP"; ValueType: string; ValueName: "MUIVerb"; ValueData: "H-ZIP"; Tasks: contextmenu; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\*\shell\HZIP"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\H-ZIP.exe"",0"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\*\shell\HZIP"; ValueType: string; ValueName: "ExtendedSubCommandsKey"; ValueData: "HZIP.ContextMenu"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\Directory\shell\HZIP"; ValueType: string; ValueName: "MUIVerb"; ValueData: "H-ZIP"; Tasks: contextmenu; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\Directory\shell\HZIP"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\H-ZIP.exe"",0"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\Directory\shell\HZIP"; ValueType: string; ValueName: "ExtendedSubCommandsKey"; ValueData: "HZIP.DirMenu"; Tasks: contextmenu

Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\01ExtractHere"; ValueType: string; ValueName: "MUIVerb"; ValueData: "فك الضغط هنا (H-ZIP)"; Tasks: contextmenu; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\01ExtractHere"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\H-ZIP.exe"",0"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\01ExtractHere\command"; ValueType: string; ValueData: """{app}\H-ZIP.exe"" --extract-here ""%1"""; Tasks: contextmenu

Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\02ExtractFolder"; ValueType: string; ValueName: "MUIVerb"; ValueData: "فك الضغط إلى مجلد منفصل (H-ZIP)"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\02ExtractFolder"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\H-ZIP.exe"",0"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\02ExtractFolder\command"; ValueType: string; ValueData: """{app}\H-ZIP.exe"" --extract-folder ""%1"""; Tasks: contextmenu

Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\03AddArchive"; ValueType: string; ValueName: "MUIVerb"; ValueData: "إضافة إلى الأرشيف... (H-ZIP)"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\03AddArchive"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\H-ZIP.exe"",0"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\03AddArchive\command"; ValueType: string; ValueData: """{app}\H-ZIP.exe"" --gui-add ""%1"""; Tasks: contextmenu

Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\04Quick7z"; ValueType: string; ValueName: "MUIVerb"; ValueData: "ضغط سريع إلى .7z (H-ZIP)"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\04Quick7z"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\H-ZIP.exe"",0"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\04Quick7z\command"; ValueType: string; ValueData: """{app}\H-ZIP.exe"" --quick-7z ""%1"""; Tasks: contextmenu

Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\05QuickZip"; ValueType: string; ValueName: "MUIVerb"; ValueData: "ضغط سريع إلى .zip (H-ZIP)"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\05QuickZip"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\H-ZIP.exe"",0"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.ContextMenu\shell\05QuickZip\command"; ValueType: string; ValueData: """{app}\H-ZIP.exe"" --quick-zip ""%1"""; Tasks: contextmenu

Root: HKCU; Subkey: "Software\Classes\HZIP.DirMenu\shell\01AddArchive"; ValueType: string; ValueName: "MUIVerb"; ValueData: "إضافة إلى الأرشيف... (H-ZIP)"; Tasks: contextmenu; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\HZIP.DirMenu\shell\01AddArchive"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\H-ZIP.exe"",0"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.DirMenu\shell\01AddArchive\command"; ValueType: string; ValueData: """{app}\H-ZIP.exe"" --gui-add ""%1"""; Tasks: contextmenu

Root: HKCU; Subkey: "Software\Classes\HZIP.DirMenu\shell\02Quick7z"; ValueType: string; ValueName: "MUIVerb"; ValueData: "ضغط سريع إلى .7z (H-ZIP)"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.DirMenu\shell\02Quick7z"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\H-ZIP.exe"",0"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.DirMenu\shell\02Quick7z\command"; ValueType: string; ValueData: """{app}\H-ZIP.exe"" --quick-7z ""%1"""; Tasks: contextmenu

Root: HKCU; Subkey: "Software\Classes\HZIP.DirMenu\shell\03QuickZip"; ValueType: string; ValueName: "MUIVerb"; ValueData: "ضغط سريع إلى .zip (H-ZIP)"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.DirMenu\shell\03QuickZip"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\H-ZIP.exe"",0"; Tasks: contextmenu
Root: HKCU; Subkey: "Software\Classes\HZIP.DirMenu\shell\03QuickZip\command"; ValueType: string; ValueData: """{app}\H-ZIP.exe"" --quick-zip ""%1"""; Tasks: contextmenu

; Optional File Associations with Free-Floating Archive Icon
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
Root: HKCU; Subkey: "Software\Classes\.iso"; ValueType: string; ValueData: "HZIP.Archive"; Tasks: fileassoc
Root: HKCU; Subkey: "Software\Classes\.cab"; ValueType: string; ValueData: "HZIP.Archive"; Tasks: fileassoc
Root: HKCU; Subkey: "Software\Classes\.cpio"; ValueType: string; ValueData: "HZIP.Archive"; Tasks: fileassoc
Root: HKCU; Subkey: "Software\Classes\.lzma"; ValueType: string; ValueData: "HZIP.Archive"; Tasks: fileassoc

[Code]
procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssInstall then
  begin
    RegDeleteKeyIncludingSubkeys(HKCU, 'Software\Classes\*\shell\HZIP');
    RegDeleteKeyIncludingSubkeys(HKCU, 'Software\Classes\Directory\shell\HZIP');
    RegDeleteKeyIncludingSubkeys(HKCU, 'Software\Classes\HZIP.ContextMenu');
    RegDeleteKeyIncludingSubkeys(HKCU, 'Software\Classes\HZIP.DirMenu');
  end;
end;

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#StringChange(MyAppName, '&', '&&')}}"; Flags: nowait postinstall skipifsilent
