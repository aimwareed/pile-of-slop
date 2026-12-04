#pragma once
#include "tracebullet.hpp"

namespace aw::csgo::mod {
class TraceWallbang : public TraceBullet {
public:
    bool Process(const Vector3&, const Vector3&, unsigned int) override;
    bool OnBulletHit(sdk::Trace*) override;
    bool OnBulletExit(sdk::Trace*) override;
    bool OnBulletTravel(float, sdk::Trace*) override;
    Vector3 surfacePoint, normal;
    bool exited = false;
    float travelAfterExit = 0;
};
}
