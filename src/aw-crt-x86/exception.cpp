#include "exception.hpp"

namespace aw { void ErrorHandler(const char* message); }

extern "C" void __cdecl aw_cxx_exception(const char* message) {
    aw::ErrorHandler(message ? message : "Exception");
}
