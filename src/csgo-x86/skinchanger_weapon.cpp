#include "skinchanger.hpp"
#include "../aw-hk-x86/vtable.hpp"
#include "../csgo-hk-x86/gameevent.hpp"
#include "../csgo-hk-x86/weapon_events.hpp"
#include "../csgo-sdk-x86/animation.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/econitemview.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/modelinfo.hpp"
#include "../csgo-sdk-x86/playerinfo.hpp"
#include "../csgo-sdk-x86/playerresource.hpp"
#include "../csgo-sdk-x86/viewmodel.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include <algorithm>
#include <cstring>
#include <cstdlib>
#include <limits>

namespace aw::csgo::mod::skinchanger::impl {
namespace {
struct SequenceRange { signed char first, last; };
struct WeaponKnifeSequenceLookup {
    int definition;
    std::array<SequenceRange, 9> sequences;
};
constexpr WeaponKnifeSequenceLookup knifeLookup[] = {
    {42, {{{0, 0}, {1, 2}, {3, 4}, {5, 6}, {7, 8}, {9, 9}, {10, 10}, {11, 11}, {12, 12}}}},
    {59, {{{0, 0}, {1, 2}, {3, 4}, {5, 6}, {7, 8}, {9, 9}, {10, 10}, {11, 11}, {12, 12}}}},
    {500, {{{0, 0}, {1, 2}, {3, 4}, {5, 6}, {7, 8}, {9, 9}, {10, 10}, {11, 11}, {12, 12}}}},
    {505, {{{0, 0}, {1, 2}, {3, 4}, {5, 6}, {7, 8}, {9, 9}, {10, 10}, {11, 11}, {12, 12}}}},
    {506, {{{0, 0}, {1, 2}, {3, 4}, {5, 6}, {7, 8}, {9, 9}, {10, 10}, {11, 11}, {12, 12}}}},
    {507, {{{0, 0}, {1, 2}, {3, 4}, {5, 6}, {7, 8}, {9, 9}, {10, 10}, {11, 11}, {12, 12}}}},
    {508, {{{0, 0}, {1, 2}, {3, 4}, {5, 6}, {7, 8}, {9, 9}, {10, 10}, {11, 11}, {12, 12}}}},
    {509, {{{0, 0}, {1, 2}, {3, 4}, {5, 6}, {7, 8}, {9, 9}, {10, 10}, {11, 11}, {12, 12}}}},
    {512, {{{0, 0}, {1, 1}, {2, 3}, {4, 5}, {6, 7}, {8, 9}, {10, 10}, {11, 11}, {12, 13}}}},
    {514, {{{0, 0}, {1, 1}, {2, 3}, {4, 5}, {6, 7}, {8, 8}, {9, 9}, {10, 10}, {11, 11}}}},
    {515, {{{0, 1}, {2, 3}, {4, 5}, {6, 7}, {8, 9}, {10, 10}, {11, 11}, {12, 12}, {13, 15}}}},
    {516, {{{0, 0}, {1, 1}, {2, 6}, {7, 8}, {9, 10}, {11, 12}, {13, 13}, {14, 14}, {15, 15}}}},
    {519, {{{0, 1}, {2, 3}, {4, 5}, {6, 7}, {8, 9}, {10, 10}, {11, 11}, {12, 12}, {13, 14}}}},
    {520, {{{0, 0}, {1, 2}, {3, 4}, {5, 6}, {7, 8}, {9, 9}, {10, 10}, {11, 11}, {12, 12}}}},
    {522, {{{0, 0}, {1, 2}, {3, 4}, {5, 6}, {7, 8}, {9, 9}, {10, 10}, {11, 11}, {12, 13}}}},
    {523, {{{0, 0}, {1, 2}, {3, 4}, {5, 6}, {7, 8}, {9, 9}, {10, 10}, {11, 11}, {14, 15}}}},
    {503, {{{0, 0}, {1, 2}, {3, 4}, {5, 6}, {7, 8}, {9, 9}, {10, 10}, {11, 11}, {12, 12}}}},
    {518, {{{0, 1}, {2, 3}, {4, 5}, {6, 7}, {8, 9}, {10, 10}, {11, 11}, {12, 12}, {13, 14}}}},
    {517, {{{0, 1}, {2, 3}, {4, 5}, {6, 7}, {8, 9}, {10, 10}, {11, 11}, {12, 12}, {13, 14}}}},
    {521, {{{0, 1}, {2, 3}, {4, 5}, {6, 7}, {8, 9}, {10, 10}, {11, 11}, {12, 12}, {13, 14}}}},
    {525, {{{0, 1}, {2, 3}, {4, 5}, {6, 7}, {8, 9}, {10, 10}, {11, 11}, {12, 12}, {13, 14}}}},
};
const WeaponKnifeSequenceLookup* knifeSequences(int index) {
    for (const auto& knife : knifeLookup) if (knife.definition == index) return &knife;
    return nullptr;
}
bool hasOwner(sdk::BaseEntity* weapon, std::uint64_t owner) {
    const auto original = weapon->Property<std::uint64_t>(sdk::EconEntity::__prop_GetOriginalOwnerXuid);
    return original == owner || original == 0;
}
}

class WeaponOverride : public skinchanger::WeaponOverride {
public:
    WeaponOverride();
    void Update(sdk::CSPlayer* player, std::uint64_t xuid) override;
    void OnGetStickerAttributeBySlotIndexInt(GetStickerAttributeBySlotIndexInt& request) override;
protected:
    EconItemDesign* GetItemDesignByDefinitionIndex(int index);
    void OnBaseViewModelSequence(hk::BaseViewModelSequence& event);
    void OnPreRunCommand(hk::RunCommand& event);
    void OnPostRunCommand(hk::RunCommand& event);
    void OnFireEventClientSide(hk::GameEventClientSide& event);
    void UpdateBaseCombatWeapon(sdk::BaseCombatWeapon* weapon);
    static unsigned __fastcall HkGetStickerAttributeBySlotIndexInt(void* item, int, int slot, int attribute, unsigned fallback);
private:
    int* CurrentSequence(sdk::BasePlayer* player);
    int field20 = 0;
    aw::hk::VTable stickerInterface;
    void* originalStickerMethod = nullptr;
    std::uint64_t owner = 0;
    int originalKnife = 0, replacementKnife = 0, sequenceBeforeCommand = 0, originalSequence = 0;
};

WeaponOverride::WeaponOverride() {
    auto* system = GetModuleSystem();
    system->RegisterCallback(this, -1, CallbackFlags::Default, &WeaponOverride::OnBaseViewModelSequence);
    system->RegisterCallback(this, -1, CallbackFlags::Default, &WeaponOverride::OnPreRunCommand);
    system->RegisterCallback(this, -1, CallbackFlags::Default, &WeaponOverride::OnPostRunCommand);
    system->RegisterCallback(this, -100, CallbackFlags::Default, &WeaponOverride::OnFireEventClientSide);
}

EconItemDesign* WeaponOverride::GetItemDesignByDefinitionIndex(int index) {
    for (auto& design : designs) if (design.definition->index == index) return &design;
    return nullptr;
}

unsigned __fastcall WeaponOverride::HkGetStickerAttributeBySlotIndexInt(void* item, int, int slot, int attribute, unsigned fallback) {
    GetStickerAttributeBySlotIndexInt query{static_cast<sdk::EconItemInterface*>(item), slot, attribute, fallback, true, 0};
    g_skinChangerWeapon->OnGetStickerAttributeBySlotIndexInt(query);
    return query.result;
}
void WeaponOverride::OnGetStickerAttributeBySlotIndexInt(GetStickerAttributeBySlotIndexInt& request) {
    if (!request.item) return;
    auto* definition = request.item->GetStaticData();
    if (!definition) return;
    auto* design = GetItemDesignByDefinitionIndex(definition->index);
    if (design && static_cast<unsigned>(request.slot) < design->stickers.size()) {
        if (auto* sticker = design->stickers[request.slot]) {
            request.useOriginal = false;
            request.result = sticker->id;
        }
    }
}

void WeaponOverride::OnBaseViewModelSequence(hk::BaseViewModelSequence& event) {
    if (!g_skinChanger->IsEnabled() || designs.empty()) return;
    auto* local = sdk::GetLocalPlayer();
    if (!local) return;
    originalSequence = event.data->intValue;
    auto* engine = sdk::EngineClient::Get();
    sdk::PlayerInfo info;
    const int index = local->networkable.vtable->entityIndex(&local->networkable);
    if (!engine->vtable->getPlayerInfo(engine, index, &info)) return;
    auto* weapon = event.viewModel->Property<sdk::BaseHandle>(sdk::BaseViewModel::__prop_GetWeapon).Get();
    if (!weapon || !hasOwner(weapon, info.xuid)) return;
    if (weapon->Property<std::uint16_t>(sdk::EconEntity::__prop_GetItemDefinitionIndex) != replacementKnife) return;
    const auto* from = knifeSequences(originalKnife);
    const auto* to = knifeSequences(replacementKnife);
    if (!from || !to) return;
    for (std::size_t i = 0; i < from->sequences.size(); ++i) {
        const auto& range = from->sequences[i];
        if (originalSequence < range.first || originalSequence > range.last) continue;
        sdk::RandomSeed(sdk::GlobalVars::Client().tickcount / 64);
        const int replacement = sdk::RandomInt(to->sequences[i].first, to->sequences[i].last);
        if (replacement != -1) event.data->intValue = replacement;
        break;
    }
}

void WeaponOverride::OnFireEventClientSide(hk::GameEventClientSide& event) {
    constexpr unsigned int playerDeath = 1479913064; // CRC32("player_death")
    if (!g_skinChanger->IsEnabled() || designs.empty() || event.nameHash != playerDeath) return;
    auto* local = sdk::GetLocalPlayer();
    if (!local) return;
    auto* engine = sdk::EngineClient::Get();
    const int attacker = engine->vtable->getPlayerForUserID(engine, event.event->GetInt("attacker", 0));
    if (attacker != local->networkable.vtable->entityIndex(&local->networkable)) return;
    if (!std::strstr(event.event->GetString("weapon", ""), "knife")) return;
    for (auto& design : designs) {
        if (design.definition->index < 500 || design.definition->index > 600) continue;
        std::string icon = design.definition->hudIcon;
        icon = icon.substr(icon.find("/weapon_") + 8);
        event.event->SetString("weapon", icon.c_str());
        break;
    }
}

int* WeaponOverride::CurrentSequence(sdk::BasePlayer* player) {
    if (!g_skinChanger->IsEnabled() || designs.empty()) return nullptr;
    auto* active = player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
    if (!active || active->Property<std::uint16_t>(sdk::EconEntity::__prop_GetItemDefinitionIndex) != replacementKnife)
        return nullptr;
    auto* viewModel = player->Property<sdk::BaseHandle>(sdk::BasePlayer::__prop_GetViewModels).Get();
    return viewModel ? &viewModel->Property<int>(sdk::BaseViewModel::__prop_GetSequence) : nullptr;
}
void WeaponOverride::OnPreRunCommand(hk::RunCommand& event) {
    if (const auto* sequence = CurrentSequence(event.player)) sequenceBeforeCommand = *sequence;
}
void WeaponOverride::OnPostRunCommand(hk::RunCommand& event) {
    if (const auto* sequence = CurrentSequence(event.player); sequence && *sequence != sequenceBeforeCommand)
        originalSequence = *sequence;
}

void WeaponOverride::UpdateBaseCombatWeapon(sdk::BaseCombatWeapon* combatWeapon) {
    using Econ = sdk::EconEntity;
    auto* weapon = reinterpret_cast<sdk::BaseEntity*>(combatWeapon);
    if (!hasOwner(weapon, owner)) return;
    auto& index = weapon->Property<std::uint16_t>(Econ::__prop_GetItemDefinitionIndex);
    if (!originalKnife) originalKnife = index;
    int desired = index;
    const bool knife = knifeSequences(index) != nullptr;
    if (knife) {
        for (auto& design : designs) {
            const int candidate = design.definition->index;
            if (candidate >= 500 && candidate <= 600) {
                replacementKnife = desired = candidate;
                break;
            }
        }
    }
    auto* design = GetItemDesignByDefinitionIndex(desired);
    if (!design) return;
    if (desired != index) {
        auto* local = sdk::GetLocalPlayer();
        if (local && local->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get() == weapon)
            originalKnife = index;
        index = static_cast<std::uint16_t>(desired);
        auto* models = sdk::ModelInfo::Get();
        design->viewModelIndex = models->vtable->getModelIndex(models, design->definition->playerModel);
        design->worldModelIndex = models->vtable->getModelIndex(models, design->definition->worldModel);
    }
    weapon->Property<int>(Econ::__prop_GetItemIDHigh) = 1;
    weapon->Property<int>(Econ::__prop_GetItemIDLow) = 0;
    weapon->Property<unsigned int>(Econ::__prop_GetAccountID) = static_cast<unsigned int>(owner);
    weapon->Property<int>(Econ::__prop_GetFallbackPaintKit) = design->paint ? design->paint->id : 0;
    weapon->Property<float>(Econ::__prop_GetFallbackWear) = std::max(design->wear, std::numeric_limits<float>::epsilon());
    weapon->Property<int>(Econ::__prop_GetFallbackSeed) = std::atoi(design->seed.c_str());
    auto& count = weapon->Property<int>(Econ::__prop_GetFallbackStatTrak);
    count = std::atoi(design->statTrak.c_str());
    if (count == 0) count = -1;
    if (count >= 0) {
        if (auto* resource = sdk::PlayerResource::Get()) {
            auto* engine = sdk::EngineClient::Get();
            count += resource->Kills(engine->vtable->getLocalPlayer(engine));
        }
    }
    if (!design->customName.empty()) {
        auto& name = weapon->Property<char[32]>(Econ::__prop_GetCustomName);
        std::strncpy(name, design->customName.c_str(), sizeof(name) - 1);
        name[sizeof(name) - 1] = 0;
    }
    weapon->Property<int>(sdk::BaseCombatWeapon::__prop_GetViewModelIndex) = design->viewModelIndex;
    weapon->Property<int>(sdk::BaseCombatWeapon::__prop_GetWorldModelIndex) = design->worldModelIndex;
    if (knife) weapon->vtable->setModelIndex(weapon, design->viewModelIndex);

    auto& sticker = weapon->Property<sdk::EconItemView>(Econ::__prop_GetItem).itemInterface;
    if (stickerInterface.GetTable()) {
        sticker.vtable = stickerInterface.GetTable();
    } else {
        stickerInterface.Hook(&sticker);
        stickerInterface.HookMethod(5, reinterpret_cast<void*>(&HkGetStickerAttributeBySlotIndexInt), &originalStickerMethod);
    }
}

void WeaponOverride::Update(sdk::CSPlayer* player, std::uint64_t xuid) {
    owner = xuid;
    if (designs.empty()) return;
    auto designFor = [&](sdk::BaseEntity* weapon) -> EconItemDesign* {
        const int index = weapon->Property<std::uint16_t>(sdk::EconEntity::__prop_GetItemDefinitionIndex);
        auto* definition = sdk::GetItemSystem()->GetItemDefinitionByIndex(index);
        return definition ? GetItemDesignByDefinitionIndex(definition->index) : nullptr;
    };
    for (auto& handle : player->Property<sdk::BaseHandle[64]>(sdk::BaseCombatCharacter::__prop_GetMyWeapons)) {
        auto* weapon = handle.Get();
        if (!weapon) continue;
        UpdateBaseCombatWeapon(reinterpret_cast<sdk::BaseCombatWeapon*>(weapon));
        if (!hasOwner(weapon, owner)) continue;
        auto* world = weapon->Property<sdk::BaseHandle>(sdk::BaseCombatWeapon::__prop_GetWeaponWorldModel).Get();
        if (!world) continue;
        auto* design = designFor(weapon);
        auto& index = world->Property<int>(sdk::BaseWeaponWorldModel::__prop_GetModelIndex);
        if (design && design->worldModelIndex != -1 && index != design->worldModelIndex) {
            index = design->worldModelIndex;
            world->networkable.vtable->onDataChanged(&world->networkable, 0);
        }
    }
    for (auto& handle : player->Property<sdk::BaseHandle[2]>(sdk::BasePlayer::__prop_GetViewModels)) {
        auto* view = handle.Get();
        if (!view) continue;
        auto* weapon = view->Property<sdk::BaseHandle>(sdk::BaseViewModel::__prop_GetWeapon).Get();
        if (!weapon || !hasOwner(weapon, owner)) continue;
        const auto& index = view->Property<int>(sdk::BaseViewModel::__prop_GetModelIndex);
        const int before = index;
        auto* design = designFor(weapon);
        if (design && design->viewModelIndex != -1 && design->viewModelIndex != index)
            view->vtable->setModelIndex(view, design->viewModelIndex);
        if (before != index) view->networkable.vtable->onDataChanged(&view->networkable, 0);
    }
}
}
namespace aw {
template<> csgo::mod::skinchanger::WeaponOverride* ModuleWithFactory<csgo::mod::skinchanger::WeaponOverride>::CreateModule() {
    return new csgo::mod::skinchanger::impl::WeaponOverride();
}
}
