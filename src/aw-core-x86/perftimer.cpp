#include "perftimer.hpp"
#include "loaderdata.hpp"
#include "noconstruct.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace aw {

uint64_t PerfTimer::s_counterFrequency = 1;

PerfTimer::PerfTimer() {
    m_start = GetCounter();
}

uint64_t PerfTimer::GetCounter() {
    LARGE_INTEGER count{};
    QueryPerformanceCounter(&count);
    return static_cast<uint64_t>(count.QuadPart);
}

double PerfTimer::GetElapsedSeconds() {
    const uint64_t now = GetCounter();
    return static_cast<double>(now - m_start) / static_cast<double>(s_counterFrequency);
}

void PerfTimer::Start(uint64_t counter) {
    m_start = counter;
}

void PerfTimer::StaticInit() {
    LARGE_INTEGER freq{};
    QueryPerformanceFrequency(&freq);
    s_counterFrequency = static_cast<uint64_t>(freq.QuadPart);
    GetLoaderData();
    GetGlobal().Start(GetCounter());
}

PerfTimer& PerfTimer::GetGlobal() {
    static constinit NoConstruct<PerfTimer> global{PerfTimer(0)};
    return global.value;
}

PerfTimer& GetGlobalTimer() {
    return PerfTimer::GetGlobal();
}

double GetRealTime() {
    return GetGlobalTimer().GetElapsedSeconds();
}

} // namespace aw
