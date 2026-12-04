#pragma once

namespace aw {

int ThreadCurrentId();
int ThreadProcessId();
bool ThreadInterlockedAssignIf(volatile long* target, long value, long comparand);
long ThreadInterlockedExchange(volatile long* target, long value);
void ThreadPause();
void ThreadSleep(int ms);

} // namespace aw
