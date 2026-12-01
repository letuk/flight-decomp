// Reconstruction-only placeholders for code and data outside the reconstructed
// scope. They exist so the image links; none of them corresponds to original
// source. This file is compiled without /GL so that link-time code generation
// cannot inline these bodies or propagate their values into reconstructed code.
// Each definition names the Flight.exe address it stands in for.

#include <afxwin.h>
#include <gdiplus.h>
#include <evntprov.h>

#include "../engine/Application.h"
#include "../engine/Config.h"
#include "../engine/EtwTrace.h"
#include "../engine/Memory.h"
#include "../engine/Modules.h"
#include "../engine/Services.h"
#include "../engine/AppServices.h"

// Memory system (0x01484258, 0x0148425c, 0x01484260, 0x01484580, 0x00a59c20)
HANDLE g_memHeap = NULL;
void* g_memSystem = NULL;
LONG g_memRefCount = 0;
unsigned g_memFlags = 0;
void Mem_Init() {}

// Services, tracing, platform
IServiceRegistry* g_serviceRegistry = NULL;   // 0x01487360
EtwProvider* g_etwProvider = NULL;            // 0x014938e8
EtwProvider::EtwProvider() : m_enableInfo(NULL), m_createEvent(NULL) {} // 0x0044fb50
EtwProvider::~EtwProvider() {}
extern const TraceDescriptors g_loadingTraceDescriptors = { NULL, NULL, NULL }; // 0x0103ef00
BOOL EtwProvider::IsEnabled(const EVENT_DESCRIPTOR*) const { return FALSE; } // 0x00450210
int g_platform = 0;                           // 0x01480824
void DetectPlatform() {}                      // 0x0046e940
extern "C" const GUID SID_MainLoopClient =    // 0x0100d4fc
    { 0x04d8c0d1, 0xe115, 0xc6d5, { 0xc7, 0xf2, 0xc3, 0x94, 0x8b, 0xa5, 0x58, 0xf0 } };

// Configuration store (0x01489630, 0x01489620)
std::map<int, ConfigKey*> g_configKeys;
std::vector<ConfigRecord> g_configRecords;

// FlightApp collaborators
BOOL Game_Initialize() { return FALSE; } // 0x007a61e0
void Func_009e52e0() {}
void Func_009e53c0() {}
void Func_0071e910() {}
void Func_00ce9660() {}
void Func_00ce9f20() {}
void Func_00c6d2e0() {}
BOOL Func_00a56600(int) { return FALSE; }
void Func_00c6d030() {}
void Func_00c6d040() {}
void Func_00c6d050() {}
void Func_00c6d070() {}
void Func_00c6d0b0() {}
void Func_004a9fb0() {}

extern const BYTE g_data_01187618[] = { 0 };
ULONG_PTR g_gdiplusToken = 0;             // 0x014807c4
Gdiplus::Status g_gdiplusStatus = Gdiplus::Ok; // 0x01187504
BOOL g_restartRequested = FALSE;          // 0x01481654
BOOL g_unk01485198 = FALSE;
BOOL g_unk014850ec = FALSE;
IEngineObject* g_unk014838bc = NULL;
ILocalizedStrings* g_localizedStrings = NULL; // 0x01485c30

