#include "clipboard.hpp"
#include "string.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <cstring>

namespace aw::nt {

bool CopyFromClipboard(std::string& outText) {
    if (IsClipboardFormatAvailable(CF_UNICODETEXT) && OpenClipboard(nullptr)) {
        HANDLE hData = GetClipboardData(CF_UNICODETEXT);
        if (hData) {
            const wchar_t* wstr = static_cast<const wchar_t*>(GlobalLock(hData));
            if (wstr) {
                outText = UTF16ToUTF8(std::wstring_view(wstr));
                GlobalUnlock(hData);
                CloseClipboard();
                return true;
            }
        }
        CloseClipboard();
    }
    outText.clear();
    return false;
}

bool CopyToClipboard(std::string_view text) {
    if (!OpenClipboard(nullptr)) {
        return false;
    }

    bool ok = false;
    EmptyClipboard();
    const std::wstring wide = UTF8ToUTF16(text);
    const size_t bytes = (wide.size() + 1) * sizeof(wchar_t);
    if (HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes)) {
        if (void* locked = GlobalLock(hMem)) {
            std::memcpy(locked, wide.c_str(), bytes);
            GlobalUnlock(hMem);
            SetClipboardData(CF_UNICODETEXT, hMem);
            ok = true;
        }
        GlobalFree(hMem);
    }
    CloseClipboard();
    return ok;
}

} // namespace aw::nt
