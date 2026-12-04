#pragma once

#include <cstdint>

struct _LDR_DATA_TABLE_ENTRY;

namespace aw {

class ProcessModuleInfo {
public:
    bool Init(unsigned int nameHash, bool wait, bool required);
    bool InitFromBase(unsigned int base, bool required);
    bool InitSections(unsigned int base, bool required);
    bool IsAddressValid(unsigned int addr) const;

    unsigned int base = 0;
    unsigned int size = 0;
    unsigned int textStart = 0;
    unsigned int textSize = 0;
    unsigned int rdataStart = 0;
    unsigned int rdataSize = 0;
    unsigned int dataStart = 0;
    unsigned int dataSize = 0;
};

ProcessModuleInfo& GetCachedModuleInfo(unsigned int nameHash);
void EnumPebModuleEntries(bool (*callback)(_LDR_DATA_TABLE_ENTRY*, void*), void* userData);
unsigned int GetModuleBase(unsigned int nameHash, bool wait, bool required);
unsigned int GetModuleSize(unsigned int base);
bool GetModuleSection(unsigned int base, unsigned int nameHash, unsigned int* outStart, unsigned int* outSize, bool required);
unsigned int GetModuleExport(unsigned int base, unsigned int nameHash, bool required);

} // namespace aw
