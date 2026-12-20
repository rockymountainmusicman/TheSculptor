; Inno Setup script, built by the CI workflow (see .github/workflows/build.yml)
[Setup]
AppId={{7E1D3A52-5B1C-4C8E-9A57-2F0B6D4C91A3}
AppName=The Sculptor
AppVersion=0.2.0
AppPublisher=TheSculptor Audio
DefaultDirName={autopf}\The Sculptor
DisableProgramGroupPage=yes
SourceDir=..
OutputDir=installer\Output
OutputBaseFilename=TheSculptor-Setup
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin

[Types]
Name: "full"; Description: "Full installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 plugin"; Types: full custom; Flags: fixed
Name: "standalone"; Description: "Standalone application"; Types: full

[Files]
Source: "dist\VST3\The Sculptor.vst3\*"; DestDir: "{commoncf64}\VST3\The Sculptor.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion; Components: vst3
Source: "dist\Standalone\The Sculptor.exe"; DestDir: "{app}"; Flags: ignoreversion skipifsourcedoesntexist; Components: standalone

[Icons]
Name: "{autoprograms}\The Sculptor"; Filename: "{app}\The Sculptor.exe"; Components: standalone
