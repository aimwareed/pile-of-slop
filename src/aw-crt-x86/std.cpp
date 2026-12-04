#include "exception.hpp"
#include <new>

namespace stdext { class exception; }

namespace std {
void __cdecl _EmptyRaiseHandler(const stdext::exception&) {}
void (__cdecl* _Raise_handler)(const stdext::exception&) = _EmptyRaiseHandler;
const nothrow_t nothrow{};
[[noreturn]] void __cdecl _Xbad_alloc() { aw_cxx_exception("bad_alloc"); }
[[noreturn]] void __cdecl _Xlength_error(const char* message) { aw_cxx_exception(message); }
[[noreturn]] void __cdecl _Xout_of_range(const char* message) { aw_cxx_exception(message); }
}

extern "C" {
int _errno_val;
int* __cdecl _errno() { return &_errno_val; }
void __cdecl _invalid_parameter_noinfo() { aw_cxx_exception("_invalid_parameter_noinfo"); }
[[noreturn]] void __cdecl _invoke_watson(const wchar_t*, const wchar_t*, const wchar_t*, unsigned int, unsigned int) {
    aw_cxx_exception("invoke_watson");
}
}
