#pragma once
#include "../aw-core-x86/typedobject.hpp"

namespace aw::csgo::sdk { class UserCmd; }
namespace aw::csgo::hk {
struct CreateMove : TypedObject<CreateMove, CallbackVars> {
    float sampleTime;
    sdk::UserCmd* command;
    bool result;
    int* sequence;
    bool* sendPacket;
    unsigned* field24;
    unsigned* field28;
};
#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(CreateMove) == 32);
#endif
}
