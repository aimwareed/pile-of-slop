#pragma once

extern "C" void __cdecl aw_cxx_exception(const char* message);

namespace std {
[[noreturn]] void __cdecl _Xbad_alloc();
}
