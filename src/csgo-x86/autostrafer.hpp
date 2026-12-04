#pragma once
#include "localmove.hpp"

namespace aw::csgo::mod {
class AutoStrafer : public Module<AutoStrafer> {};
namespace impl {
class AutoStrafer : public mod::AutoStrafer {
public:
    AutoStrafer();
protected:
    void OnPreMove(LocalPreMove&);
    void CreateMove(LocalPreMove&);
    void CircleStrafe(sdk::UserCmd*);
    bool IsHittingObstacleInFuture(float seconds, float turn);
private:
    int field8 = 0;
    Vector3 origin;
    EulerAngles moveAngles, lastAngles;
    int flags = 0;
    Vector3 mins, maxs, velocity;
    float speed = 0, velocityYaw = 0, acceleration = 0, idealTurn = 0;
    float circleYaw = 0, snakeOffset = 0, snakeDirection = 1;
};
}
}
namespace aw {
template<> csgo::mod::AutoStrafer* ModuleWithFactory<csgo::mod::AutoStrafer>::CreateModule();
}
