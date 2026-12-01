# FlightApp and application startup

Findings for `FlightApp` (the `CWinApp`-derived application object) and the
start of `FlightApp::InitInstance`. Addresses refer to Flight.exe 1.1.1.30063.
Names are reconstructions.

## FlightApp::InitInstance (0x004018e0, 1400 bytes)

Control flow, in order:

1. If the trace object at `0x01485244` is set and `McGenEventEnabled`
   (`0x00450210`) accepts the event descriptor, call its first virtual method
   (start-up begin event). `0x00450210` is the level/keyword filter generated
   by `mc.exe` for ETW providers, which matches the `WEVT_TEMPLATE` resource.
2. `AfxEnableControlContainer(NULL)`, `AfxOleInit()`.
3. Fill the **engine start-up parameters** (see below). Version data comes from
   a stack `FileVersionInfo`:
   `LoadFromCurrentModule` (0x004012a0), `GetVersion` (0x00401110),
   `GetFileVersionString` (0x00401190), `GetProductName` (0x00401330),
   then the inlined destructor (`_aligned_free`).
4. Call the engine initialization `0x006f4180` with the parameter block.
   On failure, return.
5. Trace end event (second virtual method of the trace object).
6. Query services from the service registry at `0x01487360` through its
   virtual method `+0x20` (`QueryService(REFGUID, REFIID, void**)`-like, GUID
   pairs at 0x0100d480, 0x0100d4d0, 0x0100d450, 0x0100d430). Results are
   COM-style interfaces released through vtable `+0x08`; the stack frame keeps
   them in smart pointers with EH states 0-3.
7. Attach the engine window to the MFC main window object:
   `theApp.m_pMainWnd` (`0x014852f0`, `CWinThread+0x20`) is set to the global
   `CWnd` at `0x01485258`, then `CWnd::Attach(hwnd)`; the HWND comes from
   `window->vtbl[0x24]()->vtbl[0]()`.
8. `GdiplusStartup(&token 0x014807c4, &input{1,0,0,0}, NULL)`, status stored at
   `0x01187504`. On failure: `0x00401f50(L"IDS_ALERT_GDIPLUS", ...)` (localized
   alert box, 0x59d9 = flags/ids).
9. Further services and subsystem start-up (`0x009e52e0`, `0x0071e910`,
   `0x00ce9660`), `ShowWindow(SW_SHOWNORMAL)`, `UpdateWindow`,
   `SetForegroundWindow`, `SetFocus`, then `0x007a61e0` (main initialization;
   returns non-zero on success) and `0x00c6d2e0`.

### Engine start-up parameter block (stack, 0x80 bytes)

Passed by address to `0x006f4180`. A block of 13 host callbacks (0x34 bytes)
is followed directly by the application descriptor (0x4c bytes).

| Offset | Value | Meaning |
|---|---|---|
| 0x00 | `0x00402220` | callback |
| 0x04 | `0x00c6d050` | callback |
| 0x08 | `0x00954b80` | empty callback (ICF-folded empty function) |
| 0x0c | `0x00401f40` | callback |
| 0x10 | `0x00401f50` | localized alert/message box |
| 0x14, 0x18 | `0x00954b80` | empty callbacks |
| 0x1c | `0x00c6d030` | callback |
| 0x20 | `0x00c6d040` | callback |
| 0x24 | `0x00c6d070` | callback |
| 0x28 | `0x00c6d0b0` | callback |
| 0x2c, 0x30 | `0x004a9fb0` | callbacks |
| 0x34 | `0x4c` | descriptor size |
| 0x38 | `AfxGetModuleState()->m_hCurrentInstanceHandle` | instance |
| 0x3c | `this+0x4c` | `CWinApp` member (to identify, likely `m_lpCmdLine`) |
| 0x40 | 1 | |
| 0x44 | `this->m_hInstanceEvent` | single-instance event |
| 0x48, 0x4c | `L"Microsoft Flight"` | product/window titles |
| 0x50 | `L"Flight"` | short name |
| 0x54 | product name buffer (wchar_t[128]) | from VERSIONINFO |
| 0x58 | `0x00464c54` | 'TLF' tag |
| 0x5c | `L"SOFTWARE\\Microsoft\\Microsoft Flight"` | registry root |
| 0x60 | version string buffer (wchar_t[32]) | "major.minor.build.revision" |
| 0x64-0x70 | major, minor, build, revision | `VS_FIXEDFILEINFO` file version |
| 0x74 | `0x01187618` | pointer to a static table |
| 0x78 | 2 | |
| 0x7c | 0 | |

