; Установочний скрипт Inno Setup для ІС «БібліоСервіс» (реліз v2.0.1)
#define MyAppName "ІС «БібліоСервіс»"
#define MyAppVersion "2.0.1"
#define MyAppExeName "BiblioService_v2_0_1.exe"

[Setup]
AppId={{9D4E1A2B-7C3F-4851-A612-5B8E2F419033}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} v{#MyAppVersion}
DefaultDirName={autopf}\BiblioService
DefaultGroupName={#MyAppName}
OutputDir=Output_Installer
OutputBaseFilename=BiblioService_Setup_v{#MyAppVersion}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesInstallIn64BitMode=x64compatible

[Languages]
Name: "ukrainian"; MessagesFile: "compiler:Languages\Ukrainian.isl"

[Tasks]
Name: "desktopicon"; Description: "Створити ярлик на Робочому столі"; Flags: unchecked
Name: "sqlfiles"; Description: "Встановити SQL-схему MySQL (schema.sql)"

[Files]
Source: "..\versions\v2_0_1\BiblioService_v2_0_1.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\versions\v2_0_1\version.h"; DestDir: "{app}\include"; Flags: ignoreversion
Source: "..\versions\v2_0_1\mysql_gateway.hpp"; DestDir: "{app}\include"; Flags: ignoreversion
Source: "..\versions\v2_0_1\schema.sql"; DestDir: "{app}\sql"; Tasks: sqlfiles; Flags: ignoreversion

[Icons]
Name: "{group}\{#MyAppName} v{#MyAppVersion}"; Filename: "{app}\{#MyAppExeName}"
Name: "{group}\Видалити {#MyAppName}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName} v{#MyAppVersion}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "Запустити ІС «БібліоСервіс» v{#MyAppVersion}"; Flags: nowait postskip rununchecked
