# Builds the solution and, with -Test, runs the unit tests.
#
#   pwsh scripts/build.ps1                          Release build, version 0.0.0
#   pwsh scripts/build.ps1 -Version 1.2.3 -Test     what the release workflow runs
#   pwsh scripts/build.ps1 -Configuration Debug -Sanitize -Test
#                                                   tests under AddressSanitizer
param(
    [string]$Version = '0.0.0',
    [ValidateSet('Debug', 'Release')] [string]$Configuration = 'Release',
    [switch]$Sanitize,
    [switch]$Test
)

$ErrorActionPreference = 'Stop'

$root = Split-Path $PSScriptRoot
$VISUAL_STUDIO_2022 = '17'

function Find-VisualStudio {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $path = & $vswhere -latest -requires Microsoft.Component.MSBuild -property installationPath

    if (-not $path) {
        throw 'Visual Studio with MSBuild not found.'
    }

    return [pscustomobject]@{
        Path    = $path
        Major   = (& $vswhere -latest -property installationVersion).Split('.')[0]
        MSBuild = Join-Path $path 'MSBuild\Current\Bin\MSBuild.exe'
    }
}

# The projects use v145 (Visual Studio 2026); on Visual Studio 2022 they build with v143.
function Get-Toolset([string]$major) {
    if ($major -eq $VISUAL_STUDIO_2022) {
        return 'v143'
    }

    return 'v145'
}

# ASan needs its runtime DLL next to the executable or on PATH.
function Add-SanitizerRuntime([string]$visualStudioPath) {
    $runtime = Get-ChildItem (Join-Path $visualStudioPath 'VC\Tools\MSVC') -Directory |
        Sort-Object Name -Descending | Select-Object -First 1
    $env:PATH = (Join-Path $runtime.FullName 'bin\Hostx64\x64') + ';' + $env:PATH
}

$visualStudio = Find-VisualStudio
$arguments = @(
    (Join-Path $root 'Captura.sln'), '-restore', '-m', '-nologo', '-v:m',
    "-p:Configuration=$Configuration", '-p:Platform=x64', "-p:AppVersion=$Version",
    "-p:PlatformToolset=$(Get-Toolset $visualStudio.Major)"
)

if ($Sanitize) {
    $arguments += '-p:Sanitize=true'
}

& $visualStudio.MSBuild @arguments

if ($LASTEXITCODE -ne 0) {
    throw "Build failed ($LASTEXITCODE)"
}

if (-not $Test) {
    return
}

if ($Sanitize) {
    Add-SanitizerRuntime $visualStudio.Path
}

& (Join-Path $root "bin\x64\$Configuration\CapturaTests.exe")

if ($LASTEXITCODE -ne 0) {
    throw "Tests failed ($LASTEXITCODE)"
}