## FileVersionInfo (0x0c bytes)

`{ void* data; LANGANDCODEPAGE* translations; UINT translationCount; }`,
reconstructed in `src/flight/FileVersionInfo.cpp`. The data block comes from
the engine allocator `Mem_AllocZeroed` (0x00401010) and is released with
`_aligned_free`. `GetFileVersion` (0x00401090) and `GetVersion` (0x00401110)
read the same `VS_FIXEDFILEINFO` fields but are separate bodies in the binary.

## strsafe

`StringCchPrintfW` (0x00402890) and `StringCopyWorkerW` (0x00997fb0) are
out-of-line copies of the `strsafe.h` inline functions (Windows SDK 7.x
signatures: `StringCopyWorkerW(dest, cch, NULL, src, STRSAFE_MAX_LENGTH)`).
LTCG passes `cchDest` in ECX (`StringCchPrintfW`) and `cchDest`/`pszDest` in
EAX/ECX (`StringCopyWorkerW`).

## Matching experiments (2026-12-01)

| Change | Result |
|---|---|
| `/O2` (implies `/Ob2`, `/Oy`) | 39% accuracy; `GetMessageMap` 100% |
| `/O2 /Ob1` | `GetMessageMap` drops to 0% (`GetThisMessageMap` no longer inlined) → original uses `/Ob2` |
| `/O2 /Oy-` | 49% accuracy. Original functions use EBP frames → original uses `/Oy-` |

The remaining differences are register assignments of LTCG custom calling
conventions (which register carries `this`, which arguments are pushed) and
inlining decisions (`Mem_AllocZeroed`, `LoadFromCurrentModule`, `GetVersion`
get inlined in our build but not in the original). LTCG derives both from the
whole-program call graph: the number of callers and the register pressure at
each call site. Leaf helpers with many callers will therefore only match once
enough of their callers are reconstructed. Prefer reconstructing call trees
top-down (complete callers together with their callees) over isolated leaves.

## The original FlightApp.cpp (0x00401000-0x00402888)

The linker kept the functions of the original file together. The block
contains, in address order:

| VA | Function | Kind |
|---|---|---|
| 0x00401000 | `CComBSTR::~CComBSTR` | ATL inline instance |
| 0x00401010 | `Mem_AllocZeroed` | engine header inline (out-of-line copy) |
| 0x00401070 | `operator delete` | engine replacement of the global operator (inline) |
| 0x00401090-0x004013d0 | `FileVersionInfo` methods | helper class local to this file |
| 0x004013f0 | ETW "Loading" event helper | lazily creates `g_etwProvider` |
| 0x00401500 | `vector destructor iterator` | compiler generated |
| 0x00401530 | `FlightApp::GetMessageMap` | `BEGIN_MESSAGE_MAP` |
| 0x00401540 | `theApp` dynamic initializer | constructor inlined |
| 0x004015b0 / 0x004015e0 | scalar deleting destructor / destructor | relaunch with `CreateProcessW` on restart |
| 0x00401750 | `ExitInstance` | |
| 0x004018e0 | `InitInstance` | |
| 0x00401e60 | `Run` | engine main loop instead of MFC's |
| 0x00401f40 | `AfxGetCurrentMessage` import thunk | host callback slot 0x0c |
| 0x00401f50 | `ShowMessageBox` | host callback slot 0x10 |
| 0x004020d0 | `ApplyPlatformOverride` | config entry 0x1e vs. "Steam"/"GFWL" (not yet reconstructed) |
| 0x00402220 | `RegisterModules` | host callback slot 0x00, 68 engine modules |
| 0x00402740-0x004027a0 | `GetService<T>` instantiations | header template |
| 0x004027d0 / 0x00402860 | `std::bad_alloc` constructor / deleting destructor | STL inline |
| 0x00402810-0x00402840 | `CWinApp::Supports*` | MFC inline virtuals |

`strsafe.h` functions follow the block (0x00402890 onwards).

## Reconstruction status (2026-12-01)

Source: `src/flight/FlightApp.cpp` with headers in `src/engine/` and
`src/flight/StartupServices.h`. Calls and data outside the file go to
`src/stubs/Placeholders.cpp` (compiled `/GL- /Gy-`).

| Function | Similarity |
|---|---|
| `GetMessageMap`, `Run`, `RegisterModules` | 100% |
| `~FlightApp` | 75% (this in EDI, StringCchCatW inlining) |
| `ShowMessageBox` | 76% |
| `ExitInstance` | 62% (register allocation, callee-cleaned placeholder calls) |
| `InitInstance` | 42% |
| `FileVersionInfo` helpers | 21-45%; `LoadFromCurrentModule`, `GetFileVersion`, `GetVersion` and `Mem_AllocZeroed` get inlined in our build |

