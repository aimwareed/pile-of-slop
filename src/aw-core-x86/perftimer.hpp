#pragma once

#include <cstdint>

namespace aw {

class PerfTimer {
public:
    PerfTimer();

    static uint64_t GetCounter();
    double GetElapsedSeconds();
    void Start(uint64_t counter);
    static void StaticInit();

    static PerfTimer& GetGlobal();

private:
    explicit constexpr PerfTimer(uint64_t start) : m_start(start) {}
    uint64_t m_start = 0;
    static uint64_t s_counterFrequency;
};

PerfTimer& GetGlobalTimer();
double GetRealTime();

} // namespace aw
