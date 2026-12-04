#pragma once
#include "../aw-core-x86/eulerangles.hpp"
#include "../aw-core-x86/vector3.hpp"
#include <cstdint>

namespace aw::csgo::sdk {
extern const int MAX_BACKUP_COMMANDS;
class bf_write;

class UserCmd {
public:
    UserCmd() = default;
    UserCmd(const UserCmd&);
    UserCmd& operator=(const UserCmd&) = default;
    virtual ~UserCmd() = default;
    int commandNumber, tickCount;
    EulerAngles viewAngles;
    Vector3 aimDirection;
    float forwardMove, sideMove, upMove;
    int buttons;
    char impulse;
    int weaponSelect, weaponSubtype, randomSeed;
    short mouseDx, mouseDy;
    bool hasBeenPredicted;
    // Inferred from the stores in ValidateUserCmd at RVA 0x1b85c6.
    float savedViewAngles[3];
    int savedButtons;
    std::uint32_t fields92[2];
};
#if INTPTR_MAX == INT32_MAX
static_assert(sizeof(UserCmd) == 100);
#endif

void WriteUsercmdWrapper(bf_write* buffer, UserCmd* previous, UserCmd* current);
}
