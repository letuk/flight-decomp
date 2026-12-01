#ifndef ENGINE_ETWTRACE_H
#define ENGINE_ETWTRACE_H

#include <windows.h>
#include <evntprov.h>

// ETW provider of the engine (reconstructed name). Created lazily, deleted in
// FlightApp::ExitInstance after the final event.
class EtwProvider {
public:
    virtual ~EtwProvider();

    // mc.exe-style level/keyword filter (Flight.exe 0x00450210).
    // LTCG passes `this` in EAX and the descriptor in EDX.
    BOOL IsEnabled(const EVENT_DESCRIPTOR* descriptor) const;
};

extern EtwProvider* g_etwProvider;

// Receiver of a traced activity (reconstructed name).
class ITraceSink {
public:
    virtual void Begin() = 0;  // vtable+0x00, start-up begin
    virtual void End() = 0;    // vtable+0x04, start-up end
    virtual void Signal() = 0; // vtable+0x08, used for the shutdown event
};

// A traced activity: the sink and the event descriptor it reports.
struct TraceEvent {
    ITraceSink* sink;
    const EVENT_DESCRIPTOR* descriptor;
};

extern TraceEvent g_startupTrace;  // Flight.exe 0x01485244
extern TraceEvent g_shutdownTrace; // Flight.exe 0x0148524c

inline BOOL IsTraceEnabled(const TraceEvent& event)
{
    return event.sink != NULL && g_etwProvider->IsEnabled(event.descriptor);
}

#endif // ENGINE_ETWTRACE_H
