// Engine application start-up and shutdown (original file around
// Flight.exe 0x006f3ee0-0x006f5b60). Reconstructed so far: storing the host
// callbacks, the module registration, Engine_Initialize and Engine_Shutdown.
// The remaining functions of the file are placeholders (see
// notes/flight.exe/application.md).

#include "Application.h"

#include <mmsystem.h>
#include <evntprov.h>

#include "AppServices.h"
#include "ComPtr.h"
#include "Localization.h"
#include "Memory.h"
#include "Services.h"

// strsafe.h deprecates CRT functions that the STL headers declare; include it last.
#include <strsafe.h>

// A string kept both as UTF-16 and as Windows-1252 copy.
template <int N>
struct DualString {
    char ansi[N];
    wchar_t wide[N];
};


struct WindowLoop;
void WindowLoop_Stop(WindowLoop* loop); // 0x0071fb50

// Object behind the main window host's IUnknown (QueryInterface with
// GUID_NULL returns the implementation; no reference is added).
struct WindowLoop {
    BYTE unk00[0x18];
    BOOL stopRequested; // 0x18

    void RequestStop()
    {
        if (!stopRequested) {
            stopRequested = TRUE;
            WindowLoop_Stop(this);
        }
    }
};

struct MainWindowImpl {
    BYTE unk00[0x7c];
    WindowLoop loop;    // 0x7c
};

// Functions and data outside this file (reconstructed names).
void Mem_Init();
void SetApplicationName(const wchar_t* name);          // 0x006f6960
void Func_00a55bb0(const void* table, DWORD count);    // 0x00a55bb0
BOOL Application_Startup();                            // 0x006f4640
void Log_Write(int category, DWORD flags, DWORD reserved, const wchar_t* message); // 0x0045a840
void Func_00c14d30();
void Func_00c0e260();
void Func_00c08d00();
void Func_006f6d10();
void Func_00722550();

struct ModuleRegistration {
    DWORD size;           // 0x1c
    const void* unk04;
    const wchar_t* name;
    void (*unk0c)();
    DWORD unk10;
    DWORD unk14;
    DWORD unk18;
};
void RegisterModuleInfo(const ModuleRegistration* registration); // 0x00a5a4b0
extern const BYTE g_data_01401678[];
extern wchar_t g_applicationName[256];                 // 0x0117de00
void Func_0070a1f0();

extern HINSTANCE g_memInstance;                        // 0x01484264
extern DWORD g_unk0117e0d8;
extern UINT g_timerEvent;                              // 0x01481948
extern UINT g_timerPeriod;                             // 0x01481944
extern BOOL g_shuttingDown;                            // 0x01481968
extern void (*g_shutdownHook)();                       // 0x0148195c
extern BOOL g_shutdownHookEnabled;                     // 0x0148196c
extern WORD g_unk01485a28;
extern HANDLE g_unk01485a24;
extern PathBuffer g_pathBufferA;                       // 0x0117e050
extern PathBuffer g_pathBufferB;                       // 0x0117e098
extern PathBuffer g_pathBufferC;                       // 0x0117e0b8
extern IShutdownListener* g_shutdownListeners;         // 0x014938ec
extern REGHANDLE g_etwRegistration;                    // 0x01480818

// Application state of this file ----------------------------------------------

// GLOBAL: FLIGHT 0x01480c4c
HINSTANCE g_appInstance;
// GLOBAL: FLIGHT 0x01480c50
int g_showCommand;
// GLOBAL: FLIGHT 0x01480c54
HANDLE g_instanceEvent;
// GLOBAL: FLIGHT 0x01480c58
BOOL g_comInitialized;
// GLOBAL: FLIGHT 0x01480c60
HostCallbacks g_hostCallbacks;
// GLOBAL: FLIGHT 0x01480c94
DWORD g_appTag;
// GLOBAL: FLIGHT 0x01480c98
DualString<128> g_productTitle;
// GLOBAL: FLIGHT 0x01480e18
DualString<128> g_windowTitle;
// GLOBAL: FLIGHT 0x01480f98
DualString<32> g_shortName;
// GLOBAL: FLIGHT 0x01480ff8
DualString<128> g_productName;
// GLOBAL: FLIGHT 0x01481178
DualString<128> g_registryKey;
// GLOBAL: FLIGHT 0x014815f8
DualString<24> g_versionString;
// GLOBAL: FLIGHT 0x01481640
UINT g_versionMajor;
// GLOBAL: FLIGHT 0x01481644
UINT g_versionMinor;
// GLOBAL: FLIGHT 0x01481648
UINT g_versionBuild;
// GLOBAL: FLIGHT 0x0148164c
UINT g_versionRevision;

// Functions -------------------------------------------------------------------

// Original: Flight.exe 0x006f3f10
// FUNCTION: FLIGHT 0x006f3f10
static void SetHostCallbacks(const HostCallbacks* callbacks)
{
    g_hostCallbacks = *callbacks;
}

// Original: Flight.exe 0x006f4130
// FUNCTION: FLIGHT 0x006f4130
static void RegisterApplicationModule()
{
    ModuleRegistration registration = { sizeof(registration) };
    registration.unk04 = g_data_01401678;
    registration.name = g_applicationName;
    registration.unk0c = &Func_0070a1f0;
    RegisterModuleInfo(&registration);
}

