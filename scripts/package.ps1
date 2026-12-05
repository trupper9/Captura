# Packs the tested build into dist/: the executable, a zip with the executable and the README, and a file
# with the SHA-256 of each one. File names have no version, so the README can link to
# releases/latest/download/<name> and the link never changes.
param(
    [string]$BuildFolder = 'bin/x64/Release',
    [string]$OutputFolder = 'dist'
)

$ErrorActionPreference = 'Stop'

$executable = Join-Path $BuildFolder 'Captura.exe'

if (-not (Test-Path $executable)) {
    throw "Build not found: $executable"
}

New-Item -ItemType Directory -Force -Path $OutputFolder | Out-Null
Copy-Item $executable (Join-Path $OutputFolder 'Captura.exe') -Force

$zipPath = Join-Path $OutputFolder 'Captura-win-x64.zip'
Compress-Archive -Path $executable, 'README.md' -DestinationPath $zipPath -Force

$checksums = Get-ChildItem $OutputFolder -File | Where-Object { $_.Name -ne 'SHA256SUMS.txt' } | ForEach-Object {
    $hash = (Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
    "$hash  $($_.Name)"
}

# LF line endings, so `sha256sum -c SHA256SUMS.txt` also works outside Windows.
$checksumPath = Join-Path (Resolve-Path $OutputFolder) 'SHA256SUMS.txt'
[System.IO.File]::WriteAllText($checksumPath, (($checksums -join "`n") + "`n"))
Get-ChildItem $OutputFolder | Format-Table Name, Length
