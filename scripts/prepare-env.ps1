# Prepare x64 MSVC, install OpenSSL with vcpkg and configure the native build.
# Run once per checkout and machine. CMake user presets retain the build environment.
[CmdletBinding()]
param(
    [string]$InstallationPath,
    [string]$VcpkgRoot
)

$ErrorActionPreference = 'Stop'

# Choose a writable, reusable installation before the VS shell changes the environment.
if (-not $VcpkgRoot)
{
    if ($env:VCPKG_ROOT)
    {
        $VcpkgRoot = $env:VCPKG_ROOT
    }
    elseif (Test-Path -LiteralPath 'C:\vcpkg\bootstrap-vcpkg.bat' -PathType Leaf)
    {
        $VcpkgRoot = 'C:\vcpkg'
    }
    else
    {
        $VcpkgRoot = Join-Path $env:LOCALAPPDATA 'SecureFlash\vcpkg'
    }
}
$VcpkgRoot = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($VcpkgRoot)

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
foreach ($tool in @('git.exe', 'cmake.exe', 'ctest.exe', 'ninja.exe'))
{
    if (-not (Get-Command $tool -CommandType Application -ErrorAction SilentlyContinue))
    {
        throw "Required tool not found: $tool"
    }
}

# Save only compiler/SDK variables, not the caller's full environment (which
# may contain credentials). Keep build-tool paths ahead of each new shell's PATH.
$buildEnvironment = [ordered]@{ CC = 'cl.exe'; CXX = 'cl.exe' }
foreach ($name in @('INCLUDE', 'LIB', 'LIBPATH', 'VSINSTALLDIR', 'VCINSTALLDIR',
        'VCToolsInstallDir', 'VCToolsVersion', 'WindowsSdkDir', 'WindowsSDKVersion',
        'WindowsSDKLibVersion', 'WindowsSdkBinPath', 'WindowsSdkVerBinPath',
        'UniversalCRTSdkDir', 'UCRTVersion', 'VSCMD_ARG_HOST_ARCH', 'VSCMD_ARG_TGT_ARCH'))
{
    $value = [Environment]::GetEnvironmentVariable($name, 'Process')
    if ($value) { $buildEnvironment[$name] = $value }
}
$toolDirectories = @(
    foreach ($tool in @('cl.exe', 'git.exe', 'cmake.exe', 'ctest.exe', 'ninja.exe'))
    {
        Split-Path -Parent (Get-Command $tool -CommandType Application -ErrorAction Stop).Source
    }
    foreach ($directory in ($env:PATH -split ';'))
    {
        foreach ($root in @($InstallationPath, $env:WindowsSdkDir, $env:UniversalCRTSdkDir))
        {
            if ($root -and $directory.StartsWith($root.TrimEnd('\') + '\',
                    [StringComparison]::OrdinalIgnoreCase))
            {
                $directory
                break
            }
        }
    }
)
$buildEnvironment['PATH'] = (($toolDirectories | Select-Object -Unique) -join ';') + ';$penv{PATH}'

# Install the dependency only in a local vcpkg tree. Do not update the tree
# automatically or use machine-wide integration.
$bootstrap = Join-Path $VcpkgRoot 'bootstrap-vcpkg.bat'
$vcpkg = Join-Path $VcpkgRoot 'vcpkg.exe'
$toolchain = Join-Path $VcpkgRoot 'scripts\buildsystems\vcpkg.cmake'
if (-not (Test-Path -LiteralPath $toolchain -PathType Leaf))
{
    if (Test-Path -LiteralPath $VcpkgRoot)
    {
        if (@(Get-ChildItem -LiteralPath $VcpkgRoot -Force).Count -gt 0)
        {
            throw "Not a complete vcpkg checkout: $VcpkgRoot. Use -VcpkgRoot with a valid or empty directory."
        }
    }
    else
    {
        New-Item -ItemType Directory -Path (Split-Path -Parent $VcpkgRoot) -Force | Out-Null
    }

    Write-Host "Cloning vcpkg into $VcpkgRoot"
    & git clone https://github.com/microsoft/vcpkg.git $VcpkgRoot
    if ($LASTEXITCODE -ne 0)
    {
        throw "vcpkg clone failed (exit code $LASTEXITCODE)."
    }
}

if (-not (Test-Path -LiteralPath $vcpkg -PathType Leaf))
{
    if (-not (Test-Path -LiteralPath $bootstrap -PathType Leaf))
    {
        throw "vcpkg bootstrap script not found: $bootstrap"
    }
    Write-Host 'Bootstrapping vcpkg'
    Push-Location -LiteralPath $VcpkgRoot
    try
    {
        & $bootstrap -disableMetrics
        if ($LASTEXITCODE -ne 0)
        {
            throw "vcpkg bootstrap failed (exit code $LASTEXITCODE)."
        }
    }
    finally
    {
        Pop-Location
    }
}
if (-not (Test-Path -LiteralPath $vcpkg -PathType Leaf) -or
    -not (Test-Path -LiteralPath $toolchain -PathType Leaf))
{
    throw "vcpkg installation is incomplete: $VcpkgRoot"
}

$env:VCPKG_ROOT = $VcpkgRoot
$env:CMAKE_TOOLCHAIN_FILE = $toolchain
$triplet = 'x64-windows'

# Classic mode is shared between native Debug and Release. Installing an
# already installed package is a no-op; no upgrade is requested.
Write-Host "Ensuring OpenSSL is installed ($triplet)"
Push-Location -LiteralPath $VcpkgRoot
try
{
    & $vcpkg install "openssl:$triplet" --classic
    if ($LASTEXITCODE -ne 0)
    {
        throw "OpenSSL installation failed (exit code $LASTEXITCODE)."
    }
}
finally
{
    Pop-Location
}

# Configure from the repository root without changing the caller's location.
Push-Location -LiteralPath (Join-Path $PSScriptRoot '..')
try
{
    # CMake automatically reads this ignored, machine-specific file. Build and
    # test presets inherit the configure environment, even in a fresh terminal.
    $userPresetsPath = Join-Path (Get-Location).Path 'CMakeUserPresets.json'
    $vendorKey = 'secureflash.dev/prepare-env/1.0'
    $userPresets = if (Test-Path -LiteralPath $userPresetsPath -PathType Leaf)
    {
        Get-Content -LiteralPath $userPresetsPath -Raw | ConvertFrom-Json
    }
    else
    {
        [pscustomobject]@{ version = 3 }
    }
    if ($userPresets.version -lt 3) { $userPresets.version = 3 }
    $managed = $userPresets.vendor -and $userPresets.vendor.$vendorKey
    $generatedPresets = @{
        configurePresets = @(
            [ordered]@{
                name = 'windows'; displayName = 'Windows MSVC (local setup)'
                inherits = 'default'
                environment = $buildEnvironment
                cacheVariables = [ordered]@{
                    CMAKE_TOOLCHAIN_FILE = $toolchain
                    VCPKG_TARGET_TRIPLET = $triplet
                    VCPKG_APPLOCAL_DEPS = 'ON'
                }
            }
        )
        buildPresets = @(
            @{ name = 'windows-debug'; inherits = 'debug'; configurePreset = 'windows' }
            @{ name = 'windows-release'; inherits = 'release'; configurePreset = 'windows' }
        )
        testPresets = @(
            @{ name = 'windows-debug'; inherits = 'debug'; configurePreset = 'windows' }
            @{ name = 'windows-release'; inherits = 'release'; configurePreset = 'windows' }
        )
    }
    foreach ($section in @('configurePresets', 'buildPresets', 'testPresets'))
    {
        $names = @($generatedPresets[$section] | ForEach-Object { $_.name })
        $existing = @($userPresets.$section | Where-Object { $null -ne $_ })
        if (-not $managed -and ($existing | Where-Object { $_.name -in $names }))
        {
            throw "Local Windows presets already exist in $userPresetsPath. Rename those presets before running setup."
        }
        $presets = @($existing | Where-Object { $_.name -notin $names }) + $generatedPresets[$section]
        $userPresets | Add-Member -NotePropertyName $section -NotePropertyValue $presets -Force
    }
    if (-not $userPresets.vendor)
    {
        $userPresets | Add-Member -NotePropertyName vendor -NotePropertyValue ([pscustomobject]@{}) -Force
    }
    $userPresets.vendor | Add-Member -NotePropertyName $vendorKey -NotePropertyValue $true -Force
    $userPresets | ConvertTo-Json -Depth 30 | Set-Content -LiteralPath $userPresetsPath -Encoding UTF8

    # CMake must load the vcpkg toolchain at the first configuration.
    # Preserve the old directory, including any user data, if its settings differ.
    $nativeBuild = Join-Path (Get-Location).Path 'build\native'
    $cache = Join-Path $nativeBuild 'CMakeCache.txt'
    if (Test-Path -LiteralPath $cache -PathType Leaf)
    {
        $cachedToolchain = Select-String -LiteralPath $cache -Pattern '^CMAKE_TOOLCHAIN_FILE:[^=]*=(.*)$' |
            Select-Object -First 1
        $cachedTriplet = Select-String -LiteralPath $cache -Pattern '^VCPKG_TARGET_TRIPLET:[^=]*=(.*)$' |
            Select-Object -First 1
        $sameToolchain = $cachedToolchain -and
            (($cachedToolchain.Matches[0].Groups[1].Value -replace '\\', '/') -eq ($toolchain -replace '\\', '/'))
        $sameTriplet = $cachedTriplet -and ($cachedTriplet.Matches[0].Groups[1].Value -eq $triplet)

        if (-not $sameToolchain -or -not $sameTriplet)
        {
            $backupName = 'native-backup-' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' +
                ([Guid]::NewGuid().ToString('N').Substring(0, 8))
            Rename-Item -LiteralPath $nativeBuild -NewName $backupName
            Write-Host "Previous build preserved in build\$backupName"
        }
    }

    & cmake --preset windows
    if ($LASTEXITCODE -ne 0)
    {
        throw "CMake configuration failed (exit code $LASTEXITCODE)."
    }
}
finally
{
    Pop-Location
}

Write-Host 'Setup saved in CMakeUserPresets.json. New terminals and VS Code can build without running setup again.'
Write-Host 'Run cmake --build --preset windows-debug or windows-release.'
