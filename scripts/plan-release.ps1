# Decides the next version from the commits since the last tag (Conventional Commits) and writes the
# release notes. When no commit needs a release, the version output is empty.
#
#   feat              -> minor version     fix, perf, refactor -> patch version
#   type! or "BREAKING CHANGE" in the body  -> major version
#
# The first release of the project is 1.0.0.
param(
    [string]$NotesPath = 'release-notes.md'
)

$ErrorActionPreference = 'Stop'

$FIRST_VERSION = [version]'1.0.0'
$FIELD = [char]0x1f
$RECORD = [char]0x1e
$SUBJECT_PATTERN = '^(?<type>[a-z]+)(\([^)]*\))?(?<breaking>!)?:\s*(?<text>.+)$'

$BUMP_RANK = @{ none = 0; patch = 1; minor = 2; major = 3 }
$TYPE_BUMP = @{ feat = 'minor'; fix = 'patch'; perf = 'patch'; refactor = 'patch' }
$SECTIONS = @(
    @{ Types = @('feat'); Title = 'Novidades' },
    @{ Types = @('fix'); Title = 'Correções' },
    @{ Types = @('perf', 'refactor'); Title = 'Melhorias internas' }
)

function Get-LastTag {
    $tag = git describe --tags --abbrev=0 --match 'v[0-9]*' 2>$null

    if ($LASTEXITCODE -ne 0) {
        return $null
    }

    return $tag
}

function Get-Commits([string]$lastTag) {
    $range = 'HEAD'

    if ($lastTag) {
        $range = "$lastTag..HEAD"
    }

    $log = git log $range --no-merges --format="%s$FIELD%b$RECORD"

    if (-not $log) {
        return @()
    }

    return ($log -join "`n").Split($RECORD) | Where-Object { $_.Trim() } | ForEach-Object {
        $parts = $_.Trim().Split($FIELD)
        [pscustomobject]@{ Subject = $parts[0].Trim(); Body = ($parts[1..($parts.Length - 1)] -join '').Trim() }
    }
}

function Get-CommitBump($commit) {
    if ($commit.Subject -notmatch $SUBJECT_PATTERN) {
        return 'none'
    }

    if ($Matches.breaking -or $commit.Body -match 'BREAKING CHANGE') {
        return 'major'
    }

    $bump = $TYPE_BUMP[$Matches.type]

    if (-not $bump) {
        return 'none'
    }

    return $bump
}

function Get-HighestBump($commits) {
    $highest = 'none'

    foreach ($commit in $commits) {
        $bump = Get-CommitBump $commit

        if ($BUMP_RANK[$bump] -gt $BUMP_RANK[$highest]) {
            $highest = $bump
        }
    }

    return $highest
}

function Get-NextVersion([string]$lastTag, [string]$bump) {
    if (-not $lastTag) {
        return $FIRST_VERSION
    }

    $current = [version]$lastTag.TrimStart('v')

    switch ($bump) {
        'major' { return [version]::new($current.Major + 1, 0, 0) }
        'minor' { return [version]::new($current.Major, $current.Minor + 1, 0) }
        'patch' { return [version]::new($current.Major, $current.Minor, $current.Build + 1) }
    }

    return $current
}

function Get-SectionLines($commits, $section) {
    $lines = foreach ($commit in $commits) {
        if ($commit.Subject -notmatch $SUBJECT_PATTERN) {
            continue
        }

        if ($section.Types -notcontains $Matches.type) {
            continue
        }

        "- $($Matches.text)"
    }

    if (-not $lines) {
        return @()
    }

    return @("## $($section.Title)", '') + $lines + @('')
}

function Write-ReleaseNotes($commits, [string]$path) {
    $lines = foreach ($section in $SECTIONS) {
        Get-SectionLines $commits $section
    }

    Set-Content -Path $path -Value $lines -Encoding utf8
}

function Set-StepOutput([string]$name, [string]$value) {
    Write-Host "$name=$value"

    if (-not $env:GITHUB_OUTPUT) {
        return
    }

    "$name=$value" >> $env:GITHUB_OUTPUT
}

$lastTag = Get-LastTag
$commits = @(Get-Commits $lastTag)
$bump = Get-HighestBump $commits

if ($bump -eq 'none') {
    Write-Host "No release needed since $lastTag."
    Set-StepOutput 'version' ''
    exit 0
}

$version = Get-NextVersion $lastTag $bump
Write-ReleaseNotes $commits $NotesPath
Set-StepOutput 'version' $version.ToString(3)
