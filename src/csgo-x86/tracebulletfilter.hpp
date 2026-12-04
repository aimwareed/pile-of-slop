#pragma once
#include "../csgo-sdk-x86/enginetrace.hpp"

namespace aw::csgo::mod {
class TraceBulletFilter {
public:
    explicit TraceBulletFilter(sdk::HandleEntity* skip) : simple(skip, nullptr) {}
    virtual bool ShouldHitEntity(sdk::HandleEntity*, int contents);
    virtual sdk::TraceType GetTraceType();
private:
    sdk::TraceFilterSkipTwoEntities simple;
};
class TraceBulletFilterHitAll {
public:
    virtual bool ShouldHitEntity(sdk::HandleEntity*, int contents);
    virtual sdk::TraceType GetTraceType();
};
}
