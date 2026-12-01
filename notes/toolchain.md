# Toolchain and tooling

This file lists the evidence for the original build environment of `Flight.exe`,
the tools needed to reproduce it, and which of them are present on the working
machine. Evidence comes from `scripts/pe_info.py` (Rich header, PE headers,
debug directory) and `scripts/pe_strings.py`. Raw outputs are in
`artifacts/flight.exe/` (not tracked).

## Original build environment (evidence)

| Item | Evidence | Conclusion |
|---|---|---|
| Linker | Optional header linker 10.00; Rich `Linker1000` build 40219 | Visual C++ 2010 **SP1** linker (10.00.40219.01) |
| Main compiler | Rich `Utc1600_LTCG_CPP` 40219 x2045, `Utc1600_CPP` 40219 x542, `Utc1600_C` 40219 x22 | cl 16.00.40219.01. Most C++ objects were compiled with **/GL** (LTCG). Some were compiled without /GL |
| Older objects | `Utc1400_C/CPP` 50727 (x104), `Utc1500_C/CPP` 21022/30729 (x76), `Utc1600_*` 30319 (x13) | Prebuilt static libraries built with VS2005, VS2008 RTM/SP1 and VS2010 RTM. Candidates: zlib, libpng, libjpeg, Lua and Scaleform/Havok/Granny libs (assignment open) |
| Assembler | Rich `Masm1000` 40219 x14 | ml.exe 10.00.40219 (CRT stubs or hand-written asm) |
| CRT | Imports `MSVCR100.dll`, `MSVCP100.dll`; `__security_cookie` at 0x01160a00 | Shared CRT `/MD`, `/GS` on |
| MFC | Imports `mfc100u.dll` by ordinal; `_tWinMain` at 0x00eb1514 jumps to `AfxWinMain` | Unicode shared MFC (`_AFXDLL`, `_UNICODE`); `appmodul.obj` from `mfcs100u.lib` is linked statically |
| Language level | RTTI names contain `<lambda0>` types | C++0x lambdas, consistent with VS2010 |
| RTTI | Only ~1058 RTTI type names, almost all Havok, Scaleform and `SentientXls` | Game code mostly built with `/GR-` (to be confirmed per module) |
| Linker options | `LARGE_ADDRESS_AWARE`, `DYNAMIC_BASE`, `NX_COMPAT`, `TERMINAL_SERVER_AWARE`, SafeSEH table (0x14a9 handlers), stack reserve 0x40000 | `/LARGEADDRESSAWARE /DYNAMICBASE /NXCOMPAT /SAFESEH /STACK:0x40000` |
| Resources | Rich `Cvtres1000` 40219; TYPELIB "Created by MIDL version 7.00.0555"; `WEVT_TEMPLATE` resource | rc/cvtres from VS2010, MIDL and mc.exe from **Windows SDK 7.0A** (bundled with VS2010) |
| Debug info | CodeView RSDS, `\\gameshare\share\Firebird\FlightBld1\Release\...\Flight.pdb`, GUID `28E14AC1-0633-42EE-AEF4-46037637023E` age 1 | PDB is not on the Microsoft public symbol server (HTTP 404, checked 2026-12-01) |
| Source tree | Paths `e:\bt\109\private\core\...`, `e:\bt\109\public\ext\granny3d\sdk\source\...` | Original source root layout (`private/core/src/...`, `public/ext/...`) |
| Signature | Security directory present (Authenticode) | Must be excluded when comparing whole images |

### Consequences of LTCG for matching

* Functions compiled with `/GL` may use **custom register calling conventions**
  chosen by the linker. Example: `FlightApp::~FlightApp` (0x004015e0) receives
  `this` in EDI instead of ECX. Such functions only match when the caller set is
  also compiled with `/GL` and linked with `/LTCG`.
* Inlining crosses translation units (for example the `FlightApp` constructor is
  inlined into the `theApp` dynamic initializer at 0x00401540).
