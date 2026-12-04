#include "thread.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <intrin.h>

namespace aw {

int ThreadCurrentId() {
    return static_cast<int>(GetCurrentThreadId());
}

int ThreadProcessId() {
    return static_cast<int>(GetCurrentProcessId());
}

bool ThreadInterlockedAssignIf(volatile long* target, long value, long comparand) {
    return _InterlockedCompareExchange(target, value, comparand) == comparand;
}

long ThreadInterlockedExchange(volatile long* target, long value) {
    return _InterlockedExchange(target, value);
}

void ThreadPause() {
    _mm_pause();
}

void ThreadSleep(int ms) {
    Sleep(static_cast<DWORD>(ms));
}

} // namespace aw
