# Flight.exe inventory

Curated list of identified functions, globals, types and structures with their
addresses in `Flight.exe` 1.1.1.30063. Names are reconstructions unless the
origin column says otherwise. The full machine-generated function list from
Ghidra lives in `artifacts/flight.exe/functions.csv` (not tracked);
[flight.exe.functions-summary.md](flight.exe.functions-summary.md) summarizes it (59,851 functions).

Status values: `identified` (address and role verified), `library` (third-party
or runtime code, not reconstructed), `reconstructed` (source exists),
`matching` (reccmp reports 100%).

## Functions

| VA | Name | Origin | Status | Notes |
|---|---|---|---|---|
| 0x00eb08db | `wWinMainCRTStartup` | MSVCRT 10 (`crtexe.c`) | library | PE entry point |
| 0x00eb0650 | `__tmainCRTStartup` | MSVCRT 10 | library | Calls `_tWinMain` at 0x00eb07a3 |
| 0x00eb1333 | `__security_init_cookie` | MSVCRT 10 | library | |
| 0x00eb08e5 | `__security_check_cookie` | MSVCRT 10 | library | `@__security_check_cookie@4` |
| 0x00eb0d90 | `__SEH_prolog4` | MSVCRT 10 | library | |
| 0x00eb1514 | `_tWinMain` (`wWinMain`) | MFC 10 SP1 `appmodul.obj` (`mfcs100u.lib`) | library | Byte-identical to the SP1 library object; tail-jumps to `AfxWinMain` |
| 0x00eb153c | `AfxWinMain` import thunk | linker | library | `jmp [0x00f89f6c]` |
| 0x00eb0600 | `std::_Mutex::_Mutex` / `std::_Init_locks::operator=` | MSVCP 10 | library | Only exports of the exe |
| 0x00401540 | `FlightApp` dynamic initializer (`theApp` construction) | Flight | identified | Inlined `FlightApp::FlightApp`: `CWinApp(NULL)`, members, `CreateEventW(NULL, FALSE, FALSE, L"FLIGHTMAIN")`; if `GetLastError() == ERROR_ALREADY_EXISTS` the handle is closed and cleared (single-instance check) |
| 0x00401530 | `FlightApp::GetMessageMap` | Flight (`BEGIN_MESSAGE_MAP`) | matching | Returns 0x0100d5f0; vtable slot 12 |
| 0x004015b0 | `FlightApp::scalar deleting destructor` | compiler | identified | vtable slot 1, calls 0x004015e0 |
| 0x004015e0 | `FlightApp::~FlightApp` | Flight | identified | LTCG custom convention: `this` in EDI. Closes the event at +0xb8, then handles +0xbc (uses `GetCommandLineW`-style 0x400 wchar buffer) |
| 0x004018e0 | `FlightApp::InitInstance` | Flight | identified | vtable slot 22 (MFC 10 `CWinThread` order) |
| 0x00401e60 | `FlightApp::Run` | Flight | identified | vtable slot 23 |
| 0x00401750 | `FlightApp::ExitInstance` | Flight | identified | vtable slot 28 |
| 0x00402840 | `CWinApp::SupportsRestartManager` | MFC 10 `afxwin.h` inline | library | slot 56, `m_dwRestartManagerSupportFlags (+0xac) & 1` |
| 0x00402830 | `CWinApp::SupportsApplicationRecovery` | MFC 10 inline | library | slot 57, `& 2` |
| 0x00402820 | `CWinApp::SupportsAutosaveAtInterval` | MFC 10 inline | library | slot 58, `& 4` |
| 0x00402810 | `CWinApp::SupportsAutosaveAtRestart` | MFC 10 inline | library | slot 59, `& 8` |
| 0x00986190 | `CObject::Serialize` / `CObject::Dump` (ICF-folded empty `ret 4`) | MFC 10 `afx.inl` | library | slots 2 and 4; evidence for `/OPT:ICF` |
| 0x00954b80 | `CObject::AssertValid` (empty `ret`, ICF-folded) | MFC 10 `afx.inl` | library | slot 3 |
| 0x00f874b0, 0x00f874d0 | `PSFD00` section entry points | unknown | identified | Only call targets into the `PSFD00` code section |

## Globals

| VA | Name | Type | Notes |
|---|---|---|---|
| 0x014852d0 | `theApp` | `FlightApp` (derived from `CWinApp`) | Constructed at 0x00401540 |
| 0x01485388 | `theApp.m_hInstanceEvent` | `HANDLE` | `FlightApp+0xb8`; named event `FLIGHTMAIN`, closed and cleared if it already existed |
| 0x0148538c | `theApp+0xbc` | unknown | Zeroed in constructor |
| 0x01485390 | `theApp+0xc0` | unknown | Zeroed in constructor |
| 0x01160a00 | `__security_cookie` | `uintptr_t` | |
| 0x0100d5f0 | `FlightApp::messageMap` | `AFX_MSGMAP` | |
| 0x0100d5f8 | event name | `wchar_t[]` | `L"FLIGHTMAIN"` |

## Types and vtables

| VA | Type | Notes |
|---|---|---|
| 0x0100d708 | `FlightApp` vtable | `CWinApp`-derived; slots pointing to 0x00d19xxx are import thunks into `mfc100u.dll` (inherited virtuals) |

## Library address ranges (approximate, from strings)

| Library | Evidence VA | Notes |
|---|---|---|
| libjpeg 6b | 0x00fc5dcc | |
| libpng 1.2.18 | 0x00fc6eef-0x00fc7468 | |
| zlib 1.2.3 | 0x00fc9718, 0x00fcb878 | |
| Havok 2011.2.0-r1 | 0x00fd7fb0-0x00fd9e10 | |
| Lua 5.1.4 | 0x0103e260 | |
| Granny 3D | 0x0104b9c8-0x0104c884 | |
| Scaleform GFx 3.3.94 | 0x01052ea4, 0x010557fc | |
