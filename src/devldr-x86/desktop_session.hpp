#pragma once

#include <string>

namespace devldr {

void EnableDesktopDpiAwareness();
void RunDesktopSession();

// Called from the module setup callback before CommonInit is dispatched.
bool RegisterDesktopSession(std::wstring title, std::wstring className);

} // namespace devldr
