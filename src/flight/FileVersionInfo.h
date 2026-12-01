#ifndef FLIGHT_FILEVERSIONINFO_H
#define FLIGHT_FILEVERSIONINFO_H

#include <windows.h>
#include <malloc.h>

// Reads the VERSIONINFO resource of a module (reconstructed name).
// Layout (0x0c bytes) taken from the stack object in FlightApp::InitInstance.
class FileVersionInfo {
public:
    FileVersionInfo() : m_data(NULL), m_translations(NULL), m_translationCount(0) {}
    ~FileVersionInfo() { Clear(); }

    void Clear()
    {
        if (m_data != NULL) {
            _aligned_free(m_data);
        }
        m_data = NULL;
        m_translations = NULL;
        m_translationCount = 0;
    }

    void LoadFromCurrentModule();
    void Load(const wchar_t* path);

    // Both read dwFileVersionMS/LS of VS_FIXEDFILEINFO. The binary contains two
    // separate bodies (0x00401090 and 0x00401110) with identical semantics.
    BOOL GetFileVersion(UINT* major, UINT* minor, UINT* build, UINT* revision) const;
    BOOL GetVersion(UINT* major, UINT* minor, UINT* build, UINT* revision) const;

    // "major.minor.build.revision", or "?.?.?.?" if unavailable.
    BOOL GetFileVersionString(wchar_t* buffer) const; // buffer of VERSION_STRING_LENGTH
    BOOL GetProductName(wchar_t* buffer) const;       // buffer of PRODUCT_NAME_LENGTH

    enum {
        VERSION_STRING_LENGTH = 32,
        PRODUCT_NAME_LENGTH = 128
    };

private:
    struct LangAndCodePage {
        WORD language;
        WORD codePage;
    };

    void* m_data;                     // 0x00, GetFileVersionInfoW block
    LangAndCodePage* m_translations;  // 0x04, \VarFileInfo\Translation
    UINT m_translationCount;          // 0x08
};

#endif // FLIGHT_FILEVERSIONINFO_H
