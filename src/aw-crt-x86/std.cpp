#include "exception.hpp"

namespace stdext { class exception; }
namespace {
[[noreturn]] void fail(const char* message) {
    aw_cxx_exception(message);
    // ErrorHandler terminates the process.
#if defined(_MSC_VER)
    __assume(0);
#else
    __builtin_unreachable();
#endif
}
}

namespace std {
void __cdecl _EmptyRaiseHandler(const stdext::exception&) {}
[[noreturn]] void __cdecl _Xbad_alloc() { fail("bad_alloc"); }
[[noreturn]] void __cdecl _Xlength_error(const char* message) { fail(message); }
[[noreturn]] void __cdecl _Xout_of_range(const char* message) { fail(message); }
}

extern "C" {
int _errno_val;
int* __cdecl _errno() { return &_errno_val; }
void __cdecl _invalid_parameter_noinfo() { fail("_invalid_parameter_noinfo"); }
[[noreturn]] void __cdecl _invoke_watson(const wchar_t*, const wchar_t*, const wchar_t*, unsigned int, unsigned int) {
    fail("invoke_watson");
}
}
