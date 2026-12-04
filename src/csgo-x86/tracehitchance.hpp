#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include <array>
#include <vector>

namespace aw::csgo::sdk { class WeaponCSBase; }
namespace aw::csgo::mod {
struct LocalMoveBase;
class TraceHitChance {
public:
    void Init(sdk::WeaponCSBase*, float fraction);
    float GetSpreadAtDistance(float distance);
    float GetSpreadMaxAtDistance(float distance);
    bool IsWeaponMostAccurate();
private:
    struct SpreadSample { float aimX, aimY, spreadX, spreadY; };
    struct SpreadCache {
        unsigned char seed;
        std::array<SpreadSample, 16> pellets;
        std::array<SpreadSample, 3> earlyRecoil;
    };
    static std::vector<SpreadCache>* GetSpreadSeedTable();
    float spread = 0, maxSpread = 0;
    std::vector<float> samples;
    bool mostAccurate = false;
public:
    bool fireModeActive = false;
};
class RageAimbot : public Module<RageAimbot> {
public:
    virtual bool IsActive(LocalMoveBase*) = 0;
    virtual bool IsAiming() = 0;
    virtual bool IsCustomFireMode() = 0;
protected:
    virtual bool IsAutoPeekReturning() = 0;
public:
    virtual int GetFireTickBase() = 0;
    virtual int GetFireServerTick() = 0;
    virtual TraceHitChance* GetHitChance() = 0;
};
extern RageAimbot* g_ragebot;
}
