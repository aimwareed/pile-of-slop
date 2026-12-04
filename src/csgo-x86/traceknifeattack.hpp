#pragma once
#include "../aw-core-x86/vector3.hpp"

namespace aw::csgo::ui { enum class RageKnifebotMode { Off, Default, OnlyBackstab, QuickStab }; }
namespace aw::csgo::sdk { class CSPlayer; class UserCmd; class WeaponCSBase; }
namespace aw::csgo::mod {
class AimbotBase;
struct LocalPostMove;
struct ReplicatedRecord;

// TraceKnife classifies contact. SwingPlayer returns the selected command using the same enum.
enum class TraceKnifeResult { Miss = 0, Front = 1, Back = 2, Primary = 1, Secondary = 2 };
class TraceKnifeAttack {
public:
    int CalcDamage(bool secondary, bool behind);
    bool Init(AimbotBase*, LocalPostMove&);
    void SwingAnyPlayer(sdk::UserCmd*, float historySeconds);
    TraceKnifeResult SwingPlayer(EulerAngles& angles, sdk::CSPlayer*, ui::RageKnifebotMode, ReplicatedRecord*);
    TraceKnifeResult TraceKnife(sdk::CSPlayer*, const Vector3& direction, bool secondary, ReplicatedRecord*);
private:
    static const Vector3 HULL_MINS, HULL_MAXS;
    AimbotBase* aim;
    sdk::CSPlayer* player;
    sdk::CSPlayer* hitPlayer;
    sdk::WeaponCSBase* weapon;
    Vector3 eyePosition;
};
}
