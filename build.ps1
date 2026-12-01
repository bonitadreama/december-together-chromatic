param([switch]$RegenerateArt)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$gbdkRoot = if ($env:GBDK_HOME) { $env:GBDK_HOME } else { Join-Path $env:LOCALAPPDATA 'modretro-chromatic\toolchain\.local\gbdk' }
$compiler = Join-Path $gbdkRoot 'bin\lcc.exe'
if (-not (Test-Path -LiteralPath $compiler)) {
    $compiler = (Get-Command lcc.exe -ErrorAction SilentlyContinue).Source
}
if (-not (Test-Path -LiteralPath $compiler)) { throw "GBDK compiler not found. Set GBDK_HOME to your GBDK installation." }
New-Item -ItemType Directory -Path (Join-Path $projectRoot 'release') -Force | Out-Null
$gameSource = Get-Content -LiteralPath (Join-Path $projectRoot 'game\main.c') -Raw
foreach ($match in [regex]::Matches($gameSource, '"([A-Z0-9 :<>?!]+)"')) {
    $screenText = $match.Groups[1].Value
    if ($screenText.Length -gt 20) {
        throw "Game text exceeds the 20-column screen: $screenText"
    }
}
if ($RegenerateArt) {
    & python (Join-Path $projectRoot 'game\make_assets.py')
    if ($LASTEXITCODE -ne 0) { throw 'Asset generation failed.' }
}
Push-Location -LiteralPath $projectRoot
try {
    & $compiler '-Wm-yC' '-Wm-yt0x1B' '-Wm-ya1' '-Wm-ynDECTOGETHER' '-o' 'release\december-together-day1.gbc' 'game\main.c' 'game\art.c' 'game\music.c'
} finally { Pop-Location }
if ($LASTEXITCODE -ne 0) { throw 'ROM build failed.' }
Write-Host (Join-Path $projectRoot 'release\december-together-day1.gbc')
