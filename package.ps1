$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$stage = Join-Path $root 'release\distribution\december-together-chromatic-calendar'
$archive = Join-Path $root 'release\december-together-chromatic-calendar.zip'

foreach ($folder in @($stage, (Join-Path $stage 'game'),
                       (Join-Path $stage 'release'), (Join-Path $stage 'screenshots'))) {
    New-Item -ItemType Directory -Path $folder -Force | Out-Null
}
foreach ($file in @('README.md', 'build.ps1', 'package.ps1')) {
    Copy-Item -LiteralPath (Join-Path $root $file) -Destination (Join-Path $stage $file) -Force
}
foreach ($file in @('main.c', 'art.c', 'art.h', 'music.c', 'music.h', 'make_assets.py',
                     'playtest.py', 'music_test.py', 'export_keepsake.py')) {
    Copy-Item -LiteralPath (Join-Path $root "game\$file") -Destination (Join-Path $stage "game\$file") -Force
}
Copy-Item -LiteralPath (Join-Path $root 'release\december-together-day1.gbc') -Destination (Join-Path $stage 'release\december-together-day1.gbc') -Force
Copy-Item -LiteralPath (Join-Path $root 'release\winter-jingle-preview.wav') -Destination (Join-Path $stage 'release\winter-jingle-preview.wav') -Force
foreach ($file in @('completed-house.png', 'label-editor.png', 'settings.png')) {
    Copy-Item -LiteralPath (Join-Path $root "screenshots\$file") -Destination (Join-Path $stage "screenshots\$file") -Force
}
Compress-Archive -Path $stage -DestinationPath $archive -Force
Write-Host $archive
