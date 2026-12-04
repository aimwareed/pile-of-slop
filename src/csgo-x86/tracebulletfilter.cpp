#include "tracebulletfilter.hpp"
#include "tracebullet.hpp"

namespace aw::csgo::mod {
bool TraceBulletFilter::ShouldHitEntity(sdk::HandleEntity* entity, int contents) {
    using ShouldHit = bool (__thiscall *)(sdk::TraceFilter*, sdk::HandleEntity*, int);
    return !TraceBullet::ShouldIgnoreEntity(entity) && static_cast<const ShouldHit*>(simple.vtable)[0](&simple, entity, contents);
}
sdk::TraceType TraceBulletFilter::GetTraceType() {
    using GetType = sdk::TraceType (__thiscall *)(sdk::TraceFilter*);
    return static_cast<const GetType*>(simple.vtable)[1](&simple);
}
bool TraceBulletFilterHitAll::ShouldHitEntity(sdk::HandleEntity* entity, int) { return !TraceBullet::ShouldIgnoreEntity(entity); }
sdk::TraceType TraceBulletFilterHitAll::GetTraceType() { return sdk::TraceType::Everything; }
}
