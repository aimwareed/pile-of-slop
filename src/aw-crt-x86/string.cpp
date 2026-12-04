#include <cstdarg>
#include <cstddef>

extern "C" long __cdecl strtol(const char*, char**, int);
extern "C" int __cdecl _vsnprintf_s(char*, std::size_t, std::size_t, const char*, std::va_list);

extern "C" long long __cdecl strtoll(const char* string, char** end, int radix) {
    // The mapped routine sign-extends the Win32 strtol result.
    return strtol(string, end, radix);
}
extern "C" int __cdecl vsnprintf_s(char* buffer, std::size_t capacity, std::size_t maxCount,
                                   const char* format, std::va_list args) {
    return _vsnprintf_s(buffer, capacity, maxCount, format, args);
}
