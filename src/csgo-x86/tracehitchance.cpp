#include "tracehitchance.hpp"
#include "capsule.hpp"

#include "../csgo-sdk-x86/animation.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace aw::csgo::mod {
// The shipped 12-sector mesh uses .866f for cos(30 degrees).
const float g_capsuleCosTable[12] = {1, .866f, .5f, 0, -.5f, -.866f, -1, -.866f, -.5f, 0, .5f, .866f};
const float g_capsuleSinTable[12] = {0, .5f, .866f, 1, .866f, .5f, 0, -.5f, -.866f, -1, -.866f, -.5f};

RageAimbot* g_ragebot;
float TraceHitChance::GetSpreadAtDistance(float distance) { return spread * distance; }
float TraceHitChance::GetSpreadMaxAtDistance(float distance) { return maxSpread * distance; }
bool TraceHitChance::IsWeaponMostAccurate() { return mostAccurate; }

std::vector<TraceHitChance::SpreadCache>* TraceHitChance::GetSpreadSeedTable() {
    static const float turn = 2 * std::numbers::pi_v<float>;
    static std::vector<SpreadCache> table = [] {
        std::vector<SpreadCache> seeds;
        seeds.reserve(256);
        for (unsigned i = 0; i < 256; ++i) {
            auto& seed = seeds.emplace_back();
            seed.seed = static_cast<unsigned char>(i);
            sdk::RandomSeed(i + 1);
            float aimRadius = sdk::RandomFloat(0, 1);
            const float angle = sdk::RandomFloat(0, turn);
            const float aimX = std::cos(angle), aimY = std::sin(angle);
            float firstRadius = 0, firstX = 0, firstY = 0;
            for (auto& sample : seed.pellets) {
                const float spreadAngle = sdk::RandomFloat(0, turn);
                const float spreadRadius = sdk::RandomFloat(0, 1);
                const float x = std::cos(spreadAngle), y = std::sin(spreadAngle);
                sample = {aimX * aimRadius, aimY * aimRadius, x * spreadRadius, y * spreadRadius};
                if (&sample == seed.pellets.data()) {
                    firstRadius = spreadRadius;
                    firstX = x;
                    firstY = y;
                }
            }
            for (auto& sample : seed.earlyRecoil) {
                aimRadius *= aimRadius;
                firstRadius *= firstRadius;
                sample = {(1 - aimRadius) * aimX, (1 - aimRadius) * aimY, (1 - firstRadius) * firstX, (1 - firstRadius) * firstY};
            }
        }
        return seeds;
    }();
    return &table;
}

void TraceHitChance::Init(sdk::WeaponCSBase* weapon, float fraction) {
    const auto& seeds = *GetSpreadSeedTable();
    const float inaccuracy = weapon->GetInaccuracy();
    const float weaponSpread = weapon->GetSpread(false);
    auto* entity = reinterpret_cast<sdk::BaseEntity*>(weapon);
    const float recoil = weapon->GetItemDefinitionIndex() == 28 ? entity->Property<float>(sdk::WeaponCSBase::__prop_GetRecoilIndex)
                                                               : std::numeric_limits<float>::max();
    const int pellets = std::clamp(weapon->GetCSWpnData()->bullets, 0, 16);
    samples.clear();
    samples.reserve(pellets * seeds.size());
    for (int pellet = 0; pellet < pellets; ++pellet) {
        for (const auto& seed : seeds) {
            const auto& sample = recoil >= 3 ? seed.pellets[pellet] : seed.earlyRecoil[2 - std::clamp(static_cast<int>(recoil), 0, 2)];
            const float x = sample.spreadX * weaponSpread + sample.aimX * inaccuracy;
            const float y = sample.spreadY * weaponSpread + sample.aimY * inaccuracy;
            samples.push_back(y * y + x * x);
        }
    }
    std::sort(samples.begin(), samples.end());
    spread = maxSpread = 0;
    if (!samples.empty()) {
        const int index = static_cast<int>(static_cast<float>(samples.size()) * fraction + 0.5f);
        spread = std::sqrt(static_cast<unsigned>(index) < samples.size() ? samples[index] : samples.back());
        if (fraction <= 0) spread = std::fmin(spread, 0.00048828125f);
        maxSpread = std::sqrt(samples.back());
    }
    const bool zoomed = entity->IsA<sdk::WeaponCSBaseGun>(true) && entity->Property<int>(sdk::WeaponCSBaseGun::__prop_GetZoomLevel) > 0;
    mostAccurate = weapon->IsMostAccurate(zoomed);
}
}
