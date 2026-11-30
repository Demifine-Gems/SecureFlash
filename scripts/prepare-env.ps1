# Prepare an x64 MSVC environment and configure the native CMake build.
# Run this in the PowerShell session that will build the project.
[CmdletBinding()]
param(
    [string]$InstallationPath
)

$ErrorActionPreference = 'Stop'

if (-not $InstallationPath)
{
    $vswhere = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) `
        'Microsoft Visual Studio\Installer\vswhere.exe'

    if (-not (Test-Path -LiteralPath $vswhere -PathType Leaf))
    {
        throw 'vswhere.exe not found. Install MSVC Build Tools or provide -InstallationPath.'
    }

    $InstallationPath = & $vswhere -latest -products '*' `
        -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
        -property installationPath

    if ($LASTEXITCODE -ne 0 -or -not $InstallationPath)
    {
        throw 'No MSVC x64/x86 toolchain found. Install Desktop development with C++.'
    }
}

$devShell = Join-Path $InstallationPath 'Common7\Tools\Launch-VsDevShell.ps1'
if (-not (Test-Path -LiteralPath $devShell -PathType Leaf))
{
    throw "Developer PowerShell script not found: $devShell"
}

# The Microsoft script sets PATH, INCLUDE, LIB and SDK variables in this process.
& $devShell -Arch amd64 -HostArch amd64 -SkipAutomaticLocation

$compiler = Get-Command cl.exe -CommandType Application -ErrorAction Stop
if (-not $env:INCLUDE -or -not $env:LIB)
{
    throw 'MSVC environment incomplete. Check the C++ workload and Windows SDK.'
}

# Select MSVC explicitly for the first CMake configuration of a build directory.
$env:CC = 'cl.exe'
$env:CXX = 'cl.exe'

Write-Host "MSVC environment ready (x64): $($compiler.Source)"
foreach ($tool in @('cmake.exe', 'ctest.exe', 'ninja.exe'))
{
    if (-not (Get-Command $tool -CommandType Application -ErrorAction SilentlyContinue))
    {
        throw "Required tool not found: $tool"
    }
}

# Configure from the repository root without changing the caller's location.
Push-Location -LiteralPath (Join-Path $PSScriptRoot '..')
try
{
    & cmake --preset default
    if ($LASTEXITCODE -ne 0)
    {
        throw "CMake configuration failed (exit code $LASTEXITCODE)."
    }
}
finally
{
    Pop-Location
}

Write-Host 'Environment ready. Run cmake --build --preset debug or release.'
