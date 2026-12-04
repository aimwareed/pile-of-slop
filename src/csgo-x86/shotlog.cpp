#include "shotlog.hpp"
#include <algorithm>

namespace aw::csgo::mod {
ShotAnalysis* g_shotAnalysis;
}
namespace aw::csgo::mod::impl {
CircularBuffer<ShotLog, 32>& ShotAnalysis::GetLogs() { return logs; }

ShotLog* ShotAnalysis::GetLastShot(bool pending) {
    const auto size = std::min(logs.count, 32u);
    for (unsigned int i = 0; i < size; ++i) {
        auto& shot = logs.entries[(logs.count - 1 - i) & 31];
        if (!pending || (!shot.processed && shot.fireTick != -1)) return &shot;
    }
    return nullptr;
}
}
