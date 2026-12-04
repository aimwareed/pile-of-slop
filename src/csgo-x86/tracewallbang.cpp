#include "tracewallbang.hpp"

namespace aw::csgo::mod {
bool TraceWallbang::OnBulletHit(sdk::Trace* hit) {
    if (!exited) {
        surfacePoint = hit->end;
        normal = hit->plane.normal;
    }
    return false;
}
bool TraceWallbang::OnBulletExit(sdk::Trace*) {
    exited = true;
    return false;
}
bool TraceWallbang::OnBulletTravel(float step, sdk::Trace*) {
    if (!exited || step <= 64) return false;
    travelAfterExit = step;
    return true;
}
bool TraceWallbang::Process(const Vector3& from, const Vector3& to, unsigned int flags) {
    exited = false;
    travelAfterExit = 0;
    return TraceBullet::Process(from, to, flags);
}
}
