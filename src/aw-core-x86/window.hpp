#pragma once

struct HWND__;
using HWND = HWND__*;

namespace aw::nt {

HWND GetProcessWindow(int processId, const wchar_t* className, const wchar_t* windowTitle);
int __stdcall GetProcessWindowEnumCallback(HWND hwnd, long lParam);
bool GetWindowScreenSize(HWND hwnd, int& outWidth, int& outHeight);

} // namespace aw::nt
