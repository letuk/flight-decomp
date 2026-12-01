#ifndef ENGINE_ETWTRACE_H
#define ENGINE_ETWTRACE_H

#include <windows.h>
#include <evntprov.h>
#include <vector>

// Receiver of a traced activity (reconstructed name).
class ITraceSink {
public:
    virtual void Begin() = 0;  // vtable+0x00, start-up begin
    virtual void End() = 0;    // vtable+0x04, start-up end
    virtual void Signal() = 0; // vtable+0x08, used for the shutdown event
};

// A traced activity: the sink and the event descriptor it reports.
// Returned by value in EDX:EAX.
struct TraceEvent {
    ITraceSink* sink;
    const EVENT_DESCRIPTOR* descriptor;
};

// ETW event descriptors of a trace category (start, stop, third event).
struct TraceDescriptors {
    const EVENT_DESCRIPTOR* start;
    const EVENT_DESCRIPTOR* stop;
    const EVENT_DESCRIPTOR* mark;
};

// Arguments for EtwProvider::m_createEvent, passed by value (0x18 bytes).
struct TraceEventInfo {
    const wchar_t* name;          // 0x00
    const wchar_t* category;      // 0x04
    void* context;                // 0x08, &EtwProvider::m_context
    TraceDescriptors descriptors; // 0x0c
};

typedef TraceEvent (*CreateTraceEventFn)(TraceEventInfo info);

// ETW provider of the engine (reconstructed name, 0x2c8 bytes). Created
// lazily by the first trace event, deleted in FlightApp::ExitInstance after
// the final event. Only the members used by FlightApp.cpp are known.
class EtwProvider {
public:
    EtwProvider();          // Flight.exe 0x0044fb50
    virtual ~EtwProvider();

    // mc.exe-style level/keyword filter (Flight.exe 0x00450210).
    // LTCG passes `this` in EAX and the descriptor in EDX.
    BOOL IsEnabled(const EVENT_DESCRIPTOR* descriptor) const;

    BYTE m_context[8];                 // 0x004
    void* m_enableInfo;                // 0x00c, level and keyword masks
    BYTE m_unk010[0x2c];               // 0x010
    CreateTraceEventFn m_createEvent;  // 0x03c
    BYTE m_unk040[0x218];              // 0x040
    std::vector<TraceEvent> m_events;  // 0x258, push_back is Flight.exe 0x0043ff80
    BYTE m_unk268[0x60];               // 0x268 (VS2010 std::vector is 16 bytes)
};

static_assert(sizeof(EtwProvider) == 0x2c8, "EtwProvider size");

extern EtwProvider* g_etwProvider;                       // Flight.exe 0x014938e8
extern const TraceDescriptors g_loadingTraceDescriptors; // Flight.exe 0x0103ef00

extern TraceEvent g_startupTrace;  // Flight.exe 0x01485244, "Boot"
extern TraceEvent g_shutdownTrace; // Flight.exe 0x0148524c, "AppShutdown"

inline BOOL IsTraceEnabled(const TraceEvent& event)
{
    return event.sink != NULL && g_etwProvider->IsEnabled(event.descriptor);
}

#endif // ENGINE_ETWTRACE_H
