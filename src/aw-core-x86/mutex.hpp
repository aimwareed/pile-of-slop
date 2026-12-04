#pragma once

namespace aw {

class Mutex {
public:
    Mutex() = default;
    ~Mutex() = default;

    void Lock(int timeoutMs = 0x7FFFFFFF) volatile;
    bool TryLock() volatile;
    void Unlock() volatile;

protected:
    void Lock(int ownerThreadId, int timeoutMs) volatile;

private:
    friend class MutexLock;
    volatile long m_ownerThreadId = 0;
    int m_recursionCount = 0;
};

class MutexLock {
public:
    explicit MutexLock(Mutex& mutex);
    ~MutexLock();

    MutexLock(const MutexLock&) = delete;
    MutexLock& operator=(const MutexLock&) = delete;

private:
    Mutex& m_mutex;
};

} // namespace aw