* `/OPT:ICF` is active: identical functions are folded (the empty inline
  `CObject::Serialize` and `CObject::Dump` share 0x00986190).
* Comparing per function with reccmp still works; whole-image byte equality
  additionally requires the original link order and all libraries.

## Statically linked third-party code

| Library | Version | Evidence | Availability |
|---|---|---|---|
| zlib | 1.2.3 | `deflate 1.2.3 Copyright 1995-2005` at 0x00fc9718 | Open source |
| libpng | 1.2.18 | `1.2.18` at 0x00fc7284, libpng error strings | Open source |
| IJG libjpeg | 6b | `Copyright (C) 1998, Thomas G. Lane` at 0x00fc5dcc | Open source |
| Lua | 5.1.4 | `$Lua: Lua 5.1.4 Copyright (C) 1994-2008` at 0x0103e260 | Open source |
| Havok (Physics, Common, Geometry) | hk_2011.2.0-r1 | `hk_2011.2.0-r1` at 0x00fd8c6c; build path `Y:\Build\20110830_200000_StandardPackages` | Proprietary, user must supply |
| Scaleform GFx | 3.3.94 | `3.3.94` next to `gfxVersion` at 0x01052ea4 | Proprietary, user must supply |
| RAD Granny 3D | 2.7 or later (exact TBD) | Sources compiled in-tree (`public\ext\granny3d\sdk\source`), "Granny 2.7+" message | Proprietary, user must supply |
| RAD Bink texture codec | TBD | Sections `BINKCONS`, `RADDATA`, `RADCONST`; "Bink texture format" string. Probably part of Granny, not Bink video | Proprietary |
| Section `PSFD00` | TBD | Separate code section 0x00f87000 (0x1e6a bytes) called from 3 sites | Unknown origin |
| SentientXls | Microsoft internal | RTTI `SentientXls`, `e:\bt\109\private\core\server\source\transport` | Microsoft internal, must be reconstructed |

## Dynamically linked SDKs (headers and import libraries needed)

| SDK | Version | Evidence |
|---|---|---|
| DirectX SDK | June 2010 | `d3dx9_43.dll`, `XINPUT1_3.dll`, `DINPUT8.dll`, `d3d9.dll` |
| Games for Windows LIVE SDK | 3.5 (3.5.0088.0) | `xlive.dll` (119 ordinals), `Flight.exe.cfg` `OriginalXliveTarget` |
| Steamworks SDK | ~v1.18-v1.19 (early 2012) | `SteamUser016`, `SteamFriends011`, `STEAMREMOTESTORAGE_INTERFACE_VERSION006`; `steam_api.dll` 2012-02-03 |
| FMOD Ex Programmer's API | 4.36.01 | `fmodex.dll` / `fmod_event.dll` version resource |
| SQM client (`sqmapi.dll`) | 6.1.7600.16385 | Import library can be generated from exports |
| Windows SDK | 7.0A | WinHTTP, WTSAPI, GDI+, PSAPI imports; MIDL 7.00.0555 |

`IPC.dll` and `FlightModifications.dll` (2018-08-09) are later community add-ons
and are not matching targets.

## Tooling status

