# SPDX-License-Identifier: Apache-2.0
# Read-only prerequisites report for Windows port development. No DAW launches,
# plug-ins, network access, configuration writes or native interface calls.
[CmdletBinding()]
param(
    [string[]]$InstallRoot = @(
        (Join-Path $env:ProgramFiles 'Steinberg'),
        (Join-Path $env:LOCALAPPDATA 'Programs\Steinberg')
    )
)
$ErrorActionPreference = 'Stop'
if ([Environment]::OSVersion.Platform -ne [PlatformID]::Win32NT) {
    throw 'Windows is required'
}
function CommandPresent([string]$Name) {
    return [bool](Get-Command $Name -CommandType Application -ErrorAction SilentlyContinue)
}
$repo = Split-Path -Parent $PSScriptRoot
$seen = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
$hosts = @(
    foreach ($root in $InstallRoot) {
        if (-not (Test-Path -LiteralPath $root -PathType Container)) { continue }
        $dirs = @((Get-Item -LiteralPath $root)) + @(Get-ChildItem -LiteralPath $root -Directory |
            Where-Object { $_.Name -match '^Cubase( |$|[0-9])' -and -not ($_.Attributes -band [IO.FileAttributes]::ReparsePoint) })
        foreach ($dir in $dirs) {
            foreach ($exe in Get-ChildItem -LiteralPath $dir.FullName -File -Filter 'Cubase*.exe') {
                if ($exe.Name -notmatch '^Cubase(?: ?[0-9]+)?\.exe$' -or -not $seen.Add($exe.FullName)) { continue }
                $version = $exe.VersionInfo
                [PSCustomObject]@{
                    major = $version.FileMajorPart
                    fileVersion = $version.FileVersion
                    productVersion = $version.ProductVersion
                    # Identity only. A binary version never proves interface support.
                    liveCompatibility = 'not_checked'
                }
            }
        }
    }
)
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = @()
if (Test-Path -LiteralPath $vswhere -PathType Leaf) {
    $vs = @(& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath)
}
$vsCmake = $false
foreach ($path in $vs) {
    if (Test-Path -LiteralPath (Join-Path $path 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe') -PathType Leaf) { $vsCmake = $true }
}
$msvc = (CommandPresent 'cl.exe') -or ($vs.Count -gt 0)
$cmake = (CommandPresent 'cmake.exe') -or $vsCmake
$sdk = Test-Path -LiteralPath (Join-Path $repo 'third_party\vst3sdk\pluginterfaces\base\funknown.h') -PathType Leaf
$report = [ordered]@{
    schemaVersion = 1
    osVersion = [Environment]::OSVersion.Version.ToString()
    architecture = $env:PROCESSOR_ARCHITECTURE
    installations = $hosts
    tools = [ordered]@{
        gitAvailable = CommandPresent 'git.exe'
        cmakeDetected = $cmake
        msvcX64Detected = $msvc
        ninjaOnPath = CommandPresent 'ninja.exe'
        sdkHeadersPresent = $sdk
    }
    buildPrerequisitesDetected = ($cmake -and $msvc -and $sdk)
    note = 'Detection is not a build or live compatibility test. No paths or project data are emitted.'
}
$report | ConvertTo-Json -Depth 5
