#ifndef FLIGHT_FLIGHTAPP_H
#define FLIGHT_FLIGHTAPP_H

#include <afxwin.h>
#include <malloc.h>

// Application object of Flight.exe.
// Layout: CWinApp occupies 0x00-0xb7 (MFC 10, Unicode, shared DLL).
// VTABLE: FLIGHT 0x0100d708
// SIZE 0xc4 (at least; members past 0xc0 not yet observed)
class FlightApp : public CWinApp {
public:
    FlightApp();
    virtual ~FlightApp(); // vtable+0x04

    // The scalar deleting destructor (0x004015b0) releases the object with
    // _aligned_free, so the class (or a base it shares with other engine
    // classes) provides aligned allocation operators.
    static void* operator new(size_t size) { return _aligned_malloc(size, 16); }
    static void operator delete(void* p) { _aligned_free(p); }

    virtual BOOL InitInstance(); // vtable+0x58
    virtual int Run();           // vtable+0x5c
    virtual int ExitInstance();  // vtable+0x70

private:
    HANDLE m_hInstanceEvent; // 0xb8, named event "FLIGHTMAIN"
    void* m_unkBC;           // 0xbc, released in the destructor
    void* m_unkC0;           // 0xc0

    DECLARE_MESSAGE_MAP()
};

extern FlightApp theApp;

#endif // FLIGHT_FLIGHTAPP_H
