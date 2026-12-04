// Each symbol is one null x86 pointer. The linker orders .CRT subsections
// by their suffix, placing compiler-generated callbacks between the bounds.
using CInitializer = int (__cdecl*)();
using CxxInitializer = void (__cdecl*)();

#ifdef _MSC_VER
#pragma section(".CRT$XCA", read)
#pragma section(".CRT$XCZ", read)
#pragma section(".CRT$XIA", read)
#pragma section(".CRT$XIZ", read)
#pragma section(".CRT$XPA", read)
#pragma section(".CRT$XPZ", read)
#pragma section(".CRT$XTA", read)
#pragma section(".CRT$XTZ", read)
#define AW_CRT_SLOT(name) __declspec(allocate(name))
#else
#define AW_CRT_SLOT(name) __attribute__((section(name), used))
#endif

extern "C" {
AW_CRT_SLOT(".CRT$XCA") extern CxxInitializer const __xc_a[] = {nullptr};
AW_CRT_SLOT(".CRT$XCZ") extern CxxInitializer const __xc_z[] = {nullptr};
AW_CRT_SLOT(".CRT$XIA") extern CInitializer const __xi_a[] = {nullptr};
AW_CRT_SLOT(".CRT$XIZ") extern CInitializer const __xi_z[] = {nullptr};
AW_CRT_SLOT(".CRT$XPA") extern CxxInitializer const __xp_a[] = {nullptr};
AW_CRT_SLOT(".CRT$XPZ") extern CxxInitializer const __xp_z[] = {nullptr};
AW_CRT_SLOT(".CRT$XTA") extern CxxInitializer const __xt_a[] = {nullptr};
AW_CRT_SLOT(".CRT$XTZ") extern CxxInitializer const __xt_z[] = {nullptr};
}
