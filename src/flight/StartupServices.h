#ifndef FLIGHT_STARTUPSERVICES_H
#define FLIGHT_STARTUPSERVICES_H

#include <windows.h>
#include <unknwn.h>

// Interfaces used by FlightApp. GUIDs are the ones the original passes to the
// service registry; interface names and roles are reconstructions. Methods
// beyond IUnknown are __thiscall C++ virtuals. Unused slots are placeholders.

// Native window of the engine.
class IEngineWindow {
public:
    virtual HWND GetHandle() = 0; // vtable+0x00
};

struct __declspec(uuid("ff029243-e8ed-3f91-fa16-5545516dde27")) IMainLoopClient : public IUnknown {
};

// Service GUID under which the main loop client is registered.
extern "C" const GUID SID_MainLoopClient; // {04d8c0d1-e115-c6d5-c7f2-c3948ba558f0}

// Owns the main window and runs the engine main loop.
struct __declspec(uuid("94f94cb4-6aad-1da6-cec5-9a66ade1f062")) IMainWindowHost : public IUnknown {
    virtual void RunMainLoop(IMainLoopClient* client) = 0; // vtable+0x0c
    virtual void Slot04() = 0;
    virtual void Slot05() = 0;
    virtual void Slot06() = 0;
    virtual void Slot07() = 0;
    virtual void Slot08() = 0;
    virtual IEngineWindow* GetWindow() = 0;                // vtable+0x24
};

// Decides whether start-up may continue (S_OK = stop and Reject()).
struct __declspec(uuid("14efc064-6e06-4f8f-bb88-d21327005b43")) IStartupGate : public IUnknown {
    virtual void Reject() = 0;   // vtable+0x0c
    virtual HRESULT Check() = 0; // vtable+0x10
};

struct __declspec(uuid("31c031e7-5f60-4a62-88ba-77c803cd40f6")) IGameStateService : public IUnknown {
    virtual void Slot03() = 0;
    virtual void Slot04() = 0;
    virtual int GetState() = 0;  // vtable+0x14
    virtual void Slot06() = 0;
    virtual void Slot07() = 0;
    virtual void Slot08() = 0;
    virtual void Slot09() = 0;
    virtual void Slot10() = 0;
    virtual void Slot11() = 0;
    virtual void Slot12() = 0;
    virtual void Slot13() = 0;
    virtual void Slot14() = 0;
    virtual void Slot15() = 0;
    virtual void Slot16() = 0;
    virtual void Slot17() = 0;
    virtual void Slot18() = 0;
    virtual void Slot19() = 0;
    virtual void Slot20() = 0;
    virtual void Slot21() = 0;
    virtual void Slot22() = 0;
    virtual void Slot23() = 0;
    virtual void Slot24() = 0;
    virtual void Slot25() = 0;
    virtual void Slot26() = 0;
    virtual void Slot27() = 0;
    virtual void Slot28() = 0;
    virtual void Slot29() = 0;
    virtual void Slot30() = 0;
    virtual void Slot31() = 0;
    virtual void Slot32() = 0;   // vtable+0x80, called when GetState() == 1 and no online service
};

struct __declspec(uuid("2ed63761-f6a8-4108-8f3b-92de08ef8ba4")) IOnlineService : public IUnknown {
};

// Object behind Flight.exe 0x014838bc (only slot 10 is used here).
class IEngineObject {
public:
    virtual void Slot00() = 0;
    virtual void Slot01() = 0;
    virtual void Slot02() = 0;
    virtual void Slot03() = 0;
    virtual void Slot04() = 0;
    virtual void Slot05() = 0;
    virtual void Slot06() = 0;
    virtual void Slot07() = 0;
    virtual void Slot08() = 0;
    virtual void Slot09() = 0;
    virtual void Slot10() = 0; // vtable+0x28
};

// Localized string table (Flight.exe 0x01485c30).
class ILocalizedStrings {
public:
    virtual void Slot00() = 0;
    virtual void Slot01() = 0;
    virtual void Slot02() = 0;
    virtual const wchar_t* GetString(const wchar_t* id) = 0; // vtable+0x0c
};

#endif // FLIGHT_STARTUPSERVICES_H