| Tool | Purpose | Status |
|---|---|---|
| VC++ 2010 SP1 compiler and linker (cl/c1/c1xx/c2 16.00.40219.01, link 10.00.40219.01), CRT/STL headers and libs | Matching compiler and linker | **Present** in `tools/vc100/`. From Windows SDK 7.1 (`vc_stdx86.msi`) updated by KB2519277 (`VC-Compiler-KB2519277.exe`). An LTCG test build reproduces the Rich entries `Utc1600_LTCG_CPP 40219` and `Linker1000 40219` |
| MFC 10 (`atlmfc`) | `FlightApp` and all MFC code; FID signatures for `appmodul.obj` | **Present.** Libraries: SP1 versions, taken as whole files from `VC10sp1-KB983509-x86.msp` (`VS2010SP1dvd1.iso`) into `tools/vc100/atlmfc/lib/`. `appmodul.obj` in `mfcs100u.lib` has `_wWinMain@16` = `8B FF 55 8B EC 5D E9 rel32`, byte-identical to Flight.exe 0x00eb1514. Headers and MFC sources: RTM, from `en_visual_studio_2010_ultimate_x86_dvd_509116.iso` (`vs_setup.msi`, administrative extraction) into `tools/vc100/atlmfc/include` and `src`. The 9 headers changed in SP1 are in `atlmfc/include-sp1`, which comes first in `INCLUDE` |
| Windows SDK | Win32 headers/libs, rc, mc, MIDL | **Present** as SDK 7.1 in `tools/sdk/v7.1/`. MIDL reports 7.00.0555, the same version as in Flight.exe's TYPELIB. The original used SDK 7.0A (bundled with VS2010). 7.1 differs only slightly; replace it if header differences show up |
| DirectX SDK June 2010 | D3D9/D3DX/XInput/DInput headers and libs, fxc | **Present** in `tools/sdk/dxsdk/` (Include, Lib\x86, fxc) |
| GFWL SDK 3.5 | xlive headers/import lib | **Missing — user**; an ordinal import lib can be generated as fallback |
| Steamworks SDK v1.18/v1.19 | Steam headers/lib | **Missing — user** (partner download, old versions archived) |
| FMOD Ex 4.36.01 API | FMOD headers/libs | **Missing — user** |
| Havok 2011.2.0-r1, Scaleform GFx 3.3.94, Granny 2.x | Library code; treated as library and excluded from reconstruction | Not available; only needed for full links |
| zlib 1.2.3, libpng 1.2.18, libjpeg 6b, Lua 5.1.4 sources | Library code; match against original library sources instead of reconstructing | **Present**, unmodified upstream in `third_party/` (ignored by Git) |
| Ghidra 12.1.4 | Disassembly, decompilation, auto-analysis | Present (`G:\Apps\ghidra_12.1.4_PUBLIC`); project in `ghidra/flight.gpr` |
| GhidraMCP bridge | Interactive Ghidra access from the agent | Bridge present (`~/.local/bin/bridge-mcp-ghidra.exe`), registered in `.mcp.json`; needs Ghidra running with the GhidraMCP plugin enabled and `ghidra/flight.gpr` open |
| reccmp 0.1.10 | Function comparison, HTML reports, Ghidra import | Installed in `.venv` |
| Python 3.12 venv with pefile, capstone | Analysis scripts in `scripts/` | Installed in `.venv` |
| CMake 4.4 + Ninja | Build driver (use Ninja with VS2010 vcvars; the VS2010 generator no longer exists in CMake) | Present |
| Java 25 | Ghidra runtime | Present |
| Ghidra Function ID databases for VS2010 | Auto-label CRT/MFC/STL and third-party library functions | **Not shipped** with Ghidra (only vsOlder, vs2012+). Build them with Ghidra's FID tools from VS2010 SP1 `msvcrt.lib`, `msvcprt.lib`, `mfcs100u.lib`, and from zlib/libpng/libjpeg/Lua compiled with the compiler versions the Rich header shows (VS2005/VS2008) once those toolchains are available |
| VS2005 and VS2008 (SP1) compilers | Rebuild the third-party static libraries that were compiled with them (Rich `Utc1400` 50727, `Utc1500` 21022/30729) to produce FID signatures or matching objects | Optional; the VS2005 RTM/SP1 media from the FSX project (`fsx-decomp/artifacts/shared/toolchain-media`) covers VS2005 |

### Known toolchain defect

The KB2519277 compiler update omits `VC\include\ammintrin.h`, which
`intrin.h` (and therefore `<vector>`, `<map>`) includes. The SP1 version was
taken as a whole file from `VC10sp1-KB983509-x86.msp` on `VS2010SP1dvd1.iso`
(`FL_ammintrin_h_x86_ln`) into `tools/vc100/include/ammintrin.h`.

## Downloads (2026-12-01)

