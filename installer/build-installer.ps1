# こってりキャプション（OBS プラグイン）のインストーラを組み立てる
# 1. プラグイン dll と同梱データの有無を確かめる（無ければ cmake で作る）
# 2. ISCC で kotteri-caption.iss から Setup exe を作る
# 出力: <KotteriCounter>\dist\KotteriCaption-OBS-Setup-1.0.0.exe

$ErrorActionPreference = 'Stop'

$pluginDir = Split-Path -Parent $PSScriptRoot
$root      = Split-Path -Parent $pluginDir
$buildDir  = Join-Path $pluginDir 'build_x64'
$dll       = Join-Path $buildDir 'RelWithDebInfo\kotteri-caption.dll'
$dataDir   = Join-Path $pluginDir 'data'
$iss       = Join-Path $PSScriptRoot 'kotteri-caption.iss'
$setupExe  = Join-Path $root 'dist\KotteriCaption-OBS-Setup-1.0.0.exe'

# 既定は Inno Setup の per-user 既定の場所（管理者権限なしで入る）。違う場所なら環境変数 ISCC で指定する
$iscc = if ($env:ISCC) { $env:ISCC } else { Join-Path $env:LOCALAPPDATA 'Programs\Inno Setup 6\ISCC.exe' }
if (-not (Test-Path $iscc)) {
    throw "ISCC.exe が見つかりません: $iscc"
}

# 1. 組み立て済みの確認。無ければ cmake で作り直す
$fonts = @('DelaGothicOne-Regular.ttf', 'DotGothic16-Regular.ttf', 'MPLUSRounded1c-Black.ttf',
           'MochiyPopOne-Regular.ttf', 'RampartOne-Regular.ttf', 'ReggaeOne-Regular.ttf', 'TrainOne-Regular.ttf')
$needBuild = $true  # 直した後に古い dll を詰めないよう、毎回組み立てる
if ($needBuild) {
    Write-Host 'dll か data が無いので cmake でビルドします'
    & cmake --build $buildDir --config RelWithDebInfo
    if ($LASTEXITCODE -ne 0) { throw "cmake --build が失敗しました（終了コード $LASTEXITCODE）" }
}
if (-not (Test-Path $dll)) { throw "dll が見つかりません: $dll" }
foreach ($f in $fonts) {
    if (-not (Test-Path (Join-Path $dataDir "fonts\$f"))) { throw "フォントがありません: $f" }
}
if (-not (Test-Path (Join-Path $dataDir 'fonts\mplusrounded1c-OFL.txt'))) { throw 'OFL ライセンスがありません' }

# 2. ISCC で組み立てる
New-Item -ItemType Directory -Force -Path (Split-Path -Parent $setupExe) | Out-Null
& $iscc $iss
if ($LASTEXITCODE -ne 0) { throw "ISCC が失敗しました（終了コード $LASTEXITCODE）" }

if (-not (Test-Path $setupExe)) { throw "出力が見つかりません: $setupExe" }
$size = (Get-Item $setupExe).Length
Write-Host ("作成: {0}（{1:N2} MB）" -f $setupExe, ($size / 1MB))
