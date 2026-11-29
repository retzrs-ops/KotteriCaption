; こってりキャプション（OBS プラグイン）のインストーラ
; 組み立ては build-installer.ps1 を使う（ISCC で本スクリプトを読む）

#define MyAppName "こってりキャプション（OBS プラグイン）"
#define MyAppVersion "1.0.0"
#define MyAppPublisher "Retzn"
#define MyPluginDir "kotteri-caption"

[Setup]
AppId={{894B2BBC-279B-4CEE-AD52-69B09E1499A9}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppVerName={#MyAppName} {#MyAppVersion}
UninstallDisplayName={#MyAppName}
; 管理者権限は使わない。C:\ProgramData は Users がフォルダを作れる
PrivilegesRequired=lowest
DefaultDirName={commonappdata}\obs-studio\plugins\{#MyPluginDir}
DisableDirPage=yes
DisableProgramGroupPage=yes
Uninstallable=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\..\dist
OutputBaseFilename=KotteriCaption-OBS-Setup-{#MyAppVersion}
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern

[Languages]
Name: "japanese"; MessagesFile: "compiler:Languages\Japanese.isl"

[Messages]
japanese.FinishedLabel=こってりキャプション（OBS プラグイン）を入れました。%nOBS を開き直すと、ソースの＋から『こってりキャプション』を出せます。

[Files]
; プラグイン本体（OBS は {commonappdata}\obs-studio\plugins\<名前>\bin\64bit\ を読む）
Source: "..\build_x64\RelWithDebInfo\kotteri-caption.dll"; DestDir: "{app}\bin\64bit"; Flags: ignoreversion
; 同梱の表示データ（locale・fonts・OFL ライセンス）
Source: "..\data\*"; DestDir: "{app}\data"; Flags: ignoreversion recursesubdirs createallsubdirs

[Code]
// obs64.exe が動いていれば True
function IsObsRunning(): Boolean;
var
  ResultCode: Integer;
begin
  Result := False;
  if Exec(ExpandConstant('{cmd}'), '/C tasklist /FI "IMAGENAME eq obs64.exe" /NH | find /I "obs64.exe" >nul', '', SW_HIDE, ewWaitUntilTerminated, ResultCode) then
    Result := (ResultCode = 0);
end;

// 入れる前に OBS が閉じているか確かめる。静かな入れ方（/VERYSILENT）の時は出さずに進む
function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := '';
  if WizardSilent() then
    Exit;
  while IsObsRunning() do
  begin
    if MsgBox('OBS が起動しています。OBS を閉じてから続けてください。' + #13#10 +
              'OBS を閉じたら「再試行」を押してください。', mbError, MB_RETRYCANCEL) = IDCANCEL then
    begin
      Result := 'OBS を閉じてから、もう一度インストールしてください。';
      Exit;
    end;
  end;
end;
