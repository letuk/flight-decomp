#ifndef ENGINE_MODULES_H
#define ENGINE_MODULES_H

#include <windows.h>

// Static description of an engine module (contents not yet analyzed).
struct ModuleInfo;

// Receives module descriptions during engine start-up (reconstructed name).
class IModuleRegistrar {
public:
    virtual void Slot00() = 0;
    virtual void Slot01() = 0;
    virtual void Slot02() = 0;
    virtual void Slot03() = 0;
    virtual HRESULT RegisterModule(const ModuleInfo* module) = 0; // vtable+0x10
};

// Distribution platform of this build.
enum Distribution {
    DISTRIBUTION_UNKNOWN = 0,
    DISTRIBUTION_GFWL = 0x81,
    DISTRIBUTION_STEAM = 0x82
};

extern int g_platform;      // Flight.exe 0x01480824
void DetectPlatform();      // Flight.exe 0x0046e940

inline int GetPlatform()
{
    if (g_platform == DISTRIBUTION_UNKNOWN) {
        DetectPlatform();
    }
    return g_platform;
}

#endif // ENGINE_MODULES_H
