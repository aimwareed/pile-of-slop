#include "crtinit.hpp"

namespace aw { void ErrorHandler(const char* message); }

using CInitializer = int (__cdecl*)();
using CxxInitializer = void (__cdecl*)();
extern "C" {
extern CInitializer const __xi_a[], __xi_z[];
extern CxxInitializer const __xc_a[], __xc_z[];
}

#if defined(AW_HOSTED_CRT)
namespace {
bool constructorsRan;
void __cdecl MarkConstructorsRun() { constructorsRan = true; }
}

// The hosted Win32 CRT walks the same table before application startup.
// Put the marker after the compiler's .CRT$XCU constructor entries.
#if defined(_MSC_VER)
#pragma section(".CRT$XCY", read)
#pragma comment(linker, "/include:_aw_constructor_marker")
extern "C" __declspec(allocate(".CRT$XCY")) CxxInitializer const aw_constructor_marker = MarkConstructorsRun;
#else
__attribute__((section(".CRT$XCY"), used)) static CxxInitializer const aw_constructor_marker = MarkConstructorsRun;
#endif
#endif

namespace aw::crt {
void RunGlobalInitializers() {
#if defined(AW_HOSTED_CRT)
    if (constructorsRan) return;
#endif
    for (auto slot = __xi_a; slot != __xi_z; ++slot) {
        if (*slot && (*slot)() != 0) {
            ErrorHandler("Generic");
            break;
        }
    }
    for (auto slot = __xc_a; slot != __xc_z; ++slot) {
        if (*slot) (*slot)();
    }
}

void Initialize() { RunGlobalInitializers(); }
}
