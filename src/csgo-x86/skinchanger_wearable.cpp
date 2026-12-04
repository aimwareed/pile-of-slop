#include "skinchanger_interface.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/classhelper.hpp"
#include "../csgo-sdk-x86/modelinfo.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include <cstdlib>
#include <limits>

namespace aw {
template<> csgo::mod::skinchanger::WearableOverride* ModuleWithFactory<csgo::mod::skinchanger::WearableOverride>::CreateModule() {
    return new csgo::mod::skinchanger::impl::WearableOverride();
}
}
namespace aw::csgo::mod::skinchanger::impl {
void WearableOverride::Update(sdk::CSPlayer* player, std::uint64_t xuid) {
    if (designs.empty()) return;
    auto& handle = player->Property<unsigned>(sdk::BaseCombatCharacter::__prop_GetMyWearables);
    auto* entities = sdk::ClientEntityList::Get();
    if (entities->vtable->getClientEntity(entities, handle & 0xfff)) return;

    auto& design = designs.front();
    if (!wearableClass) wearableClass = sdk::GetClientClass(0x2006466c);
    constexpr int entry = 4000, serial = 123;
    auto* networkable = wearableClass->create(entry, serial);
    auto* unknown = networkable->vtable->getUnknown(networkable);
    auto* wearable = unknown->vtable->getClientEntity(unknown);
    handle = (serial << 16) | entry;
    using Econ = sdk::EconEntity;
    wearable->Property<int>(Econ::__prop_GetItemIDHigh) = 1;
    wearable->Property<int>(Econ::__prop_GetItemIDLow) = 0;
    wearable->Property<unsigned>(Econ::__prop_GetAccountID) = static_cast<unsigned>(xuid);
    wearable->Property<int>(Econ::__prop_GetFallbackPaintKit) = design.paint ? design.paint->id : 0;
    auto& wear = wearable->Property<float>(Econ::__prop_GetFallbackWear);
    wear = design.wear;
    if (wear < std::numeric_limits<float>::epsilon()) wear = std::numeric_limits<float>::epsilon();
    wearable->Property<int>(Econ::__prop_GetFallbackSeed) = std::atoi(design.seed.c_str());
    wearable->Property<std::uint16_t>(Econ::__prop_GetItemDefinitionIndex) = static_cast<std::uint16_t>(design.definition->index);

    auto modelIndex = [](const char* path) {
        auto* info = sdk::ModelInfo::Get();
        return info->vtable->getModelIndex(info, path);
    };
    design.viewModelIndex = modelIndex(design.definition->playerModel);
    design.worldModelIndex = modelIndex(design.definition->worldModel);
    wearable->Property<int>(sdk::BaseCombatWeapon::__prop_GetViewModelIndex) = design.viewModelIndex;
    wearable->Property<int>(sdk::BaseCombatWeapon::__prop_GetWorldModelIndex) = design.worldModelIndex;
    wearable->vtable->setModelIndex(wearable, modelIndex(design.definition->playerModel));
    wearable->networkable.vtable->preDataUpdate(&wearable->networkable, 0);
}
}
