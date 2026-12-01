#ifndef ENGINE_APPLICATION_H
#define ENGINE_APPLICATION_H

#include <afxwin.h>
#include <malloc.h>

#include "Modules.h"

// Engine start-up interface between the host application (FlightApp) and the
// engine (reconstructed names; original file around Flight.exe 0x006f3ee0).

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
    HRESULT (*registerModules)(IModuleRegistrar* registrar);                            // 0x00
    HostCallback unk04;                                                                  // 0x04
    HostCallback unk08;                                                                  // 0x08
    MSG* (AFXAPI* getCurrentMessage)();                                                  // 0x0c
    int (*showMessageBox)(const wchar_t*, const wchar_t*, const wchar_t*, UINT, DWORD); // 0x10
    HostCallback unk14;                                                                  // 0x14
    HostCallback unk18;                                                                  // 0x18
    HostCallback unk1c;                                                                  // 0x1c
    HostCallback unk20;                                                                  // 0x20
    HostCallback unk24;                                                                  // 0x24
    HostCallback unk28;                                                                  // 0x28
    HostCallback unk2c;                                                                  // 0x2c
    HostCallback unk30;                                                                  // 0x30
};

// Engine-internal state touched by start-up and shutdown --------------------

// Clears a path buffer of the file system layer (Flight.exe 0x0117e050,
// 0x0117e098, 0x0117e0b8; layout partially known).
struct PathBuffer {
    DWORD length;     // 0x00
    DWORD capacity;   // 0x04
    BYTE unk08[0x10];
    void* data;       // 0x18

    void Free()
    {
        if (data != NULL) {
            _aligned_free(data);
            data = NULL;
        }
        length = 0;
        capacity = 0;
    }
};

// Linked list of objects notified at shutdown.
class IShutdownListener {
public:
    virtual void Slot00() = 0;
    virtual void OnShutdown() = 0; // vtable+0x04
    IShutdownListener* next;       // 0x04
};

BOOL Engine_Initialize(const AppDescriptor* app, const HostCallbacks* callbacks); // 0x006f4180
void Engine_Shutdown();                                                         // 0x006f4e40

#endif // ENGINE_APPLICATION_H
