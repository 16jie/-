<#
.SYNOPSIS
    Build the Windows installer for Choice Evangelion.

.DESCRIPTION
    Stages the already-built executables into dist\bin, then invokes the
    Inno Setup command-line compiler on installer\installer.iss.
    Requires a prior Release build and Inno Setup 6.4+.

    Example:
        powershell -ExecutionPolicy Bypass -File scripts\package.ps1
#>
[CmdletBinding()]
param(
    [ValidateSet('Release', 'Debug')]
    [string]$Configuration = 'Release',
    [string]$BuildDir = 'build',
    [string]$IsccPath = ''
)

$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
$installerScript = Join-Path $repoRoot 'installer\installer.iss'

function Find-Iscc {
    param([string]$ExplicitPath)

    if ($ExplicitPath -ne '') {
        if (Test-Path -LiteralPath $ExplicitPath) {
            return (Resolve-Path -LiteralPath $ExplicitPath).Path
        }
        throw "ISCC.exe not found at the path passed to -IsccPath: $ExplicitPath"
    }

    $command = Get-Command 'iscc.exe' -ErrorAction SilentlyContinue
    if ($null -ne $command) {
        return $command.Source
    }

    $candidates = @()
    foreach ($base in @(${env:ProgramFiles(x86)}, $env:ProgramFiles)) {
        if ([string]::IsNullOrEmpty($base)) { continue }
        $candidates += Get-ChildItem -Path $base -Directory -Filter 'Inno Setup*' -ErrorAction SilentlyContinue
    }
    foreach ($dir in ($candidates | Sort-Object Name -Descending)) {
        $candidate = Join-Path $dir.FullName 'ISCC.exe'
        if (Test-Path -LiteralPath $candidate) {
            return $candidate
        }
    }

    throw 'ISCC.exe was not found. Install Inno Setup 6.4 or later, or pass -IsccPath "C:\Program Files (x86)\Inno Setup 6\ISCC.exe".'
}

function Get-ProjectVersion {
    $cmakeText = Get-Content -LiteralPath (Join-Path $repoRoot 'CMakeLists.txt') -Raw
    $match = [regex]::Match($cmakeText, 'project\s*\(\s*ChoiceEvangelion\s+VERSION\s+([0-9]+(?:\.[0-9]+)+)', [System.Text.RegularExpressions.RegexOptions]::IgnoreCase)
    if (-not $match.Success) {
        throw 'Could not read the project version from CMakeLists.txt.'
    }
    return $match.Groups[1].Value
}

function ConvertTo-NumericVersion {
    param([string]$Version)

    $parts = $Version.Split('.')
    while ($parts.Count -lt 3) { $parts += '0' }
    if ($parts.Count -gt 4) { $parts = $parts[0..3] }
    while ($parts.Count -lt 4) { $parts += '0' }
    return ($parts -join '.')
}

function Reset-IntegrityLevelToMedium {
    param([string]$Path)

    # Windows may attach a Low Mandatory Level label to files copied or created
    # by sandboxing/sync tools. An installer with that label runs at low
    # integrity and cannot create its required folder under %TEMP%.
    $icacls = Get-Command -Name 'icacls.exe' -ErrorAction SilentlyContinue
    if ($null -eq $icacls) {
        return
    }

    $previousErrorAction = $ErrorActionPreference
    $previousLastExitCode = $global:LASTEXITCODE
    try {
        # Native stderr from icacls must not abort packaging with ErrorActionPreference=Stop.
        $ErrorActionPreference = 'Continue'
        & $icacls.Source $Path /setintegritylevel M 2>&1 | Out-Null
        $exitCode = $global:LASTEXITCODE
    } finally {
        $ErrorActionPreference = $previousErrorAction
        # A failed label reset is only a warning; do not leave a failing
        # $LASTEXITCODE behind for callers of this packaging script.
        $global:LASTEXITCODE = $previousLastExitCode
    }

    if ($exitCode -ne 0) {
        Write-Warning ("Could not reset the integrity level of {0}. If the installer reports it cannot create a temp folder, run: icacls `"{0}`" /setintegritylevel M" -f $Path)
    }
}

$iscc = Find-Iscc -ExplicitPath $IsccPath
$version = Get-ProjectVersion
$numericVersion = ConvertTo-NumericVersion -Version $version

$binDir = Join-Path $repoRoot "$BuildDir\bin"
$distDir = Join-Path $repoRoot 'dist'
$distBinDir = Join-Path $distDir 'bin'

foreach ($name in @('ChoiceEvangelion.exe', 'cev.exe')) {
    $source = Join-Path $binDir $name
    if (-not (Test-Path -LiteralPath $source)) {
        throw "Build output not found: $source. Run a $Configuration build first."
    }
}

New-Item -ItemType Directory -Force -Path $distBinDir | Out-Null
Copy-Item -LiteralPath (Join-Path $binDir 'ChoiceEvangelion.exe') -Destination (Join-Path $distBinDir 'ChoiceEvangelion.exe') -Force
Copy-Item -LiteralPath (Join-Path $binDir 'cev.exe') -Destination (Join-Path $distBinDir 'cev.exe') -Force
Reset-IntegrityLevelToMedium -Path (Join-Path $distBinDir 'ChoiceEvangelion.exe')
Reset-IntegrityLevelToMedium -Path (Join-Path $distBinDir 'cev.exe')

Write-Host "Project version : v$version"
Write-Host "Inno Setup     : $iscc"
Write-Host "Building installer..."

& $iscc "/DMyAppVersion=$version" "/DMyAppVersionNumeric=$numericVersion" $installerScript
if ($LASTEXITCODE -ne 0) {
    throw "ISCC.exe failed with exit code $LASTEXITCODE."
}

$output = Join-Path $distDir "ChoiceEvangelion-v$version-Setup.exe"
if (-not (Test-Path -LiteralPath $output)) {
    throw "Installer was not created: $output"
}

Reset-IntegrityLevelToMedium -Path $output

$size = (Get-Item -LiteralPath $output).Length
Write-Host ("Installer created: {0} ({1:N0} bytes)" -f $output, $size)
