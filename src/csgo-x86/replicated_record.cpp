#include "replicated_record.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include <cmath>

namespace aw::csgo::mod {
ReplicatedRecord* ReplicatedRecordList::Newest() { return count ? &FromNewest(0) : nullptr; }
ReplicatedRecord* ReplicatedRecordList::FindNoCheck(float time) {
    for (unsigned i = 0; i < Size(); ++i) {
        auto& record = FromNewest(i);
        if (time >= record.simulationTime) return &record;
    }
    return nullptr;
}
bool ReplicatedRecordList::IsIterationValid(ReplicatedRecord* previous, ReplicatedRecord* current) {
    const auto& from = previous ? previous->origin : owner->bones.previousOrigin;
    const Vector3 delta{current->origin.x - from.x, current->origin.y - from.y, current->origin.z - from.z};
    return delta.LengthSqr() <= 4096;
}

bool ReplicatedRecordIterator::operator!=(const ReplicatedRecordIterator& other) const { return index != other.index; }
ReplicatedRecord* ReplicatedRecordIterator::operator*() { return &list->FromNewest(index); }
const ReplicatedRecordIterator& ReplicatedRecordIterator::operator++() { ++index; return *this; }

namespace {
float oldestSimulationTime() {
    const float server = g_replicatedState->GetServerTime() - sdk::GlobalVars::Client().interval_per_tick;
    return static_cast<float>(static_cast<int>(server - g_replicatedState->GetMaxUnlag()));
}
}
void ReplicatedRecordList::CalcTargetTimeRange(float& low, float& high) {
    const float target = g_replicatedState->GetTimeBase() - g_replicatedState->GetCorrectTime();
    const float floor = oldestSimulationTime();
    low = std::fmax(target - 0.2f, floor);
    high = std::fmax(target + 0.2f, floor);
}
template<bool First> ReplicatedRecordIterator ReplicatedRecordList::Iterator() {
    if (cachedServerTime != g_replicatedState->GetServerTime() || cachedTimeBase != g_replicatedState->GetTimeBase()) {
        cachedServerTime = g_replicatedState->GetServerTime();
        cachedTimeBase = g_replicatedState->GetTimeBase();
        const auto size = Size();
        first = last = {this, size};
        float low, high;
        CalcTargetTimeRange(low, high);
        ReplicatedRecord* previous = nullptr;
        for (unsigned i = 0; i < size; ++i) {
            auto& record = FromNewest(i);
            if (!IsIterationValid(previous, &record) || record.simulationTime < low) break;
            if (record.simulationTime <= high) {
                if (first.index == size) first.index = i;
                last.index = i + 1;
            }
            previous = &record;
        }
        if (first.index == size && count) {
            const float floor = oldestSimulationTime();
            previous = nullptr;
            for (unsigned i = 0; i < size; ++i) {
                auto& record = FromNewest(i);
                if (record.simulationTime < floor || record.velocity.LengthSqr() > 16 ||
                    !IsIterationValid(previous, &record)) break;
                first.index = i;
                last.index = i + 1;
                previous = &record;
            }
        }
    }
    return First ? first : last;
}
template ReplicatedRecordIterator ReplicatedRecordList::Iterator<true>();
template ReplicatedRecordIterator ReplicatedRecordList::Iterator<false>();
ReplicatedRecordIterator ReplicatedRecordList::begin() { return Iterator<true>(); }
ReplicatedRecordIterator ReplicatedRecordList::end() { return Iterator<false>(); }
ReplicatedRecord* ReplicatedRecordList::NewestValid() {
    return begin() != end() ? *begin() : nullptr;
}
ReplicatedRecord* ReplicatedRecordList::OldestValid() {
    if (!(begin() != end())) return nullptr;
    const auto index = end().index - 1;
    return index < Size() ? &FromNewest(index) : nullptr;
}
}