// Engine module descriptions registered by RegisterModules (0x00402220)
struct ModuleInfo { int unknown; };
extern const ModuleInfo g_moduleInfo_01187c78 = { 0 };
extern const ModuleInfo g_moduleInfo_01187ff4 = { 0 };
extern const ModuleInfo g_moduleInfo_01187f78 = { 0 };
extern const ModuleInfo g_moduleInfo_01187f9c = { 0 };
extern const ModuleInfo g_moduleInfo_01188bdc = { 0 };
extern const ModuleInfo g_moduleInfo_01188c6c = { 0 };
extern const ModuleInfo g_moduleInfo_0118fb14 = { 0 };
extern const ModuleInfo g_moduleInfo_01188454 = { 0 };
extern const ModuleInfo g_moduleInfo_01188264 = { 0 };
extern const ModuleInfo g_moduleInfo_01187c44 = { 0 };
extern const ModuleInfo g_moduleInfo_01187ef8 = { 0 };
extern const ModuleInfo g_moduleInfo_01187f14 = { 0 };
extern const ModuleInfo g_moduleInfo_01187f30 = { 0 };
extern const ModuleInfo g_moduleInfo_0118915c = { 0 };
extern const ModuleInfo g_moduleInfo_011895ec = { 0 };
extern const ModuleInfo g_moduleInfo_01191c70 = { 0 };
extern const ModuleInfo g_moduleInfo_0118fba0 = { 0 };
extern const ModuleInfo g_moduleInfo_01189270 = { 0 };
extern const ModuleInfo g_moduleInfo_0119241c = { 0 };
extern const ModuleInfo g_moduleInfo_0118ac8c = { 0 };
extern const ModuleInfo g_moduleInfo_0118f3b8 = { 0 };
extern const ModuleInfo g_moduleInfo_01189420 = { 0 };
extern const ModuleInfo g_moduleInfo_01191ee0 = { 0 };
extern const ModuleInfo g_moduleInfo_011892cc = { 0 };
extern const ModuleInfo g_moduleInfo_01187ba8 = { 0 };
extern const ModuleInfo g_moduleInfo_01187d68 = { 0 };
extern const ModuleInfo g_moduleInfo_0118e5c0 = { 0 };
extern const ModuleInfo g_moduleInfo_01188490 = { 0 };
extern const ModuleInfo g_moduleInfo_011886b8 = { 0 };
extern const ModuleInfo g_moduleInfo_0118910c = { 0 };
extern const ModuleInfo g_moduleInfo_01189140 = { 0 };
extern const ModuleInfo g_moduleInfo_01189178 = { 0 };
extern const ModuleInfo g_moduleInfo_0118bf38 = { 0 };
extern const ModuleInfo g_moduleInfo_0118af40 = { 0 };
extern const ModuleInfo g_moduleInfo_0118b2ac = { 0 };
extern const ModuleInfo g_moduleInfo_0118e09c = { 0 };
extern const ModuleInfo g_moduleInfo_0118e148 = { 0 };
extern const ModuleInfo g_moduleInfo_0118f9fc = { 0 };
extern const ModuleInfo g_moduleInfo_0118fd5c = { 0 };
extern const ModuleInfo g_moduleInfo_01191c4c = { 0 };
extern const ModuleInfo g_moduleInfo_01192170 = { 0 };
extern const ModuleInfo g_moduleInfo_01191f24 = { 0 };
extern const ModuleInfo g_moduleInfo_01188c98 = { 0 };
extern const ModuleInfo g_moduleInfo_011905c0 = { 0 };
extern const ModuleInfo g_moduleInfo_0118f35c = { 0 };
extern const ModuleInfo g_moduleInfo_0118808c = { 0 };
extern const ModuleInfo g_moduleInfo_01188010 = { 0 };
extern const ModuleInfo g_moduleInfo_01188100 = { 0 };
extern const ModuleInfo g_moduleInfo_0118817c = { 0 };
extern const ModuleInfo g_moduleInfo_0118812c = { 0 };
extern const ModuleInfo g_moduleInfo_011881a0 = { 0 };
extern const ModuleInfo g_moduleInfo_011880d4 = { 0 };
extern const ModuleInfo g_moduleInfo_011880a8 = { 0 };
extern const ModuleInfo g_moduleInfo_0118df40 = { 0 };
extern const ModuleInfo g_moduleInfo_01191c30 = { 0 };
extern const ModuleInfo g_moduleInfo_011918bc = { 0 };
extern const ModuleInfo g_moduleInfo_01189520 = { 0 };
extern const ModuleInfo g_moduleInfo_0118fbd0 = { 0 };
extern const ModuleInfo g_moduleInfo_0118df80 = { 0 };
extern const ModuleInfo g_moduleInfo_01192f88 = { 0 };
extern const ModuleInfo g_moduleInfo_0118803c = { 0 };
extern const ModuleInfo g_moduleInfo_01192bcc = { 0 };
extern const ModuleInfo g_moduleInfo_01188068 = { 0 };
extern const ModuleInfo g_moduleInfo_01187fc8 = { 0 };
extern const ModuleInfo g_moduleInfo_01188298 = { 0 };
extern const ModuleInfo g_moduleInfo_01188248 = { 0 };
extern const ModuleInfo g_moduleInfo_0118fbec = { 0 };
extern const ModuleInfo g_moduleInfo_0118fc08 = { 0 };

// Application start-up/shutdown collaborators (src/engine/Application.cpp)
void SetApplicationName(const wchar_t*) {}                 // 0x006f6960
void Func_00a55bb0(const void*, DWORD) {}
BOOL Application_Startup() { return FALSE; }                // 0x006f4640 (same original file)
void Log_Write(int, DWORD, DWORD, const wchar_t*) {}        // 0x0045a840
void Func_00c14d30() {}
void Func_00c0e260() {}
void Func_00c08d00() {}
void Func_006f6d10() {}
void Func_00722550() {}
struct ModuleRegistration;
void RegisterModuleInfo(const ModuleRegistration*) {}       // 0x00a5a4b0
extern const BYTE g_data_01401678[] = { 0 };
wchar_t g_applicationName[256];                             // 0x0117de00
void Func_0070a1f0() {}
struct WindowLoop;
void WindowLoop_Stop(WindowLoop*) {}                        // 0x0071fb50
HINSTANCE g_memInstance = NULL;                             // 0x01484264
DWORD g_unk0117e0d8 = 0;
UINT g_timerEvent = 0;                                      // 0x01481948
UINT g_timerPeriod = 0;                                     // 0x01481944
BOOL g_shuttingDown = FALSE;                                // 0x01481968
void (*g_shutdownHook)() = NULL;                            // 0x0148195c
BOOL g_shutdownHookEnabled = FALSE;                         // 0x0148196c
WORD g_unk01485a28 = 0;
HANDLE g_unk01485a24 = NULL;
PathBuffer g_pathBufferA;                                   // 0x0117e050
PathBuffer g_pathBufferB;                                   // 0x0117e098
PathBuffer g_pathBufferC;                                   // 0x0117e0b8
IShutdownListener* g_shutdownListeners = NULL;              // 0x014938ec
REGHANDLE g_etwRegistration = 0;                            // 0x01480818
