#pragma once
#include <cstdint>

struct _UNICODE_STRING;

namespace aw {

struct SpoofContext {
    void* continuation = nullptr;
    void* returnAddress = nullptr;
    std::uintptr_t savedEbx = 0;
};

class SpoofImport {
public:
    SpoofImport(unsigned int moduleHash, unsigned int exportHash);

    long __stdcall Call(void* argument);
    long __stdcall Call(const wchar_t* searchPath, unsigned long* flags,
                        const _UNICODE_STRING* moduleName, void** moduleHandle);

    void* target = nullptr;
    void* gadget = nullptr;
};

}
