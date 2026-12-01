#include "FlightApp.h"

#include <afxdisp.h>
#include <gdiplus.h>

#include "../engine/ComPtr.h"
#include "../engine/Config.h"
#include "../engine/EtwTrace.h"
#include "../engine/Memory.h"
#include "../engine/Modules.h"
#include "../engine/Services.h"
#include "StartupServices.h"

// strsafe.h deprecates CRT functions that the STL headers declare; include it last.
#include <strsafe.h>

// Version information -------------------------------------------------------

// Reads the VERSIONINFO resource of a module (reconstructed name).
// Layout (0x0c bytes) taken from the stack object in FlightApp::InitInstance.
class FileVersionInfo {
public:
    FileVersionInfo() : m_data(NULL), m_translations(NULL), m_translationCount(0) {}
    ~FileVersionInfo() { Clear(); }

    void Clear()
    {
        if (m_data != NULL) {
            _aligned_free(m_data);
        }
        m_data = NULL;
        m_translations = NULL;
        m_translationCount = 0;
    }

    void LoadFromCurrentModule();
    void Load(const wchar_t* path);

    // Both read dwFileVersionMS/LS of VS_FIXEDFILEINFO. The binary contains two
    // separate bodies (0x00401090 and 0x00401110) with identical semantics.
    BOOL GetFileVersion(UINT* major, UINT* minor, UINT* build, UINT* revision) const;
    BOOL GetVersion(UINT* major, UINT* minor, UINT* build, UINT* revision) const;

    // "major.minor.build.revision", or "?.?.?.?" if unavailable.
    BOOL GetFileVersionString(wchar_t* buffer) const; // buffer of VERSION_STRING_LENGTH
    BOOL GetProductName(wchar_t* buffer) const;       // buffer of PRODUCT_NAME_LENGTH

    enum {
        VERSION_STRING_LENGTH = 32,
        PRODUCT_NAME_LENGTH = 128
    };

private:
    struct LangAndCodePage {
        WORD language;
        WORD codePage;
    };

    void* m_data;                     // 0x00, GetFileVersionInfoW block
    LangAndCodePage* m_translations;  // 0x04, \VarFileInfo\Translation
    UINT m_translationCount;          // 0x08
};

// Any code address inside Flight.exe identifies the module for
// GetModuleHandleExW. The original passes an empty function that the linker
// folded (/OPT:ICF) with other empty functions (0x00954b80).
static void ModuleAddressAnchor()
{
}

// Original: Flight.exe 0x00401090
// FUNCTION: FLIGHT 0x00401090
BOOL FileVersionInfo::GetFileVersion(UINT* major, UINT* minor, UINT* build, UINT* revision) const
{
    *major = 0;
    *minor = 0;
    *build = 0;
    *revision = 0;
    if (m_data == NULL) {
        return FALSE;
    }

    VS_FIXEDFILEINFO* info = NULL;
    UINT length;
    VerQueryValueW(m_data, L"\\", reinterpret_cast<void**>(&info), &length);
    if (length == sizeof(VS_FIXEDFILEINFO) && info != NULL && info->dwSignature == VS_FFI_SIGNATURE) {
        *major = HIWORD(info->dwFileVersionMS);
        *minor = LOWORD(info->dwFileVersionMS);
        *build = HIWORD(info->dwFileVersionLS);
        *revision = LOWORD(info->dwFileVersionLS);
        return TRUE;
    }
    return FALSE;
}

// Original: Flight.exe 0x00401110
// FUNCTION: FLIGHT 0x00401110
BOOL FileVersionInfo::GetVersion(UINT* major, UINT* minor, UINT* build, UINT* revision) const
{
    *revision = 0;
    *build = 0;
    *minor = 0;
    *major = 0;
    if (m_data == NULL) {
        return FALSE;
    }

    VS_FIXEDFILEINFO* info = NULL;
    UINT length;
    VerQueryValueW(m_data, L"\\", reinterpret_cast<void**>(&info), &length);
    if (length == sizeof(VS_FIXEDFILEINFO) && info != NULL && info->dwSignature == VS_FFI_SIGNATURE) {
        *major = HIWORD(info->dwFileVersionMS);
        *minor = LOWORD(info->dwFileVersionMS);
        *build = HIWORD(info->dwFileVersionLS);
        *revision = LOWORD(info->dwFileVersionLS);
        return TRUE;
    }
    return FALSE;
}

