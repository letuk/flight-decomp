#ifndef ENGINE_CONFIG_H
#define ENGINE_CONFIG_H

#include <windows.h>
#include <map>
#include <vector>

// Engine configuration store (reconstructed names). Settings are addressed by
// a numeric id; the map yields the index of the setting's record.

struct ConfigKey {
    int recordIndex;
};

// One configuration record (0x2b0 bytes). Only the fields read by
// FlightApp.cpp are known.
struct ConfigRecord {
    BYTE unk000[0x84];
    int valueType;        // 0x084, 1 = string
    BYTE unk088[0x18];
    wchar_t value[256];   // 0x0a0
    BYTE unk2a0[0x08];
    int unk2a8;           // 0x2a8, must be non-zero for the value to apply
    int unk2ac;           // 0x2ac, must be non-zero for the value to apply
};

static_assert(sizeof(ConfigRecord) == 0x2b0, "ConfigRecord size");

enum ConfigId {
    CONFIG_DISTRIBUTION = 0x1e
};

extern std::map<int, ConfigKey*> g_configKeys;      // Flight.exe 0x01489630
extern std::vector<ConfigRecord> g_configRecords;   // Flight.exe 0x01489620

#endif // ENGINE_CONFIG_H
