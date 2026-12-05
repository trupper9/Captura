# Builds the installer (Setup.exe) and the update packages with Velopack, from the tested build.
#
#   pwsh scripts/pack.ps1 -Version 1.2.0                 packs into artifacts/releases
#   pwsh scripts/pack.ps1 -Version 1.2.0 -NotesPath release-notes.md -Upload
#                                                        also publishes the GitHub release v1.2.0
#                                                        (needs GITHUB_TOKEN)
#
# With -Upload the previous release is downloaded first, so vpk can build the delta package (a small
# update with only what changed). A SHA256SUMS.txt for the Setup and the portable zip goes with it.
param(
    [Parameter(Mandatory)] [string]$Version,
    [string]$BuildFolder = 'bin/x64/Release',
    [string]$NotesPath = '',
    [switch]$Upload
)

$ErrorActionPreference = 'Stop'

# The app installs to %LocalAppData%\CapturaApp; the settings stay in %APPDATA%\Captura.
$PACK_ID = 'CapturaApp'
$REPOSITORY_URL = 'https://github.com/trupper9/Captura'
# Debug symbols, linker leftovers and the test program stay out of the package.
$EXCLUDED = @('*.pdb', '*.lib', '*.exp', '*.ilk', '*.iobj', '*.ipdb', '*.map', 'CapturaTests.exe')

$root = Split-Path $PSScriptRoot
$publishFolder = Join-Path $root 'artifacts\publish'
$releasesFolder = Join-Path $root 'artifacts\releases'

function Find-Vpk {
    $command = Get-Command vpk -ErrorAction SilentlyContinue

    if ($command) {
        return $command.Source
    }

    $local = Join-Path $env:USERPROFILE '.dotnet\tools\vpk.exe'

    if (Test-Path $local) {
        return $local
    }

    throw 'vpk not found: dotnet tool install -g vpk --version 1.2.161'
}

function New-PublishFolder {
    if (-not (Test-Path (Join-Path $BuildFolder 'Captura.exe'))) {
        throw "Build not found in $BuildFolder"
    }

    Remove-Item $publishFolder -Recurse -Force -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force $publishFolder | Out-Null
    Copy-Item (Join-Path $BuildFolder '*') $publishFolder -Recurse -Exclude $EXCLUDED
}

function Get-ReleaseNotes {
    if ($NotesPath -and (Test-Path $NotesPath)) {
        return (Resolve-Path $NotesPath).Path
    }

    $generated = Join-Path $root 'artifacts\notes.md'
    "Captura $Version" | Set-Content $generated -Encoding utf8

    return $generated
}

# The first Velopack release has nothing to compare against; vpk then only builds the full package.
function Get-PreviousRelease([string]$vpk) {
    & $vpk download github --repoUrl $REPOSITORY_URL --token $env:GITHUB_TOKEN --outputDir $releasesFolder

    if ($LASTEXITCODE -ne 0) {
        Write-Host 'No previous Velopack release: this one has no delta package.'
    }
}

function Invoke-Pack([string]$vpk) {
    New-Item -ItemType Directory -Force $releasesFolder | Out-Null
    & $vpk pack --packId $PACK_ID --packVersion $Version --packDir $publishFolder --mainExe 'Captura.exe' `
        --packTitle 'Captura' --packAuthors 'trupper9' --icon (Join-Path $root 'src\App\Captura.ico') `
        --releaseNotes (Get-ReleaseNotes) --outputDir $releasesFolder

    if ($LASTEXITCODE -ne 0) {
        throw "vpk pack failed ($LASTEXITCODE)"
    }
}

# LF line endings, so `sha256sum -c SHA256SUMS.txt` also works outside Windows.
function Write-Checksums {
    $files = @("$PACK_ID-win-Setup.exe", "$PACK_ID-win-Portable.zip")
    $lines = foreach ($name in $files) {
        $hash = (Get-FileHash (Join-Path $releasesFolder $name) -Algorithm SHA256).Hash.ToLowerInvariant()
        "$hash  $name"
    }

    $path = Join-Path $releasesFolder 'SHA256SUMS.txt'
    [System.IO.File]::WriteAllText($path, (($lines -join "`n") + "`n"))

    return $path
}

function Publish-Release([string]$vpk, [string]$checksums) {
    & $vpk upload github --repoUrl $REPOSITORY_URL --token $env:GITHUB_TOKEN --outputDir $releasesFolder `
        --publish --tag "v$Version" --releaseName "Captura $Version"

    if ($LASTEXITCODE -ne 0) {
        throw "vpk upload failed ($LASTEXITCODE)"
    }

    $env:GH_TOKEN = $env:GITHUB_TOKEN
    gh release upload "v$Version" $checksums --repo 'trupper9/Captura' --clobber

    if ($LASTEXITCODE -ne 0) {
        throw "Uploading SHA256SUMS.txt failed ($LASTEXITCODE)"
    }
}

$vpk = Find-Vpk
New-PublishFolder

if ($Upload -and -not $env:GITHUB_TOKEN) {
    throw 'GITHUB_TOKEN is not set.'
}

if ($Upload) {
    Get-PreviousRelease $vpk
}

Invoke-Pack $vpk
$checksums = Write-Checksums

if (-not $Upload) {
    Write-Host "Packages in $releasesFolder"
    return
}

Publish-Release $vpk $checksums