// Takes over the host's description and callbacks and starts the engine.
// Original: Flight.exe 0x006f4180
// FUNCTION: FLIGHT 0x006f4180
BOOL Engine_Initialize(const AppDescriptor* app, const HostCallbacks* callbacks)
{
    if (app == NULL || app->size != sizeof(AppDescriptor)) {
        return FALSE;
    }

    Mem_Init();
    StringCchCopyW(g_productTitle.wide, _countof(g_productTitle.wide), app->productTitle);
    WideCharToMultiByte(1252, 0, g_productTitle.wide, -1, g_productTitle.ansi, _countof(g_productTitle.ansi), NULL, NULL);
    StringCchCopyW(g_windowTitle.wide, _countof(g_windowTitle.wide), app->windowTitle);
    WideCharToMultiByte(1252, 0, g_windowTitle.wide, -1, g_windowTitle.ansi, _countof(g_windowTitle.ansi), NULL, NULL);
    StringCchCopyW(g_shortName.wide, _countof(g_shortName.wide), app->shortName);
    WideCharToMultiByte(1252, 0, g_shortName.wide, -1, g_shortName.ansi, _countof(g_shortName.ansi), NULL, NULL);
    StringCchCopyW(g_productName.wide, _countof(g_productName.wide), app->productName);
    WideCharToMultiByte(1252, 0, g_productName.wide, -1, g_productName.ansi, _countof(g_productName.ansi), NULL, NULL);
    StringCchCopyW(g_registryKey.wide, _countof(g_registryKey.wide), app->registryKey);
    WideCharToMultiByte(1252, 0, g_registryKey.wide, -1, g_registryKey.ansi, _countof(g_registryKey.ansi), NULL, NULL);
    StringCchCopyW(g_versionString.wide, _countof(g_versionString.wide), app->versionString);
    WideCharToMultiByte(1252, 0, g_versionString.wide, -1, g_versionString.ansi, _countof(g_versionString.ansi), NULL, NULL);
    g_appTag = app->tag;
    g_versionMajor = app->versionMajor;
    g_versionMinor = app->versionMinor;
    g_versionBuild = app->versionBuild;
    g_versionRevision = app->versionRevision;
    SetApplicationName(g_shortName.wide);

    g_appInstance = app->instance;
    g_memInstance = app->instance;
    g_showCommand = app->showCommand;
    g_unk0117e0d8 = app->unk0c;
    g_instanceEvent = app->instanceEvent;
    SetHostCallbacks(callbacks);
    RegisterApplicationModule();
    Func_00a55bb0(app->unk40, app->unk44);
    return Application_Startup();
}

// Original: Flight.exe 0x006f4e40
// FUNCTION: FLIGHT 0x006f4e40
void Engine_Shutdown()
{
    Log_Write(4, 0x40000, 0, L"Application: Deinitializing");
    timeKillEvent(g_timerEvent);
    timeEndPeriod(g_timerPeriod);
    if (!g_shuttingDown) {
        g_shuttingDown = TRUE;
    }
    if (g_shutdownHook != NULL && g_shutdownHookEnabled) {
        g_shutdownHook();
    }

    Func_00c14d30();
    Func_00c0e260();
    Func_00c08d00();

    if (g_localizedStrings != NULL) {
        g_localizedStrings->Release();
        g_localizedStrings = NULL;
    }

    g_unk01485a28 = 0;
    if (g_unk01485a24 != NULL) {
        CloseHandle(g_unk01485a24);
    }
    g_unk01485a24 = INVALID_HANDLE_VALUE;

    {
        ComPtr<IMainWindowHost> windowHost;
        MainWindowImpl* window;
        if (SUCCEEDED(GetService(&windowHost)) &&
            SUCCEEDED(windowHost->QueryInterface(GUID_NULL, reinterpret_cast<void**>(&window)))) {
            window->loop.RequestStop();
        }
    }

    if (g_serviceRegistry != NULL) {
        g_serviceRegistry->Shutdown();
        if (g_serviceRegistry != NULL) {
            g_serviceRegistry->Release();
            g_serviceRegistry = NULL;
        }
    }

    g_pathBufferC.Free();
    g_pathBufferB.Free();
    g_pathBufferA.Free();
    Func_006f6d10();
    Func_00722550();

    for (IShutdownListener* listener = g_shutdownListeners; listener != NULL; listener = listener->next) {
        listener->OnShutdown();
    }

    Mem_Release();
    Log_Write(4, 0x40000, 0, L"Application: Deinitialized");

    REGHANDLE registration = g_etwRegistration;
    if (registration != 0) {
        typedef ULONG (WINAPI* EventUnregisterFn)(REGHANDLE);
        HMODULE advapi = GetModuleHandleW(L"advapi32.dll");
        EventUnregisterFn eventUnregister =
            advapi != NULL ? reinterpret_cast<EventUnregisterFn>(GetProcAddress(advapi, "EventUnregister")) : NULL;
        if (eventUnregister == NULL || eventUnregister(registration) == ERROR_SUCCESS) {
            g_etwRegistration = 0;
        }
    }

    if (g_comInitialized) {
        CoUninitialize();
    }
}
