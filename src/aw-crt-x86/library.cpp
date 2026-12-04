#include "library.h"
#include "../aw-core-x86/string.hpp"

#include <cwchar>
#include <winternl.h>

extern "C" {
__declspec(dllimport) NTSTATUS NTAPI LdrLoadDll(PWSTR, PULONG, PUNICODE_STRING, PHANDLE);
__declspec(dllimport) NTSTATUS NTAPI LdrUnloadDll(HANDLE);
}

HMODULE WINAPI aw_LoadLibraryExA(LPCSTR filename, HANDLE, DWORD) {
    auto wide = aw::UTF8ToUTF16(filename);
    UNICODE_STRING name;
    name.Buffer = wide.data();
    name.Length = static_cast<USHORT>(std::wcslen(name.Buffer) * sizeof(WCHAR));
    name.MaximumLength = static_cast<USHORT>(name.Length + sizeof(WCHAR));
    HANDLE module = nullptr;
    return LdrLoadDll(nullptr, nullptr, &name, &module) >= 0 ? static_cast<HMODULE>(module) : nullptr;
}

BOOL WINAPI aw_FreeLibrary(HMODULE module) {
    return LdrUnloadDll(module) >= 0;
}
