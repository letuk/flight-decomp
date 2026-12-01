#ifndef FLIGHT_FLIGHTAPP_H
#define FLIGHT_FLIGHTAPP_H

#include <afxwin.h>

// Application object of Flight.exe.
// Layout: CWinApp occupies 0x00-0xb7 (MFC 10, Unicode, shared DLL).
// VTABLE: FLIGHT 0x0100d708
// SIZE 0xc4
class FlightApp : public CWinApp {
public:
    FlightApp();
    virtual ~FlightApp(); // vtable+0x04

    virtual BOOL InitInstance(); // vtable+0x58
    virtual int Run();           // vtable+0x5c
    virtual int ExitInstance();  // vtable+0x70

private:
    HANDLE m_hInstanceEvent;  // 0xb8, named event "FLIGHTMAIN"
    BOOL m_restartOnExit;     // 0xbc, relaunch the game from the destructor
    BOOL m_disableAutoSignIn; // 0xc0, add /DisableAutoSignIn to the relaunch

    DECLARE_MESSAGE_MAP()
};

extern FlightApp theApp;

#endif // FLIGHT_FLIGHTAPP_H
