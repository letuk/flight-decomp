#ifndef ENGINE_LOCALIZATION_H
#define ENGINE_LOCALIZATION_H

#include <windows.h>
#include <unknwn.h>

// Localized string table (reconstructed name). COM object; GetString is a
// __thiscall virtual at slot 3.
class ILocalizedStrings : public IUnknown {
public:
    virtual const wchar_t* GetString(const wchar_t* id) = 0; // vtable+0x0c
};

extern ILocalizedStrings* g_localizedStrings; // Flight.exe 0x01485c30

#endif // ENGINE_LOCALIZATION_H
