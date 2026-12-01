#include "FlightApp.h"

// The application object. Its constructor is inlined into the dynamic
// initializer at 0x00401540.
// GLOBAL: FLIGHT 0x014852d0
FlightApp theApp;

// The macro generates FlightApp::GetMessageMap, so the marker names it explicitly.
// Original: Flight.exe 0x00401530
// FUNCTION: FLIGHT 0x00401530
// FlightApp::GetMessageMap
BEGIN_MESSAGE_MAP(FlightApp, CWinApp)
END_MESSAGE_MAP()

// Original: Flight.exe 0x00401540 (inlined into `dynamic initializer for 'theApp'`)
// The named event works as a single-instance marker: if another process
// already created it, the handle is dropped.
FlightApp::FlightApp()
    : CWinApp(NULL), m_hInstanceEvent(NULL), m_unkBC(NULL), m_unkC0(NULL)
{
    m_hInstanceEvent = ::CreateEventW(NULL, FALSE, FALSE, L"FLIGHTMAIN");
    if (::GetLastError() == ERROR_ALREADY_EXISTS) {
        ::CloseHandle(m_hInstanceEvent);
        m_hInstanceEvent = NULL;
    }
}

// Original: Flight.exe 0x004015e0 (body not yet reconstructed)
// Closes m_hInstanceEvent, then performs cleanup for m_unkBC that builds a
// 0x400 character buffer from GetCommandLineW().
FlightApp::~FlightApp()
{
    if (m_hInstanceEvent != NULL) {
        ::CloseHandle(m_hInstanceEvent);
        m_hInstanceEvent = NULL;
    }
}

// Original: Flight.exe 0x004018e0 (body not yet reconstructed)
BOOL FlightApp::InitInstance()
{
    return CWinApp::InitInstance();
}

// Original: Flight.exe 0x00401e60 (body not yet reconstructed)
int FlightApp::Run()
{
    return CWinApp::Run();
}

// Original: Flight.exe 0x00401750 (body not yet reconstructed)
int FlightApp::ExitInstance()
{
    return CWinApp::ExitInstance();
}
