#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "../csgo-sdk-x86/itemsystem.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace aw::csgo::sdk { class CSPlayer; class ClientClass; class EconItemInterface; }
namespace aw::csgo::mod {
struct GetStickerAttributeBySlotIndexInt {
    sdk::EconItemInterface* item;
    int slot, attribute;
    unsigned int fallback;
    bool useOriginal;
    unsigned int result;
};
}
namespace aw::csgo::mod::skinchanger {
class EconItemDesign {
public:
    EconItemDesign() = default;
    EconItemDesign(const EconItemDesign&);
    EconItemDesign(EconItemDesign&&) noexcept;
    EconItemDesign& operator=(const EconItemDesign&) = default;
    EconItemDesign& operator=(EconItemDesign&&) noexcept = default;
    sdk::EconItemDefinition* definition;
    sdk::PaintKit* paint;
    std::array<sdk::StickerKit*, 5> stickers;
    std::string seed, statTrak, customName;
    float wear;
    int viewModelIndex, worldModelIndex;
};
class OverrideBase {
public:
    OverrideBase();
    void AddEconItemDesign(EconItemDesign design);
    void RemoveEconItemDesign(int definitionIndex);
    void ResetEconItemDesign();
protected:
    std::vector<EconItemDesign> designs;
};
class PlayerOverride : public ModuleWithFactory<PlayerOverride>, public OverrideBase {
public:
    virtual void Update(sdk::CSPlayer* player, std::uint64_t xuid) = 0;
};
class WeaponOverride : public ModuleWithFactory<WeaponOverride>, public OverrideBase {
public:
    virtual void Update(sdk::CSPlayer* player, std::uint64_t xuid) = 0;
    virtual void OnGetStickerAttributeBySlotIndexInt(GetStickerAttributeBySlotIndexInt& request) = 0;
};
class WearableOverride : public ModuleWithFactory<WearableOverride>, public OverrideBase {
public:
    virtual void Update(sdk::CSPlayer* player, std::uint64_t xuid) = 0;
};
}
namespace aw::csgo::mod {
extern skinchanger::PlayerOverride* g_skinChangerPlayer;
extern skinchanger::WeaponOverride* g_skinChangerWeapon;
extern skinchanger::WearableOverride* g_skinChangerWearable;
}

namespace aw::csgo::mod::skinchanger::impl {
class PlayerOverride : public skinchanger::PlayerOverride {
protected:
    void Update(sdk::CSPlayer*, std::uint64_t xuid) override;
};
class WearableOverride : public skinchanger::WearableOverride {
public:
    void Update(sdk::CSPlayer*, std::uint64_t xuid) override;
private:
    sdk::ClientClass* wearableClass = nullptr;
};
}
namespace aw {
template<> csgo::mod::skinchanger::PlayerOverride* ModuleWithFactory<csgo::mod::skinchanger::PlayerOverride>::CreateModule();
template<> csgo::mod::skinchanger::WeaponOverride* ModuleWithFactory<csgo::mod::skinchanger::WeaponOverride>::CreateModule();
template<> csgo::mod::skinchanger::WearableOverride* ModuleWithFactory<csgo::mod::skinchanger::WearableOverride>::CreateModule();
}
