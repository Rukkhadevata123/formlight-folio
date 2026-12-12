#requires -Version 7.3
param(
    [ValidateSet('release-win', 'release-linux')]
    [string] $Preset = $(if ($IsWindows) { 'release-win' } else { 'release-linux' }),
    [string] $Version,
    [string] $Python,
    [ValidateRange('Positive')]
    [int] $Parallel = 4
)

$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true

if ($IsWindows -and $env:VSCMD_ARG_TGT_ARCH -ne 'x64') {
    # Keep the selected tools ahead of the versions bundled with Visual Studio.
    $bins = Get-Command clang-cl.exe, cmake.exe, ninja.exe | ForEach-Object { Split-Path $_.Source }
    $vswhere = "${env:ProgramFiles(x86)}/Microsoft Visual Studio/Installer/vswhere.exe"
    $vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (!$vs) { throw 'Visual Studio x64 C++ tools not found' }
    Import-Module "$vs/Common7/Tools/Microsoft.VisualStudio.DevShell.dll"
    Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
    $env:PATH = ($bins + $env:PATH) -join ';'
}

$options = @('-DBUILD_TESTING=ON', '-DCMAKE_REQUIRE_FIND_PACKAGE_Python3=ON')
if ($Version) { $options += "-DFOLIO_VERSION=$Version" }
if ($Python) { $options += "-DPython3_EXECUTABLE=$((Resolve-Path -LiteralPath $Python).Path)" }

Push-Location (Join-Path $PSScriptRoot '../..')
try {
    cmake --preset $Preset @options
    cmake --build --preset $Preset --parallel $Parallel
    ctest --preset $Preset --parallel $Parallel --no-tests=error
} finally {
    Pop-Location
}
