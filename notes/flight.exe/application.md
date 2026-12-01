# Engine application start-up (Application.cpp)

Findings for the engine's application start-up/shutdown file. Addresses refer
to Flight.exe 1.1.1.30063; names are reconstructions.

## Extent of the original file

The region 0x006f1800-0x006f7400 holds several original files. The start-up
file is identified by its strings ("Application: Initializing",
"Application: Deinitializing", OS/D3DX/display checks, the `FLIGHTMAIN`,
`FLIGHTCHILD`, `FLIGHTSHADOW` window classes) and its globals
(0x01480c40-0x0148164c). It spans about 0x006f3ee0-0x006f5b60:

| VA | Function | Status |
|---|---|---|
| 0x006f3ee0 | `FormatMessageW` helper | open |
| 0x006f3f10 | `SetHostCallbacks` (callbacks in EAX) | reconstructed, inlined in our build |
| 0x006f3f90, 0x006f40a0 | cursor handling | open |
| 0x006f4130 | `RegisterApplicationModule` (0x1c-byte registration to 0x00a5a4b0) | reconstructed, inlined in our build |
| 0x006f4180 | `Engine_Initialize` | 66% |
| 0x006f4430 | OS version check (`VerifyVersionInfoW`) | open |
| 0x006f45a0 | D3DX 43 check (`D3DXCheckVersion`, `IDS_ALERT_DDRAW_WRONG_VERSION`, `IDS_ALERT_OLD_OS`) | open |
| 0x006f4640 | `Application_Startup` (1994 bytes, "Application: Initializing") | open, placeholder |
| 0x006f4e40 | `Engine_Shutdown` | 71% |
| 0x006f50e0 | registers `FLIGHTCHILD` | open |
| 0x006f5150 | display resolution alert | open |
| 0x006f5260-0x006f5530 | monitor and window placement ("Location", "MAIN") | open |
| 0x006f57b0 | creates the `FLIGHTMAIN` window | open |
| 0x006f5a00 | unregisters the window classes, unhooks | open |
| 0x006f5a60, 0x006f5b60 | | open |

Neighbours: window management with a `std::map` of windows at 0x0148591c and
the `SimAWind` window property (0x006f2c30-0x006f3e97); configuration and data
files ("InfoGen", "Facility", file attributes) from 0x006f5be0.

## Engine_Initialize (0x006f4180)

Receives the `AppDescriptor` in ESI and the `HostCallbacks` on the stack. It
checks `size == 0x4c`, calls `Mem_Init`, then stores six strings, each as UTF-16
and Windows-1252 copy (`{char ansi[N]; wchar_t wide[N]}`, N = 128, 128, 32,
128, 128, 24): product title, window title, short name, product name,
registry key, version string. The copies are written out in the function
(inlined `StringCchCopyW` plus `WideCharToMultiByte(1252, ...)` through one
register); a member template for this was 3% similar, the written-out form 66%.
Then it stores tag, version numbers, instance, show command and instance event,
calls `SetApplicationName(shortName)`, `SetHostCallbacks`,
`RegisterApplicationModule`, `0x00a55bb0(unk40, unk44)` and returns
`Application_Startup()`.

## Engine_Shutdown (0x006f4e40)

Logs, stops the multimedia timer, runs the shutdown hook, shuts down three
subsystems, releases the localized string table, closes a handle, stops the
main window loop (through `QueryInterface(GUID_NULL)`, which returns the
implementation object), shuts down and releases the service registry, frees
three path buffers, notifies a linked list of shutdown listeners, releases the
memory system, logs again, unregisters the ETW provider through a dynamically
resolved `EventUnregister` and calls `CoUninitialize`.

The service registry and the localized string table are COM objects:
`Release` is a `__stdcall` call at vtable+0x08, their own methods are
`__thiscall` (`IServiceRegistry::Shutdown` at slot 7, `QueryService` at
slot 8; `ILocalizedStrings::GetString` at slot 3).

Copying the `REGHANDLE` into a local reproduces the original's 8-byte aligned
ESP frame. The register assignment then differs (constant 0 and 1 kept in
other registers), so the similarity drops from 80% to 71%; the local is kept
because the frame layout follows from the source.

## Open differences

* Calling conventions of `SetHostCallbacks`, `RegisterApplicationModule` and
  `Engine_Initialize` itself (descriptor in ESI) are chosen by LTCG from the
  whole program; our build inlines the two helpers.
* The original keeps the constant 1 in a register (`sub [x], reg`) where our
  build uses immediates and `dec`, as in `FlightApp::ExitInstance`.
* reccmp shows the original's wide strings as ASCII "A" because nothing names
  them; adding `widechar` entries to the data source would fix the display.
