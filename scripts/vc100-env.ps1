# Set up a Visual C++ 2010 SP1 x86 build environment in the current PowerShell session.
#
# Expects the toolchain either installed (VS100COMNTOOLS set by the VS2010 installer)
# or copied into the repository:
#   tools/vc100/        contents of "Microsoft Visual Studio 10.0\VC" (bin, include, lib, atlmfc)
#   tools/vc100/ide/    mspdb100.dll, mspdbcore.dll, mspdbsrv.exe, msobj100.dll (Common7\IDE)
#   tools/sdk/v7.1/     Windows SDK 7.1 (or v7.0A from VS2010; Bin, Include, Lib)
#   tools/sdk/dxsdk/    DirectX SDK June 2010 (Include, Lib\x86)
# Usage: . scripts/vc100-env.ps1    (dot-source so the variables persist)

$root = Split-Path -Parent $PSScriptRoot
$vc = Join-Path $root 'tools/vc100'
$ide = Join-Path $vc 'ide'
if (-not (Test-Path (Join-Path $vc 'bin/cl.exe')) -and $env:VS100COMNTOOLS) {
    $vsRoot = Resolve-Path (Join-Path $env:VS100COMNTOOLS '..\..')
    $vc = Join-Path $vsRoot 'VC'
    $ide = Join-Path $vsRoot 'Common7\IDE'
}
$sdk = Join-Path $root 'tools/sdk/v7.1'
if (-not (Test-Path $sdk)) { $sdk = Join-Path $root 'tools/sdk/v7.0A' }
if (-not (Test-Path $sdk)) { $sdk = "${env:ProgramFiles(x86)}\Microsoft SDKs\Windows\v7.0A" }
$dx = Join-Path $root 'tools/sdk/dxsdk'
if (-not (Test-Path $dx) -and $env:DXSDK_DIR) { $dx = $env:DXSDK_DIR }

foreach ($p in @("$vc\bin\cl.exe", "$sdk\Include\windows.h")) {
    if (-not (Test-Path $p)) { Write-Error "Missing: $p (see notes/toolchain.md)"; return }
}

$env:PATH = "$vc\bin;$ide;$sdk\Bin;$env:PATH"
# include-sp1 holds the MFC headers changed by VS2010 SP1 and must win over
# the RTM headers in atlmfc\include.
$env:INCLUDE = "$vc\include;$vc\atlmfc\include-sp1;$vc\atlmfc\include;$sdk\Include;$dx\Include"
$env:LIB = "$vc\lib;$vc\atlmfc\lib;$sdk\Lib;$dx\Lib\x86"
$env:LIBPATH = "$vc\lib;$vc\atlmfc\lib"

if (-not (Test-Path "$vc\atlmfc\include\afxver_.h")) {
    Write-Warning "Full MFC 10 headers (atlmfc\include) missing in $vc; FlightApp sources need them (VS2010 Pro RTM media)"
}
if (-not (Test-Path "$vc\atlmfc\lib\mfcs100u.lib")) {
    Write-Warning "MFC 10 libraries (atlmfc\lib) missing in $vc"
}
"cl.exe " + (Get-Item "$vc\bin\cl.exe").VersionInfo.FileVersion
