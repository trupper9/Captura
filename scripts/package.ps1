# Packs the tested build into dist/: a zip with the app folder (the executable needs the Windows App SDK
# files next to it) and a file with its SHA-256. The file name has no version, so the README can link to
# releases/latest/download/<name> and the link never changes.
param(
    [string]$BuildFolder = 'bin/x64/Release',
    [string]$OutputFolder = 'dist'
)

$ErrorActionPreference = 'Stop'

# Debug symbols, linker leftovers and the test program stay out of the package.
$EXCLUDED = @('*.pdb', '*.lib', '*.exp', '*.ilk', '*.iobj', '*.ipdb', '*.map', 'CapturaTests.exe')

$executable = Join-Path $BuildFolder 'Captura.exe'

if (-not (Test-Path $executable)) {
    throw "Build not found: $executable"
}

$staging = Join-Path $OutputFolder 'Captura'
Remove-Item $OutputFolder -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force -Path $staging | Out-Null
Copy-Item (Join-Path $BuildFolder '*') $staging -Recurse -Exclude $EXCLUDED
Copy-Item 'README.md' $staging

$zipPath = Join-Path $OutputFolder 'Captura-win-x64.zip'
Compress-Archive -Path $staging -DestinationPath $zipPath -Force
Remove-Item $staging -Recurse -Force

$hash = (Get-FileHash $zipPath -Algorithm SHA256).Hash.ToLowerInvariant()
# LF line endings, so `sha256sum -c SHA256SUMS.txt` also works outside Windows.
$checksumPath = Join-Path (Resolve-Path $OutputFolder) 'SHA256SUMS.txt'
[System.IO.File]::WriteAllText($checksumPath, "$hash  Captura-win-x64.zip`n")
Get-ChildItem $OutputFolder | Format-Table Name, Length
