# Flight.exe overview

| Property | Value |
|---|---|
| File version | 1.1.1.30063 (Release.20120913-1113) |
| Size | 16,706,680 bytes |
| SHA-256 | `4c21642b28a960738eb311ef780ecafcaad4e9feca3c1dcf191e2d2315949282` |
| Link timestamp | 2012-09-13 18:39:06 UTC |
| Image base | 0x00400000 (relocations present, ASLR enabled) |
| Entry point | 0x00eb08db (`wWinMainCRTStartup`) |
| PDB | `Flight.pdb`, GUID `28E14AC1-0633-42EE-AEF4-46037637023E`, age 1 (not available) |

## Sections

| Name | VA | Virtual size | Notes |
|---|---|---|---|
| `.text` | 0x00401000 | 0x00b857a5 | Code (about 11.5 MiB) |
| `PSFD00` | 0x00f87000 | 0x00001e6a | Separate code section, origin unknown, called from 0x00f874b0/0x00f874d0 entry points |
| `.rdata` | 0x00f89000 | 0x001c8f66 | IAT at 0x00f89000, RTTI, strings, SafeSEH table 0x010f33e0 |
| `.data` | 0x01152000 | 0x0035a28c | 0x4de00 initialized, rest BSS |
| `BINKCONS` | 0x014ad000 | 0x84 | RAD bitmask table (Bink texture codec, probably part of Granny) |
| `RADDATA` | 0x014ae000 | 0x2c | RAD data |
| `RADCONST` | 0x014af000 | 0x1b | "KERNEL32", "SwitchToThread" |
| `.tls` | 0x014b0000 | 0x15 | TLS directory with callbacks |
| `.rsrc` | 0x014b1000 | 0x001689c0 | Dialogs, menus, strings, 34 `SIMPROPDEF` XML resources, TYPELIB, WEVT_TEMPLATE |
| `.reloc` | 0x0161a000 | 0x000e525a | Base relocations |

## Program structure (first findings)

* The CRT entry `wWinMainCRTStartup` (0x00eb08db) calls `__security_init_cookie`
  (0x00eb1333) and then `__tmainCRTStartup` (0x00eb0650).
* `__tmainCRTStartup` calls `_tWinMain` at 0x00eb1514 with
  `(0x00400000, NULL, cmdline, nShow)`.
* 0x00eb1514 is MFC's `_tWinMain` from `appmodul.obj` (statically linked from
  `mfcs100u.lib`). It jumps through the thunk at 0x00eb153c to the
  `mfc100u.dll` import at 0x00f89f6c (`AfxWinMain`). The application therefore
  starts in the `InitInstance` override of a global `CWinApp`-derived object.
* The exe exports two symbols, both aliases of 0x00eb0600:
  `std::_Mutex::_Mutex(std::_Uninitialized)` and
  `std::_Init_locks::operator=`. They are artifacts of linking MSVCP100 inline
  code with `__declspec(dllexport)` and need no reconstruction.

## Subsystems indicated by strings and imports

* Rendering: Direct3D 9 + D3DX 9 (43), GDI+ for 2D UI.
* UI: Scaleform GFx 3.3 (Flash), MFC dialogs/menus for tools.
* Physics: Havok 2011.2; flight model ("SimProp" property system, `SIMPROPDEF` XML resources).
* Scripting: Lua 5.1.4.
* Audio: FMOD Ex / FMOD Event 4.36, DirectSound.
* Animation: Granny 3D.
* Online: Games for Windows LIVE (xlive), Steamworks, Microsoft "Sentient"
  telemetry/LSP stack (`SentientXls`, WinHTTP), SQM.
* Input: DirectInput 8, XInput 1.3, NaturalPoint TrackIR (`NPClient.dll`),
  EyeControl.
* File formats: zlib, libpng, libjpeg; `.pak` archives.

## Ghidra auto-analysis (2026-12-01)

Ghidra 12.1.4 headless analysis (584 s) found 59,851 functions (183 thunks)
covering 0xa476a1 bytes of code. Only Ghidra's generic VS FID databases were
available, so nearly all functions remain unnamed. See
[the summary](../inventory/flight.exe.functions-summary.md). The Ghidra project
is `ghidra/flight.gpr`; re-run with `scripts/ghidra-analyze.sh`.
