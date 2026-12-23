; OH SKY 1B — Windows 安装包脚本（Inno Setup 6）
; BuildDir 指向 staging（内含 PACE 专属 Wrap 签名的 AAX + Authenticode 签名的 VST3）
; 编译：ISCC.exe /DBuildDir=... installer\OH-SKY-1B-Setup.iss

#define MyAppName "OH SKY 1B"
#define MyAppVersion "1.0.1"
#define MyAppPublisher "OH AUDIO"

#ifndef BuildDir
  #define BuildDir "E:\2026-12-22-13-32-33\OH-SKY-1B-Source\SKY-1B-1.0.1\stage_installer"
#endif

[Setup]
AppId={{B2C3D4E5-6F71-4A82-9C03-0B6A1B000001}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
OutputDir=E:\2026-12-22-13-32-33
OutputBaseFilename=OH-SKY-1B-{#MyAppVersion}-Setup
SetupIconFile=E:\2026-12-22-13-32-33\OH-SKY-1B-Source\SKY-1B-1.0.1\default_plugin.ico
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=admin
ArchitecturesInstallIn64BitMode=x64compatible
UninstallDisplayIcon={app}\default_plugin.ico

[Languages]
Name: "chinesesimplified"; MessagesFile: "compiler:Languages\ChineseSimplified.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Types]
Name: "custom"; Description: "{cm:TypeCustom}"; Flags: iscustom

[Components]
Name: "vst3"; Description: "{cm:CompVST3}"; Types: custom
#if FileExists(BuildDir + "\AAX\OH SKY 1B.aaxplugin\Contents\x64\OH SKY 1B.aaxplugin")
Name: "aax"; Description: "{cm:CompAAX}"; Types: custom
#endif

[Files]
Source: "{#BuildDir}\VST3\OH SKY 1B.vst3\*"; DestDir: "{commoncf}\VST3\OH SKY 1B.vst3"; \
    Components: vst3; Flags: recursesubdirs createallsubdirs ignoreversion uninsrestartdelete
#if FileExists(BuildDir + "\AAX\OH SKY 1B.aaxplugin\Contents\x64\OH SKY 1B.aaxplugin")
Source: "{#BuildDir}\AAX\OH SKY 1B.aaxplugin\*"; \
    DestDir: "{commoncf}\Avid\Audio\Plug-Ins\OH SKY 1B.aaxplugin"; \
    Components: aax; Flags: recursesubdirs createallsubdirs ignoreversion uninsrestartdelete
#endif
Source: "E:\2026-12-22-13-32-33\OH-SKY-1B-Source\SKY-1B-1.0.1\default_plugin.ico"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\{cm:UninstallProgram,{#MyAppName}}"; Filename: "{uninstallexe}"

[CustomMessages]
TypeCustom=选择安装组件
CompVST3=VST3 插件（Cubase / FL Studio / Ableton Live / Studio One 等）
CompAAX=AAX 插件（Pro Tools，已 PACE 签名）
chinesesimplified.TypeCustom=选择安装组件
chinesesimplified.CompVST3=VST3 插件（Cubase / FL Studio / Ableton Live / Studio One 等）
chinesesimplified.CompAAX=AAX 插件（Pro Tools，已 PACE 签名）
english.TypeCustom=Choose components to install
english.CompVST3=VST3 plug-in (Cubase / FL Studio / Ableton Live / Studio One, etc.)
english.CompAAX=AAX plug-in (Pro Tools, PACE signed)
