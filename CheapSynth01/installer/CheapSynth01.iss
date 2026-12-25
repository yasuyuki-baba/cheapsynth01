; SPDX-License-Identifier: GPL-3.0-or-later
[Setup]
AppId=io.github.yasuyuki-baba.CheapSynth01
AppName=CheapSynth01
AppPublisher=babab
AppPublisherURL=https://github.com/yasuyuki-baba/cheapsynth01
AppVersion={#ProductVersion}
VersionInfoVersion={#FileVersion}
DefaultDirName={autopf}\CheapSynth01
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64os
ArchitecturesInstallIn64BitMode=x64os
PrivilegesRequired=admin
OutputDir={#PackageDir}
OutputBaseFilename=CheapSynth01-windows-setup
LicenseFile={#PayloadDir}\LICENSE
WizardStyle=modern

[Types]
Name: "full"; Description: "Plug-ins"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "standalone"; Description: "Standalone application"; Types: custom
Name: "vst3"; Description: "VST3 plug-in"; Types: full custom
Name: "clap"; Description: "CLAP plug-in"; Types: full custom

[Files]
Source: "{#PayloadDir}\out\CheapSynth01.exe"; DestDir: "{app}"; Components: standalone; Flags: ignoreversion
Source: "{#PayloadDir}\out\CheapSynth01.vst3\*"; DestDir: "{commoncf}\VST3\CheapSynth01.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs
Source: "{#PayloadDir}\out\CheapSynth01.clap"; DestDir: "{commoncf}\CLAP"; Components: clap; Flags: ignoreversion
Source: "{#PayloadDir}\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PayloadDir}\THIRD_PARTY_NOTICES.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PayloadDir}\BUILD-INFO.json"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PayloadDir}\INSTALL.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PayloadDir}\notices\*"; DestDir: "{app}\notices"; Flags: ignoreversion recursesubdirs

[Icons]
Name: "{commonprograms}\CheapSynth01"; Filename: "{app}\CheapSynth01.exe"; Components: standalone
