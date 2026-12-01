#ifndef ENGINE_SERVICES_H
#define ENGINE_SERVICES_H

#include <windows.h>
#include <unknwn.h>

// Service registry (reconstructed name). A COM object (IUnknown methods are
// __stdcall) whose own methods are __thiscall C++ virtuals: Shutdown at slot 7,
// QueryService at slot 8. The services it hands out follow the same pattern.
class IServiceRegistry : public IUnknown {
public:
    virtual void Slot03() = 0;
    virtual void Slot04() = 0;
    virtual void Slot05() = 0;
    virtual void Slot06() = 0;
    virtual void Shutdown() = 0;                                                   // vtable+0x1c
    virtual HRESULT QueryService(REFGUID service, REFIID iid, void** object) = 0; // vtable+0x20
};

extern IServiceRegistry* g_serviceRegistry;

// Queries the service registered under the interface's own GUID.
// Out-of-line instantiations: Flight.exe 0x00402740, 0x00402770, 0x004027a0.
template <class T>
inline HRESULT GetService(T** object)
{
    if (g_serviceRegistry == NULL) {
        return E_FAIL;
    }
    return g_serviceRegistry->QueryService(__uuidof(T), __uuidof(T), reinterpret_cast<void**>(object));
}

// Queries an interface of a service registered under a separate service GUID.
template <class T>
inline HRESULT GetService(REFGUID service, T** object)
{
    if (g_serviceRegistry == NULL) {
        return E_FAIL;
    }
    return g_serviceRegistry->QueryService(service, __uuidof(T), reinterpret_cast<void**>(object));
}

#endif // ENGINE_SERVICES_H