// Original: Flight.exe 0x00401190
// FUNCTION: FLIGHT 0x00401190
BOOL FileVersionInfo::GetFileVersionString(wchar_t* buffer) const
{
    UINT major, minor, build, revision;
    if (GetFileVersion(&major, &minor, &build, &revision) &&
        SUCCEEDED(StringCchPrintfW(buffer, VERSION_STRING_LENGTH, L"%u.%u.%u.%u",
                                   major, minor, build, revision))) {
        return TRUE;
    }
    StringCchCopyW(buffer, VERSION_STRING_LENGTH, L"?.?.?.?");
    return FALSE;
}

// Original: Flight.exe 0x00401210
// FUNCTION: FLIGHT 0x00401210
void FileVersionInfo::Load(const wchar_t* path)
{
    DWORD handle;
    DWORD size = GetFileVersionInfoSizeW(path, &handle);
    if (size == 0) {
        return;
    }

    m_data = Mem_AllocZeroed(size);
    if (m_data != NULL && GetFileVersionInfoW(path, handle, size, m_data)) {
        UINT length;
        if (VerQueryValueW(m_data, L"\\VarFileInfo\\Translation",
                           reinterpret_cast<void**>(&m_translations), &length)) {
            m_translationCount = length / sizeof(LangAndCodePage);
        }
        return;
    }
    Clear();
}

// Original: Flight.exe 0x004012a0
// FUNCTION: FLIGHT 0x004012a0
void FileVersionInfo::LoadFromCurrentModule()
{
    HMODULE module = NULL;
    wchar_t path[MAX_PATH] = L"";
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                       reinterpret_cast<LPCWSTR>(&ModuleAddressAnchor), &module);
    GetModuleFileNameW(module, path, MAX_PATH);
    Load(path);
}