Stored in `tools/downloads/` (ignored). Unpacked with 7-Zip and `msiexec /a`
(administrative extraction, nothing installed).

| File | Source | SHA-256 |
|---|---|---|
| `GRMSDK_EN_DVD.iso` (Windows SDK 7.1 x86) | download.microsoft.com | `27cb38f76095c0acb9b558109f8693b39cbceb796856c15bd575f9e9d0b316c3` |
| `VC-Compiler-KB2519277.exe` (VC++ 2010 SP1 compiler update for SDK 7.1) | download.microsoft.com | `46497a249dac03f8a6d6b4f4a737546246752ca751ae16c34127a1d784232645` |
| `DXSDK_Jun10.exe` | download.microsoft.com | `705271dc83bfee54d9b94e028426e288d5f070784b7446d164f48ecfbb2a02cb` |
| `lua-5.1.4.tar.gz` | lua.org | `b038e225eaf2a5b57c9bcc35cd13aa8c6c8288ef493d52970c9545074098af3a` |
| `zlib-1.2.3.tar.gz` | zlib.net/fossils | `1795c7d067a43174113fdf03447532f373e1c6c57c08d61d9e4e9be5e244b05e` |
| `libpng-1.2.18.tar.gz` | sourceforge (libpng) | `430971b2cc9d2d8365f15efb4c2e7c96b43ea85efb7136611e1579bb04b149c9` |
| `jpegsrc.v6b.tar.gz` | ijg.org | `75c3ec241e9996504fe02a9ed4d12f16b74ade713972f3db9e65ce95cd27e35d` |
| `VS2010SP1dvd1.iso` (supplied by the user) | Visual Studio 2010 SP1 media | `fce24f0e3f95fdeb54b806be3266f3b61a1e6b5b78c7e6c13c36fc1a6f5ba0ad` |
| `en_visual_studio_2010_ultimate_x86_dvd_509116.iso` (supplied by the user) | Visual Studio 2010 Ultimate RTM media | `602926c864fa1ddc087fefb1ed952216da4122d4db774050d8e9373d3e4bff98` |

## Build approach

The VS2010 SP1 compiler and linker run natively on Windows 11, so no VM is
required (unlike the VS2005 setup of the FSX project). Layout:

```
tools/vc100/        VC\bin, VC\include, VC\lib, VC\crt (SP1); ide\ = mspdb100 etc.
tools/vc100/atlmfc/ lib\ = SP1 MFC/ATL libs; include\ + src\ = RTM; include-sp1\ = SP1 headers
tools/sdk/v7.1/     Windows SDK 7.1 (Include, Lib, Bin incl. rc, mc, midl)
tools/sdk/dxsdk/    DirectX SDK June 2010 (Include, Lib\x86, Utilities)
```

Builds run `cmake -G Ninja` in a PowerShell session prepared with
`. scripts/vc100-env.ps1`. If the execution policy blocks the script, start
PowerShell with `-ExecutionPolicy Bypass`.

## Verified pipeline (2026-12-01)

`cmake -G Ninja` + VC10 SP1 builds `src/flight/FlightApp.cpp` with `/GL` and
links with `/LTCG` against shared MFC 10. reccmp compares the result with the
original and writes `build/report.html`. `FlightApp::GetMessageMap`
(0x00401530) is a 100% match. The rebuilt exe imports the same `mfc100u.dll`
ordinals, and its CRT entry stub has the same shape as the original.

Open build questions:

* `_WIN32_WINNT` / `WINVER` used by the original (the header defaults to the
  SDK maximum and prints a warning). The PE header requests OS 5.1 (XP).
* Floating-point switches, and which objects were built without
  `/GL` (Rich: 542 `Utc1600_CPP` objects without LTCG).

Confirmed by matching experiments: `/O2` with `/Ob2` (auto-inlining),
`/Oy-` (frame pointers kept) and `/arch:SSE2`; `/Os` is ruled out, see `notes/flight.exe/flightapp.md`.
