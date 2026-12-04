#include "exception.hpp"

namespace aw { void ErrorHandler(const char* message); }

extern "C" [[noreturn]] void __cdecl exit(int status);

extern "C" [[noreturn]] void __cdecl aw_cxx_exception(const char* message) {
    aw::ErrorHandler(message ? message : "Exception");
    exit(3);
}
