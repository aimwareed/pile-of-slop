#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif
HMODULE WINAPI aw_LoadLibraryExA(LPCSTR filename, HANDLE file, DWORD flags);
BOOL WINAPI aw_FreeLibrary(HMODULE module);
#ifdef __cplusplus
}
#endif
