#include "FileVersionInfo.h"

#include <strsafe.h>

#include "../engine/Memory.h"

// Any code address inside Flight.exe identifies the module for
// GetModuleHandleExW. The original passes an empty function that the linker
// folded (/OPT:ICF) with other empty functions (0x00954b80).
static void ModuleAddressAnchor()
{
}

// Original: Flight.exe 0x004012a0
// FUNCTION: FLIGHT 0x004012a0
void FileVersionInfo::LoadFromCurrentModule()
{
    HMODULE module = NULL;
    wchar_t path[MAX_PATH] = L"";
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                       reinterpret_cast<LPCWSTR>(&ModuleAddressAnchor), &module);
    GetModuleFileNameW(module, path, MAX_PATH);
    Load(path);
}

// Original: Flight.exe 0x00401210
// FUNCTION: FLIGHT 0x00401210
void FileVersionInfo::Load(const wchar_t* path)
{
    DWORD handle;
    DWORD size = GetFileVersionInfoSizeW(path, &handle);
    if (size == 0) {
        return;
    }

    m_data = Mem_AllocZeroed(size);
    if (m_data != NULL && GetFileVersionInfoW(path, handle, size, m_data)) {
        UINT length;
        if (VerQueryValueW(m_data, L"\\VarFileInfo\\Translation",
                           reinterpret_cast<void**>(&m_translations), &length)) {
            m_translationCount = length / sizeof(LangAndCodePage);
        }
        return;
    }
    Clear();
}

// Original: Flight.exe 0x00401090
// FUNCTION: FLIGHT 0x00401090
BOOL FileVersionInfo::GetFileVersion(UINT* major, UINT* minor, UINT* build, UINT* revision) const
{
    *major = 0;
    *minor = 0;
    *build = 0;
    *revision = 0;
    if (m_data == NULL) {
        return FALSE;
    }

    VS_FIXEDFILEINFO* info = NULL;
    UINT length;
    VerQueryValueW(m_data, L"\\", reinterpret_cast<void**>(&info), &length);
    if (length == sizeof(VS_FIXEDFILEINFO) && info != NULL && info->dwSignature == VS_FFI_SIGNATURE) {
        *major = HIWORD(info->dwFileVersionMS);
        *minor = LOWORD(info->dwFileVersionMS);
        *build = HIWORD(info->dwFileVersionLS);
        *revision = LOWORD(info->dwFileVersionLS);
        return TRUE;
    }
    return FALSE;
}

// Original: Flight.exe 0x00401110
// FUNCTION: FLIGHT 0x00401110
BOOL FileVersionInfo::GetVersion(UINT* major, UINT* minor, UINT* build, UINT* revision) const
{
    *revision = 0;
    *build = 0;
    *minor = 0;
    *major = 0;
    if (m_data == NULL) {
        return FALSE;
    }

    VS_FIXEDFILEINFO* info = NULL;
    UINT length;
    VerQueryValueW(m_data, L"\\", reinterpret_cast<void**>(&info), &length);
    if (length == sizeof(VS_FIXEDFILEINFO) && info != NULL && info->dwSignature == VS_FFI_SIGNATURE) {
        *major = HIWORD(info->dwFileVersionMS);
        *minor = LOWORD(info->dwFileVersionMS);
        *build = HIWORD(info->dwFileVersionLS);
        *revision = LOWORD(info->dwFileVersionLS);
        return TRUE;
    }
    return FALSE;
}

// Original: Flight.exe 0x00401190
// FUNCTION: FLIGHT 0x00401190
BOOL FileVersionInfo::GetFileVersionString(wchar_t* buffer) const
{
    UINT major, minor, build, revision;
    if (GetFileVersion(&major, &minor, &build, &revision) &&
        SUCCEEDED(StringCchPrintfW(buffer, VERSION_STRING_LENGTH, L"%u.%u.%u.%u",
                                   major, minor, build, revision))) {
        return TRUE;
    }
    StringCchCopyW(buffer, VERSION_STRING_LENGTH, L"?.?.?.?");
    return FALSE;
}

// Original: Flight.exe 0x00401330
// FUNCTION: FLIGHT 0x00401330
BOOL FileVersionInfo::GetProductName(wchar_t* buffer) const
{
    UINT length = 0;
    for (UINT i = 0; i < m_translationCount; ++i) {
        wchar_t subBlock[50];
        if (StringCchPrintfW(subBlock, 50, L"\\StringFileInfo\\%04x%04x\\%s",
                             m_translations[i].language, m_translations[i].codePage,
                             L"ProductName") == S_OK) {
            void* value;
            if (VerQueryValueW(m_data, subBlock, &value, &length) &&
                StringCchCopyW(buffer, PRODUCT_NAME_LENGTH, static_cast<const wchar_t*>(value)) == S_OK) {
                return TRUE;
            }
        }
    }
    return FALSE;
}
