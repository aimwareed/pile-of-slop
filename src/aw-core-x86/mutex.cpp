#include "mutex.hpp"
#include "thread.hpp"

namespace aw {

void Mutex::Lock(int ownerThreadId, int timeoutMs) volatile {
    constexpr int stageLength = 0x2000;
    int spins = 0;
    while (m_ownerThreadId != ownerThreadId &&
           !ThreadInterlockedAssignIf(&m_ownerThreadId, ownerThreadId, 0)) {
        ThreadPause();
        if (timeoutMs == 0x7fffffff) continue;

        if (spins < stageLength) {
            ++spins;
        } else if (spins < 2 * stageLength) {
            if (spins % 1024 == 0) ThreadSleep(0);
            ++spins;
        } else if (timeoutMs != 0 && spins < 3 * stageLength) {
            ThreadSleep(0);
            ++spins;
        } else {
            ThreadSleep(timeoutMs);
        }
    }
    m_recursionCount = m_recursionCount + 1;
}

void Mutex::Lock(int timeoutMs) volatile {
    const int tid = ThreadCurrentId();
    if (m_ownerThreadId == tid || ThreadInterlockedAssignIf(&m_ownerThreadId, tid, 0)) {
        ++const_cast<int&>(m_recursionCount);
    } else {
        ThreadPause();
        Lock(tid, timeoutMs);
    }
}

void Mutex::Unlock() volatile {
    if (--const_cast<int&>(m_recursionCount) == 0) {
        ThreadInterlockedExchange(&m_ownerThreadId, 0);
    }
}

bool Mutex::TryLock() volatile {
    const int tid = ThreadCurrentId();
    if (m_ownerThreadId != tid && !ThreadInterlockedAssignIf(&m_ownerThreadId, tid, 0)) return false;
    ++const_cast<int&>(m_recursionCount);
    return true;
}

MutexLock::MutexLock(Mutex& mutex) : m_mutex(mutex) {
    m_mutex.Lock(0);
}

MutexLock::~MutexLock() {
    m_mutex.Unlock();
}

} // namespace aw
