#include "../aw-crt-x86/exception.hpp"
#include <fmt/core.h>

FMT_BEGIN_NAMESPACE
namespace detail {
void throw_format_error(const char*) {
    aw_cxx_exception(nullptr);
#if defined(_MSC_VER)
    __assume(0);
#else
    __builtin_unreachable();
#endif
}
} // namespace detail
FMT_END_NAMESPACE
