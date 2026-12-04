#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif
LPVOID WINAPI aw_VirtualAlloc(LPVOID address, SIZE_T size, DWORD allocationType, DWORD protection);
BOOL WINAPI aw_VirtualFree(LPVOID address, SIZE_T size, DWORD freeType);
BOOL WINAPI aw_VirtualProtect(LPVOID address, SIZE_T size, DWORD protection, PDWORD oldProtection);
SIZE_T WINAPI aw_VirtualQuery(LPCVOID address, PMEMORY_BASIC_INFORMATION info, SIZE_T size);
#ifdef __cplusplus
}
#endif