// Original: Flight.exe 0x00401330
// FUNCTION: FLIGHT 0x00401330
BOOL FileVersionInfo::GetProductName(wchar_t* buffer) const
{
    UINT length = 0;
    for (UINT i = 0; i < m_translationCount; ++i) {
        wchar_t subBlock[50];
        if (StringCchPrintfW(subBlock, 50, L"\\StringFileInfo\\%04x%04x\\%s",
                             m_translations[i].language, m_translations[i].codePage,
                             L"ProductName") == S_OK) {
            void* value;
            if (VerQueryValueW(m_data, subBlock, &value, &length) &&
                StringCchCopyW(buffer, PRODUCT_NAME_LENGTH, static_cast<const wchar_t*>(value)) == S_OK) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

// Start-up tracing ------------------------------------------------------------

// Creates a trace event of the "Loading" category and remembers it in the
// provider. The provider is created by the first event.
// Original: Flight.exe 0x004013f0
// FUNCTION: FLIGHT 0x004013f0
static TraceEvent CreateLoadingTrace(const wchar_t* name)
{
    if (g_etwProvider == NULL) {
        g_etwProvider = new EtwProvider;
    }

    TraceEventInfo info;
    info.name = name;
    info.category = L"Loading";
    info.context = g_etwProvider->m_context;
    info.descriptors = g_loadingTraceDescriptors;
    if (g_etwProvider->m_createEvent == NULL) {
        TraceEvent none = { NULL, NULL };
        return none;
    }

    TraceEvent event = g_etwProvider->m_createEvent(info);
    g_etwProvider->m_events.push_back(event);
    return event;
}

// SYNTHETIC: FLIGHT 0x00f649c0
// `dynamic initializer for 'g_startupTrace''

// GLOBAL: FLIGHT 0x01485244
TraceEvent g_startupTrace = CreateLoadingTrace(L"Boot");

// SYNTHETIC: FLIGHT 0x00f649f0
// `dynamic initializer for 'g_shutdownTrace''

// GLOBAL: FLIGHT 0x0148524c
TraceEvent g_shutdownTrace = CreateLoadingTrace(L"AppShutdown");

// Application object ----------------------------------------------------------

// Main window object; the engine window is attached to it in InitInstance.
// SYNTHETIC: FLIGHT 0x00f64a20
// `dynamic initializer for 'g_mainWnd''

// SYNTHETIC: FLIGHT 0x00f7ee90
// `dynamic atexit destructor for 'g_mainWnd''

// GLOBAL: FLIGHT 0x01485258
CWnd g_mainWnd;

// The application object.
// SYNTHETIC: FLIGHT 0x00f64a40
// `dynamic initializer for 'theApp''

// SYNTHETIC: FLIGHT 0x00f7eea0
// `dynamic atexit destructor for 'theApp''

// GLOBAL: FLIGHT 0x014852d0
FlightApp theApp;

// The macro generates FlightApp::GetMessageMap, so the marker names it explicitly.
// Original: Flight.exe 0x00401530
// FUNCTION: FLIGHT 0x00401530
// FlightApp::GetMessageMap
BEGIN_MESSAGE_MAP(FlightApp, CWinApp)
END_MESSAGE_MAP()

// Engine start-up -----------------------------------------------------------

// Application description handed to the engine (0x4c bytes).
struct AppDescriptor {
    DWORD size;                   // 0x00, sizeof(AppDescriptor)
    HINSTANCE instance;           // 0x04
    int showCommand;              // 0x08, CWinApp::m_nCmdShow
    DWORD unk0c;                  // 0x0c, always 1
    HANDLE instanceEvent;         // 0x10, FlightApp::m_hInstanceEvent
    const wchar_t* productTitle;  // 0x14
    const wchar_t* windowTitle;   // 0x18
    const wchar_t* shortName;     // 0x1c
    const wchar_t* productName;   // 0x20, from VERSIONINFO
    DWORD tag;                    // 0x24
    const wchar_t* registryKey;   // 0x28
    const wchar_t* versionString; // 0x2c
    UINT versionMajor;            // 0x30
    UINT versionMinor;            // 0x34
    UINT versionBuild;            // 0x38
    UINT versionRevision;         // 0x3c
    const void* unk40;            // 0x40
    DWORD unk44;                  // 0x44, always 2
    DWORD unk48;                  // 0x48
};

typedef void (*HostCallback)();

// Functions the engine calls back into the host application (0x34 bytes).
struct HostCallbacks {
    HRESULT (*registerModules)(IModuleRegistrar* registrar);                       // 0x00
    HostCallback unk04;                                                             // 0x04
    HostCallback unk08;                                                             // 0x08
    MSG* (AFXAPI* getCurrentMessage)();                                             // 0x0c
    int (*showMessageBox)(const wchar_t*, const wchar_t*, const wchar_t*, UINT, DWORD); // 0x10
    HostCallback unk14;                                                             // 0x14
    HostCallback unk18;                                                             // 0x18
    HostCallback unk1c;                                                             // 0x1c
    HostCallback unk20;                                                             // 0x20
    HostCallback unk24;                                                             // 0x24
    HostCallback unk28;                                                             // 0x28
    HostCallback unk2c;                                                             // 0x2c
    HostCallback unk30;                                                             // 0x30
};

// Engine and subsystem entry points outside this file (reconstructed names).
BOOL Engine_Initialize(const AppDescriptor* app, const HostCallbacks* callbacks); // 0x006f4180
void Engine_Shutdown();                                                         // 0x006f4e40
BOOL Game_Initialize();                                                         // 0x007a61e0
void Func_009e52e0();
void Func_009e53c0();
void Func_0071e910();
void Func_00ce9660();
void Func_00ce9f20();
void Func_00c6d2e0();
BOOL Func_00a56600(int id);
void Func_00c6d030();
void Func_00c6d040();
void Func_00c6d050();
void Func_00c6d070();
void Func_00c6d0b0();
void Func_004a9fb0();

extern const BYTE g_data_01187618[];   // referenced by AppDescriptor::unk40
extern ULONG_PTR g_gdiplusToken;       // 0x014807c4
extern Gdiplus::Status g_gdiplusStatus; // 0x01187504
extern BOOL g_restartRequested;        // 0x01481654
extern BOOL g_unk01485198;
extern BOOL g_unk014850ec;
extern IEngineObject* g_unk014838bc;
extern ILocalizedStrings* g_localizedStrings; // 0x01485c30

extern const ModuleInfo g_moduleInfo_01187c78;
extern const ModuleInfo g_moduleInfo_01187ff4;
extern const ModuleInfo g_moduleInfo_01187f78;
extern const ModuleInfo g_moduleInfo_01187f9c;
extern const ModuleInfo g_moduleInfo_01188bdc;
extern const ModuleInfo g_moduleInfo_01188c6c;
extern const ModuleInfo g_moduleInfo_0118fb14;
extern const ModuleInfo g_moduleInfo_01188454;
extern const ModuleInfo g_moduleInfo_01188264;
extern const ModuleInfo g_moduleInfo_01187c44;
extern const ModuleInfo g_moduleInfo_01187ef8;
extern const ModuleInfo g_moduleInfo_01187f14;
extern const ModuleInfo g_moduleInfo_01187f30;
extern const ModuleInfo g_moduleInfo_0118915c;
extern const ModuleInfo g_moduleInfo_011895ec;
extern const ModuleInfo g_moduleInfo_01191c70;
extern const ModuleInfo g_moduleInfo_0118fba0;
extern const ModuleInfo g_moduleInfo_01189270;
extern const ModuleInfo g_moduleInfo_0119241c;
extern const ModuleInfo g_moduleInfo_0118ac8c;
extern const ModuleInfo g_moduleInfo_0118f3b8;
extern const ModuleInfo g_moduleInfo_01189420;
extern const ModuleInfo g_moduleInfo_01191ee0;
extern const ModuleInfo g_moduleInfo_011892cc;
extern const ModuleInfo g_moduleInfo_01187ba8;
extern const ModuleInfo g_moduleInfo_01187d68;
extern const ModuleInfo g_moduleInfo_0118e5c0;
extern const ModuleInfo g_moduleInfo_01188490;
extern const ModuleInfo g_moduleInfo_011886b8;
extern const ModuleInfo g_moduleInfo_0118910c;
extern const ModuleInfo g_moduleInfo_01189140;
extern const ModuleInfo g_moduleInfo_01189178;
extern const ModuleInfo g_moduleInfo_0118bf38;
extern const ModuleInfo g_moduleInfo_0118af40;
extern const ModuleInfo g_moduleInfo_0118b2ac;
extern const ModuleInfo g_moduleInfo_0118e09c;
extern const ModuleInfo g_moduleInfo_0118e148;
extern const ModuleInfo g_moduleInfo_0118f9fc;
extern const ModuleInfo g_moduleInfo_0118fd5c;
extern const ModuleInfo g_moduleInfo_01191c4c;
extern const ModuleInfo g_moduleInfo_01192170;
extern const ModuleInfo g_moduleInfo_01191f24;
extern const ModuleInfo g_moduleInfo_01188c98;
extern const ModuleInfo g_moduleInfo_011905c0;
extern const ModuleInfo g_moduleInfo_0118f35c;
extern const ModuleInfo g_moduleInfo_0118808c;
extern const ModuleInfo g_moduleInfo_01188010;
extern const ModuleInfo g_moduleInfo_01188100;
extern const ModuleInfo g_moduleInfo_0118817c;
extern const ModuleInfo g_moduleInfo_0118812c;
extern const ModuleInfo g_moduleInfo_011881a0;
extern const ModuleInfo g_moduleInfo_011880d4;
extern const ModuleInfo g_moduleInfo_011880a8;
extern const ModuleInfo g_moduleInfo_0118df40;
extern const ModuleInfo g_moduleInfo_01191c30;
extern const ModuleInfo g_moduleInfo_011918bc;
extern const ModuleInfo g_moduleInfo_01189520;
extern const ModuleInfo g_moduleInfo_0118fbd0;
extern const ModuleInfo g_moduleInfo_0118df80;
extern const ModuleInfo g_moduleInfo_01192f88;
extern const ModuleInfo g_moduleInfo_0118803c;
extern const ModuleInfo g_moduleInfo_01192bcc;
extern const ModuleInfo g_moduleInfo_01188068;
extern const ModuleInfo g_moduleInfo_01187fc8;
extern const ModuleInfo g_moduleInfo_01188298;
extern const ModuleInfo g_moduleInfo_01188248;
extern const ModuleInfo g_moduleInfo_0118fbec;
extern const ModuleInfo g_moduleInfo_0118fc08;

// Host callback without work. The original slots point to an empty function
// that the linker folded with other empty functions (0x00954b80).
static void HostCallbackNop()
{
}

static int ShowMessageBox(const wchar_t* textId, const wchar_t* argument, const wchar_t* caption,
                          UINT style, DWORD contextHelpId);
static HRESULT RegisterModules(IModuleRegistrar* registrar);

// FlightApp ----------------------------------------------------------------

// The named event works as a single-instance marker: if another process
// already created it, the handle is dropped. LTCG specialized the original for
// its only object: `this` is the constant &theApp and the function returns it.
// Original: Flight.exe 0x00401540
// FUNCTION: FLIGHT 0x00401540
FlightApp::FlightApp()
    : CWinApp(NULL), m_hInstanceEvent(NULL), m_restartOnExit(FALSE), m_disableAutoSignIn(FALSE)
{
    m_hInstanceEvent = ::CreateEventW(NULL, FALSE, FALSE, L"FLIGHTMAIN");
    if (::GetLastError() == ERROR_ALREADY_EXISTS) {
        ::CloseHandle(m_hInstanceEvent);
        m_hInstanceEvent = NULL;
    }
}

// Relaunches the game with its own command line when ExitInstance requested a
// restart.
// SYNTHETIC: FLIGHT 0x004015b0
// FlightApp::`scalar deleting destructor'

// Original: Flight.exe 0x004015e0
// FUNCTION: FLIGHT 0x004015e0
FlightApp::~FlightApp()
{
    if (m_hInstanceEvent != NULL) {
        ::CloseHandle(m_hInstanceEvent);
        m_hInstanceEvent = NULL;
    }

    if (m_restartOnExit) {
        wchar_t commandLine[1024];
        StringCchCopyW(commandLine, _countof(commandLine), ::GetCommandLineW());
        if (m_disableAutoSignIn) {
            StringCchCatW(commandLine, _countof(commandLine), L" /DisableAutoSignIn");
        }

        STARTUPINFOW startupInfo = { 0 };
        startupInfo.cb = sizeof(startupInfo);
        startupInfo.dwFlags = STARTF_USESHOWWINDOW;
        startupInfo.wShowWindow = SW_SHOWNORMAL;
        PROCESS_INFORMATION processInfo = { 0 };
        ::CreateProcessW(NULL, commandLine, NULL, NULL, FALSE, 0, NULL, NULL, &startupInfo, &processInfo);
    }
}

// Original: Flight.exe 0x00401750
// FUNCTION: FLIGHT 0x00401750
int FlightApp::ExitInstance()
{
    ComPtr<IOnlineService> online;
    if (SUCCEEDED(GetService(&online))) {
        Func_00ce9f20();
    }
    Func_009e53c0();

    if (g_unk01485198) {
        g_unk01485198 = FALSE;
        if (g_unk014850ec) {
            g_unk014850ec = FALSE;
            if (g_unk014838bc != NULL) {
                g_unk014838bc->Slot10();
            }
        }
    }

    if (theApp.m_pMainWnd != NULL) {
        theApp.m_pMainWnd->Detach();
        theApp.m_pMainWnd = NULL;
    }

    Engine_Shutdown();
    Mem_Release();

    m_restartOnExit = g_restartRequested;
    if (m_restartOnExit && !Func_00a56600(0x19)) {
        m_disableAutoSignIn = TRUE;
    }

    if (g_gdiplusStatus == Gdiplus::Ok) {
        Gdiplus::GdiplusShutdown(g_gdiplusToken);
    }

    if (IsTraceEnabled(g_shutdownTrace)) {
        g_shutdownTrace.sink->Signal();
    }
    if (g_etwProvider != NULL) {
        delete g_etwProvider;
        g_etwProvider = NULL;
    }

    return CWinApp::ExitInstance();
}

// Original: Flight.exe 0x004018e0
// FUNCTION: FLIGHT 0x004018e0
BOOL FlightApp::InitInstance()
{
    if (IsTraceEnabled(g_startupTrace)) {
        g_startupTrace.sink->Begin();
    }

    AfxEnableControlContainer();
    AfxOleInit();

    wchar_t productName[FileVersionInfo::PRODUCT_NAME_LENGTH] = L"";
    wchar_t versionString[FileVersionInfo::VERSION_STRING_LENGTH];
    AppDescriptor app = { sizeof(AppDescriptor) };
    app.instance = AfxGetInstanceHandle();
    app.showCommand = m_nCmdShow;
    app.instanceEvent = m_hInstanceEvent;
    app.productTitle = L"Microsoft Flight";
    app.windowTitle = L"Microsoft Flight";
    app.productName = productName;
    app.unk0c = 1;
    app.shortName = L"Flight";
    app.tag = 0x464c54;
    app.registryKey = L"SOFTWARE\\Microsoft\\Microsoft Flight";
    app.versionString = versionString;
    {
        FileVersionInfo versionInfo;
        versionInfo.LoadFromCurrentModule();
        versionInfo.GetVersion(&app.versionMajor, &app.versionMinor, &app.versionBuild, &app.versionRevision);
        versionInfo.GetFileVersionString(versionString);
        versionInfo.GetProductName(productName);
    }
    app.unk40 = g_data_01187618;
    app.unk44 = 2;

    HostCallbacks callbacks = { &RegisterModules };
    callbacks.getCurrentMessage = &AfxGetCurrentMessage;
    callbacks.showMessageBox = &ShowMessageBox;
    callbacks.unk04 = &Func_00c6d050;
    callbacks.unk08 = &HostCallbackNop;
    callbacks.unk14 = &HostCallbackNop;
    callbacks.unk18 = &HostCallbackNop;
    callbacks.unk1c = &Func_00c6d030;
    callbacks.unk20 = &Func_00c6d040;
    callbacks.unk24 = &Func_00c6d070;
    callbacks.unk28 = &Func_00c6d0b0;
    callbacks.unk2c = &Func_004a9fb0;
    callbacks.unk30 = &Func_004a9fb0;
    if (!Engine_Initialize(&app, &callbacks)) {
        return FALSE;
    }

    if (IsTraceEnabled(g_startupTrace)) {
        g_startupTrace.sink->End();
    }

    ComPtr<IMainWindowHost> windowHost;
    GetService(&windowHost);
    theApp.m_pMainWnd = &g_mainWnd;
    g_mainWnd.Attach(windowHost->GetWindow()->GetHandle());

    Gdiplus::GdiplusStartupInput gdiplusInput;
    g_gdiplusStatus = Gdiplus::GdiplusStartup(&g_gdiplusToken, &gdiplusInput, NULL);
    if (g_gdiplusStatus != Gdiplus::Ok) {
        ShowMessageBox(L"IDS_ALERT_GDIPLUS", L"", L"", 0, 0x59d9);
        return FALSE;
    }

    ComPtr<IStartupGate> startupGate;
    if (FAILED(GetService(&startupGate)) || startupGate->Check() != S_OK) {
        ComPtr<IGameStateService> gameState;
        GetService(&gameState);
        Func_009e52e0();
        Func_0071e910();

        ComPtr<IOnlineService> online;
        if (FAILED(GetService(&online))) {
            if (gameState->GetState() == 1) {
                gameState->Slot32();
            }
        } else {
            Func_00ce9660();
        }

        HWND window = windowHost->GetWindow()->GetHandle();
        ShowWindow(window, SW_SHOWNORMAL);
        UpdateWindow(window);
        SetForegroundWindow(window);
        SetFocus(window);

        if (Game_Initialize()) {
            if (gameState->GetState() == 0) {
                Func_00c6d2e0();
            }
            return TRUE;
        }
    } else {
        startupGate->Reject();
    }
    return FALSE;
}

// The engine runs its own main loop; MFC's message loop is not used.
// Original: Flight.exe 0x00401e60
// FUNCTION: FLIGHT 0x00401e60
int FlightApp::Run()
{
    ComPtr<IMainWindowHost> windowHost;
    if (SUCCEEDED(GetService(&windowHost))) {
        ComPtr<IMainLoopClient> client;
        if (SUCCEEDED(GetService(SID_MainLoopClient, &client))) {
            windowHost->RunMainLoop(client);
        }
    }
    return ExitInstance();
}

// Host callbacks ------------------------------------------------------------

// Shows a message box on a separate thread and returns the pressed button.
// `textId` names a localized format string that receives `argument`; without
// an id, `argument` is the message text.
// Original: Flight.exe 0x00401f50
// FUNCTION: FLIGHT 0x00401f50
static int ShowMessageBox(const wchar_t* textId, const wchar_t* argument, const wchar_t* caption,
                          UINT style, DWORD contextHelpId)
{
    int result = 0;
    MSGBOXPARAMSW params = { 0 };
    wchar_t text[1024];

    if (textId != NULL) {
        const wchar_t* format;
        if (g_localizedStrings == NULL) {
            format = L"(not initialized)";
        } else {
            format = g_localizedStrings->GetString(textId);
            if (format == NULL) {
                format = L"(missing)";
            }
        }
        if (FAILED(StringCchPrintfW(text, _countof(text), format, argument))) {
            return result;
        }
    } else {
        StringCchCopyW(text, _countof(text), argument);
    }

    params.cbSize = sizeof(params);
    params.lpszText = text;
    params.lpszCaption = (*caption != L'\0') ? caption : NULL;
    params.dwStyle = style | MB_SETFOREGROUND | MB_USERICON;
    params.hInstance = AfxGetInstanceHandle();
    params.dwContextHelpId = contextHelpId;
    params.dwStyle = (params.dwStyle & ~MB_USERICON) | MB_TOPMOST | MB_ICONWARNING;

    HANDLE thread = CreateThread(NULL, 0, reinterpret_cast<LPTHREAD_START_ROUTINE>(MessageBoxIndirectW),
                                 &params, 0, NULL);
    if (thread != NULL) {
        WaitForSingleObject(thread, INFINITE);
        GetExitCodeThread(thread, reinterpret_cast<DWORD*>(&result));
        CloseHandle(thread);
    }
    return result;
}

// Looks up the configured distribution name ("Steam" or "GFWL"). The result
// is not used: the original keeps only the lookup and the comparisons, the
// assignment of the matching id is optimized away.
// Original: Flight.exe 0x004020d0
// FUNCTION: FLIGHT 0x004020d0
static void ApplyPlatformOverride()
{
    wchar_t name[256];
    name[0] = L'\0';
    int key = CONFIG_DISTRIBUTION;
    std::map<int, ConfigKey*>::iterator it = g_configKeys.find(key);
    if (it == g_configKeys.end()) {
        return;
    }

    const ConfigRecord& record = g_configRecords[it->second->recordIndex];
    if (record.unk2ac == 0 || record.unk2a8 == 0 || record.valueType != 1) {
        return;
    }
    if (StringCchCopyW(name, _countof(name), record.value) != S_OK) {
        return;
    }

    static const std::pair<int, const wchar_t*> s_distributions[] = {
        std::pair<int, const wchar_t*>(DISTRIBUTION_STEAM, L"Steam"),
        std::pair<int, const wchar_t*>(DISTRIBUTION_GFWL, L"GFWL"),
    };
    int distribution = DISTRIBUTION_UNKNOWN;
    for (UINT i = 0; i < _countof(s_distributions); ++i) {
        if (_wcsicmp(name, s_distributions[i].second) == 0) {
            distribution = s_distributions[i].first;
            break;
        }
    }
}

struct ModuleEntry {
    const ModuleInfo* module;
    BOOL enabled;
};

// Registers the engine modules of this application. The last two modules are
// only used by the Steam build.
// Original: Flight.exe 0x00402220
// FUNCTION: FLIGHT 0x00402220
static HRESULT RegisterModules(IModuleRegistrar* registrar)
{
    HRESULT hr = S_OK;
    ApplyPlatformOverride();

    const ModuleEntry modules[] = {
        { &g_moduleInfo_01187c78, TRUE },
        { &g_moduleInfo_01187ff4, TRUE },
        { &g_moduleInfo_01187f78, TRUE },
        { &g_moduleInfo_01187f9c, TRUE },
        { &g_moduleInfo_01188bdc, TRUE },
        { &g_moduleInfo_01188c6c, TRUE },
        { &g_moduleInfo_0118fb14, TRUE },
        { &g_moduleInfo_01188454, TRUE },
        { &g_moduleInfo_01188264, TRUE },
        { &g_moduleInfo_01187c44, TRUE },
        { &g_moduleInfo_01187ef8, TRUE },
        { &g_moduleInfo_01187f14, TRUE },
        { &g_moduleInfo_01187f30, TRUE },
        { &g_moduleInfo_0118915c, TRUE },
        { &g_moduleInfo_011895ec, TRUE },
        { &g_moduleInfo_01191c70, TRUE },
        { &g_moduleInfo_0118fba0, TRUE },
        { &g_moduleInfo_01189270, TRUE },
        { &g_moduleInfo_0119241c, TRUE },
        { &g_moduleInfo_0118ac8c, TRUE },
        { &g_moduleInfo_0118f3b8, TRUE },
        { &g_moduleInfo_01189420, TRUE },
        { &g_moduleInfo_01191ee0, TRUE },
        { &g_moduleInfo_011892cc, TRUE },
        { &g_moduleInfo_01187ba8, TRUE },
        { &g_moduleInfo_01187d68, TRUE },
        { &g_moduleInfo_0118e5c0, TRUE },
        { &g_moduleInfo_01188490, TRUE },
        { &g_moduleInfo_011886b8, TRUE },
        { &g_moduleInfo_0118910c, TRUE },
        { &g_moduleInfo_01189140, TRUE },
        { &g_moduleInfo_01189178, TRUE },
        { &g_moduleInfo_0118bf38, TRUE },
        { &g_moduleInfo_0118af40, TRUE },
        { &g_moduleInfo_0118b2ac, TRUE },
        { &g_moduleInfo_0118e09c, TRUE },
        { &g_moduleInfo_0118e148, TRUE },
        { &g_moduleInfo_0118f9fc, TRUE },
        { &g_moduleInfo_0118fd5c, TRUE },
        { &g_moduleInfo_01191c4c, TRUE },
        { &g_moduleInfo_01192170, TRUE },
        { &g_moduleInfo_01191f24, TRUE },
        { &g_moduleInfo_01188c98, TRUE },
        { &g_moduleInfo_011905c0, TRUE },
        { &g_moduleInfo_0118f35c, TRUE },
        { &g_moduleInfo_0118808c, TRUE },
        { &g_moduleInfo_01188010, TRUE },
        { &g_moduleInfo_01188100, TRUE },
        { &g_moduleInfo_0118817c, TRUE },
        { &g_moduleInfo_0118812c, TRUE },
        { &g_moduleInfo_011881a0, TRUE },
        { &g_moduleInfo_011880d4, TRUE },
        { &g_moduleInfo_011880a8, TRUE },
        { &g_moduleInfo_0118df40, TRUE },
        { &g_moduleInfo_01191c30, TRUE },
        { &g_moduleInfo_011918bc, TRUE },
        { &g_moduleInfo_01189520, TRUE },
        { &g_moduleInfo_0118fbd0, TRUE },
        { &g_moduleInfo_0118df80, TRUE },
        { &g_moduleInfo_01192f88, TRUE },
        { &g_moduleInfo_0118803c, TRUE },
        { &g_moduleInfo_01192bcc, TRUE },
        { &g_moduleInfo_01188068, TRUE },
        { &g_moduleInfo_01187fc8, TRUE },
        { &g_moduleInfo_01188298, TRUE },
        { &g_moduleInfo_01188248, TRUE },
        { &g_moduleInfo_0118fbec, GetPlatform() == DISTRIBUTION_STEAM },
        { &g_moduleInfo_0118fc08, GetPlatform() == DISTRIBUTION_STEAM },
    };

    for (UINT i = 0; i < _countof(modules); ++i) {
        if (modules[i].enabled) {
            hr = registrar->RegisterModule(modules[i].module);
            if (FAILED(hr)) {
                break;
            }
        }
    }
    return hr;
}