Findings from this round:

* **`/arch:SSE2`**: structs are zeroed with `pxor xmm0` + `movq`, functions with
  such locals align the stack to 8 bytes.
* **Engine COM smart pointer**: the destructor releases and then clears the
  pointer (`ComPtr<T>`, `src/engine/ComPtr.h`); ATL's `CComPtr` does not clear
  it. Switching raised `Run` from 72.5% to 91.5%.
* **`/Os` is ruled out** (accuracy dropped from 56% to 27%).
* **Names matter for the comparison**: reccmp pairs data and call targets by
  name. `scripts/inventory.py export-reccmp` writes
  `inventory/flight.exe/reccmp-data.csv`, which `reccmp-project.yml` loads.
  With it `Run` and `RegisterModules` reach 100%.

### Open differences in InitInstance (42%)

* LTCG inlines `FileVersionInfo::LoadFromCurrentModule` (with its MAX_PATH
  buffer, frame 0x408 instead of 0x200) and `GetVersion` into `InitInstance`;
  the original calls both. The same happens to `Mem_AllocZeroed` and
  `GetFileVersion`. The original's inliner apparently had less budget left
  (larger callers or more inlined code elsewhere); this needs more of the
  surrounding code, not `__declspec(noinline)`.
* `EtwProvider::IsEnabled` is a placeholder with a standard `__thiscall`; the
  original passes provider and descriptor in EAX/EDX (LTCG custom
  convention), which changes the register allocation of the whole prologue.

## Round 2: remaining pieces of FlightApp.cpp (2026-12-01)

* **0x004013f0 is `CreateLoadingTrace(name)`**, not an ETW write. It creates the
  0x2c8-byte `EtwProvider` on first use, calls the provider's function pointer
  at +0x3c with a `TraceEventInfo` passed by value (name, category "Loading",
  `&provider->m_context`, the descriptors at 0x0103ef00) and appends the
  returned `TraceEvent` to the provider's `std::vector<TraceEvent>` at +0x258
  (`push_back` = 0x0043ff80, `_Reserve` = 0x004b27a0). It returns the 8-byte
  event in EDX:EAX.
* **The globals of this file** and their dynamic initializers, in definition
  order: `g_startupTrace = CreateLoadingTrace(L"Boot")` (0x00f649c0),
  `g_shutdownTrace = CreateLoadingTrace(L"AppShutdown")` (0x00f649f0),
  `CWnd g_mainWnd` (0x00f64a20, atexit destructor 0x00f7ee90) and
  `FlightApp theApp` (0x00f64a40, atexit destructor 0x00f7eea0).
* **0x00401540 is `FlightApp::FlightApp`**, specialized by LTCG for its only
  object (`this` = `&theApp`, returns it). The earlier note that it was the
  dynamic initializer is superseded.
* **0x004020d0 `ApplyPlatformOverride`** reads config id 0x1e from the
  `std::map<int, ConfigKey*>` at 0x01489630, takes the 0x2b0-byte record from
  the `std::vector<ConfigRecord>` at 0x01489620 and compares its string value
  with a function-local static table of `std::pair<int, const wchar_t*>`
  ({0x82, "Steam"}, {0x81, "GFWL"}; dynamic initialization with guard bit at
  0x014964b8). The matching id is never used, so the compiler drops the
  assignment. The buffer is only terminated (`name[0] = 0`), not cleared.
* **PGO is ruled out**: functions with several body ranges are contiguous
  blocks separated by alignment padding, not hot/cold splits.

| Function | Similarity |
|---|---|
| `GetMessageMap`, `Run`, `RegisterModules`, `theApp` and `g_mainWnd` initializers | 100% |
| `FlightApp::scalar deleting destructor` | 100% effective |
| `g_shutdownTrace` / `g_startupTrace` initializers | 91% / 82% |
| `ShowMessageBox`, `~FlightApp`, `FlightApp::FlightApp` | 76% / 75% / 72% |
| `ExitInstance` | 62% |
| `ApplyPlatformOverride`, `InitInstance` | 43% / 42% |
| `CreateLoadingTrace` | 30% (allocator and `push_back` inlined) |

Every remaining gap traced so far comes from whole-program LTCG decisions:
functions with many callers in the full program (`Mem_AllocZeroed`,
`vector::push_back`, `map::find`, `StringCchCatW`) stay out of line and get
register conventions there, while our partial build inlines them or uses
standard conventions.
