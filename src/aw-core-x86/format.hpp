#pragma once

#include <fmt/format.h>
#include <cstddef>
#include <string>
#include <utility>

namespace aw {
template<class... Args>
std::string FormatString(fmt::format_string<Args...> format, Args&&... args) {
    return fmt::vformat(format, fmt::make_format_args(args...));
}

// The original returns the address of the terminating NUL, including after truncation.
template<class... Args>
char* FormatStringBufferN(char* buffer, unsigned int capacity, fmt::format_string<Args...> format, Args&&... args) {
    if (!capacity) return buffer;
    char* end = fmt::format_to_n(buffer, capacity, format, std::forward<Args>(args)...).out;
    if (end == buffer + capacity) --end;
    *end = '\0';
    return end;
}

template<std::size_t N, class... Args>
char* FormatStringBufferN(char (&buffer)[N], fmt::format_string<Args...> format, Args&&... args) {
    return FormatStringBufferN(buffer, N, format, std::forward<Args>(args)...);
}
} // namespace aw
