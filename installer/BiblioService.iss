; Збірка:  ISCC /DMyAppVersion=2.0.1 installer\BiblioService.iss
; Перед цим зберіть відповідний випуск (див. CMakeLists.txt).
#ifndef MyAppVersion
  #define MyAppVersion "2.0.1"
#endif
#define MyAppName    "ІС «БібліоСервіс»"
#define MyAppExeSrc  "BiblioService_" + StringChange(MyAppVersion, ".", "_") + ".exe"

[Setup]
AppId={{8F6A2C1E-3B4D-4E5F-9A7B-1C2D3E4F5A6B}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher=[Автори]
DefaultDirName={autopf}\BiblioService
DefaultGroupName=БібліоСервіс
OutputBaseFilename=BiblioService_Setup_{#MyAppVersion}
Compression=lzma2
SolidCompression=yes
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
WizardStyle=modern

[Languages]
Name: "ukrainian"; MessagesFile: "compiler:Languages\Ukrainian.isl"

[Tasks]
Name: "desktopicon"; Description: "Створити ярлик на робочому столі"

[Files]
Source: "..\build\Release\{#MyAppExeSrc}"; DestName: "BiblioService.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\sql\schema_v8.sql";       DestDir: "{app}\sql"
Source: "..\sql\seed_demo_data.sql";  DestDir: "{app}\sql"
Source: "..\sql\server_extras.sql";   DestDir: "{app}\sql"

[Icons]
Name: "{group}\{#MyAppName}";        Filename: "{app}\BiblioService.exe"
Name: "{autodesktop}\{#MyAppName}";  Filename: "{app}\BiblioService.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\BiblioService.exe"; Description: "Запустити програму"; Flags: nowait postinstall skipifsilent
