[Setup]
AppName=KEYS PIANO
AppVersion=1.0.0
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
OutputDir=dist
OutputBaseFilename=KEYS_PIANO_Setup
UninstallFilesDir={commonappdata}\KEYS PIANO
[Files]
Source: "build\KeysPiano_artefacts\Release\VST3\KEYS PIANO.vst3\*"; DestDir: "{commoncf64}\VST3\KEYS PIANO.vst3"; Flags: recursesubdirs ignoreversion
