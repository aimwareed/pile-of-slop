#include "skinchanger.hpp"
#include "../aw-core-x86/string.hpp"
#include "../aw-core-x86/findpattern.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-ui-x86/listbox.hpp"
#include "../aw-ui-x86/variablemgr.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/playerinfo.hpp"
#include "../csgo-sdk-x86/sdk.hpp"
#include "../csgo-sdk-x86/hud.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <algorithm>
#include <cstdlib>
#include <fmt/format.h>

namespace aw {
template<> csgo::mod::SkinChanger* ModuleWithFactory<csgo::mod::SkinChanger>::CreateModule() {
    return new csgo::mod::impl::SkinChanger();
}
}

namespace aw::csgo::mod {
SkinChanger* g_skinChanger;
skinchanger::PlayerOverride* g_skinChangerPlayer;
skinchanger::WeaponOverride* g_skinChangerWeapon;
skinchanger::WearableOverride* g_skinChangerWearable;
ui::VisualsTab* g_menuVisuals;
ui::VisualsSkins* g_menuVisualsSkins;
}

namespace aw::csgo::mod::impl {
using skinchanger::EconItemType;
namespace {
skinchanger::OverrideBase* overrideFor(EconItemType type) {
    switch (type) {
    case EconItemType::Player: return g_skinChangerPlayer;
    case EconItemType::Weapon: return g_skinChangerWeapon;
    case EconItemType::Wearable: return g_skinChangerWearable;
    default: return nullptr;
    }
}
}

SkinChanger::SkinChanger() {
    auto* system = GetModuleSystem();
    system->RegisterCallback(this, 0, CallbackFlags::Default, &SkinChanger::OnInit);
    system->RegisterCallback(this, 1, CallbackFlags::Default, &SkinChanger::OnReadPacketEntities);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &SkinChanger::OnRender);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &SkinChanger::OnRegisterCmds);
    system->RegisterCallback(this, 1000000, CallbackFlags::Default, &SkinChanger::OnConfigLoad);
    system->RegisterCallback(this, 1, CallbackFlags::Default, &SkinChanger::OnConfigSave);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &SkinChanger::OnConfigReset);
}

bool SkinChanger::IsEnabled() {
    return g_menuVisuals->IsMasterEnabled() && g_menuVisualsSkins->enabled->GetValue();
}
void SkinChanger::OnRender(gfx::RenderFrame&) {
    if (previouslyEnabled != IsEnabled()) {
        previouslyEnabled = IsEnabled();
        ForceFullUpdate();
    }
}
void SkinChanger::OnReadPacketEntities(hk::ReadPacketEntities&) {
    if (!IsEnabled()) return;
    auto* engine = sdk::EngineClient::Get();
    auto* entities = sdk::ClientEntityList::Get();
    auto* entity = entities->vtable->getClientEntity(entities, engine->vtable->getLocalPlayer(engine));
    if (!entity || !entity->IsA<sdk::CSPlayer>(true)) return;
    auto* player = static_cast<sdk::CSPlayer*>(entity);
    const int index = player->networkable.vtable->entityIndex(&player->networkable);
    sdk::PlayerInfo info;
    if (!engine->vtable->getPlayerInfo(engine, index, &info)) return;
    g_skinChangerPlayer->Update(player, info.xuid);
    g_skinChangerWeapon->Update(player, info.xuid);
    g_skinChangerWearable->Update(player, info.xuid);
}
void SkinChanger::ReloadHudIcons() {
    auto* hud = sdk::FindHudElement("CCSGO_HudWeaponSelection");
    if (!hud) return;
    using ClearIcon = int (__thiscall *)(void*, int);
    static constexpr unsigned char pattern[] = {
        0x55, 0x8b, 0xec, 0x51, 0x53, 0x56, 0x8b, 0x75, 0x08, 0x8b, 0xd9, 0x57, 0x6b, 0xfe, 0x34
    };
    static constexpr unsigned char mask[] = {
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255
    };
    static auto clear = reinterpret_cast<ClearIcon>(
        FindPattern(sdk::clientdll.textStart, sdk::clientdll.textSize, pattern, mask, sizeof(pattern), true));
    auto* panel = reinterpret_cast<char*>(hud) - 160;
    int count = *reinterpret_cast<int*>(panel + 128);
    for (int i = 0; i < count; ++i) clear(panel, i);
}
void SkinChanger::ForceFullUpdate() {
    ReloadHudIcons();
    sdk::ForceFullUpdate();
}
void SkinChanger::OnConfigLoad(aw::ui::ConfigLoad&) {
    if (IsEnabled()) ForceFullUpdate();
}
void SkinChanger::OnConfigReset(aw::ui::ConfigReset&) {
    g_menuVisualsSkins->saved.clear();
    g_menuVisualsSkins->list->Clear();
}

void SkinChanger::AddSkin(int index, int paint, std::string_view wear, std::string_view seed,
                          std::string_view statTrak, std::string_view name, int* stickers) {
    auto& menu = *g_menuVisualsSkins;
    auto saved = std::find_if(menu.saved.begin(), menu.saved.end(), [index](const auto& row) {
        return row.item && row.item->definition->index == index;
    });
    if (saved == menu.saved.end()) {
        auto item = std::find_if(menu.items.begin(), menu.items.end(), [index](const auto& entry) {
            return entry.definition->index == index;
        });
        if (item == menu.items.end()) return;
        menu.saved.resize(menu.saved.size() + 1);
        saved = std::prev(menu.saved.end());
        saved->item = &*item;
    }
    const auto& item = *saved->item;
    saved->paintIndex = 0;
    for (std::size_t i = 0; i < item.paints.size(); ++i)
        if (item.paints[i]->id == paint) saved->paintIndex = static_cast<int>(i);
    for (int i = 0; i < 5; ++i) {
        const int selected = stickers[i];
        saved->stickers[i] = selected > 0 && static_cast<unsigned>(selected) < item.stickers.size() ? selected : -1;
    }
    saved->wear = static_cast<float>(std::atof(std::string(wear).c_str()));
    saved->seed = seed;
    saved->statTrak = statTrak;
    saved->customName = name;
    if (auto* target = overrideFor(GetItemDefinitionType(index))) {
        skinchanger::EconItemDesign design{};
        design.definition = item.definition;
        design.paint = item.paints.empty() ? nullptr : item.paints[saved->paintIndex];
        for (int i = 0; i < 5; ++i)
            design.stickers[i] = saved->stickers[i] == -1 ? nullptr : item.stickers[saved->stickers[i]];
        design.seed = saved->seed;
        design.statTrak = saved->statTrak;
        design.customName = saved->customName;
        design.wear = saved->wear;
        design.viewModelIndex = design.worldModelIndex = -1;
        target->AddEconItemDesign(design);
    }
    menu.list->Clear();
    for (auto& row : menu.saved) menu.list->AddEntry(row.GenerateName(), {});
    ForceFullUpdate();
}

void SkinChanger::RemoveSkin(int index) {
    if (auto* target = overrideFor(GetItemDefinitionType(index))) target->RemoveEconItemDesign(index);
    ForceFullUpdate();
}

void SkinChanger::OnConfigSave(aw::ui::ConfigSave& event) {
    event.data += "skin.clear\n";
    for (const auto& row : g_menuVisualsSkins->saved) {
        const auto& item = *row.item;
        auto* paint = item.paints.empty() ? nullptr : item.paints[row.paintIndex];
        std::array<const char*, 5> stickers;
        for (int i = 0; i < 5; ++i)
            stickers[i] = row.stickers[i] == -1 ? "" : item.stickers[row.stickers[i]]->name;
        event.data += fmt::format("skin.add \"{}\" \"{}\" \"{}\" \"{}\" \"{}\" \"{}\" \"{}\" \"{}\" \"{}\" \"{}\" \"{}\"\n",
            item.definition->name, paint ? paint->name : "", row.wear, row.seed, row.statTrak,
            row.customName, stickers[0], stickers[1], stickers[2], stickers[3], stickers[4]);
    }
}

void SkinChanger::OnSkinAdd(std::vector<std::string>& args) {
    if (args.size() < 2) return;
    const auto& list = GetEconItemDesignableList();
    auto item = std::find_if(list.begin(), list.end(), [&](const auto& entry) {
        return AnsiLowerCompare(entry.definition->name, args[1]);
    });
    if (item == list.end()) return;
    auto argument = [&](std::size_t index, std::string_view fallback) -> std::string_view {
        return index < args.size() ? std::string_view(args[index]) : fallback;
    };
    const auto paintName = argument(2, "");
    auto paint = std::find_if(item->paints.begin(), item->paints.end(), [&](const auto* kit) {
        return AnsiLowerCompare(kit->name, paintName);
    });
    int stickers[5]{};
    for (std::size_t i = 0; i < 5 && i + 7 < args.size(); ++i) {
        auto sticker = std::find_if(item->stickers.begin(), item->stickers.end(), [&](const auto* kit) {
            return AnsiLowerCompare(kit->name, args[i + 7]);
        });
        if (sticker != item->stickers.end()) stickers[i] = static_cast<int>(sticker - item->stickers.begin());
    }
    AddSkin(item->definition->index, paint == item->paints.end() ? 0 : (*paint)->id,
            argument(3, "0"), argument(4, "0"), argument(5, "0"), argument(6, ""), stickers);
}
void SkinChanger::OnSkinClear(std::vector<std::string>&) {
    g_skinChangerWeapon->ResetEconItemDesign();
    g_skinChangerPlayer->ResetEconItemDesign();
    g_skinChangerWearable->ResetEconItemDesign();
    g_menuVisualsSkins->saved.clear();
    g_menuVisualsSkins->list->Clear();
}
void SkinChanger::OnRegisterCmds(aw::ui::RegisterCommands& event) {
    event.commands->RegisterCommand("skin.add", [](void* self, std::vector<std::string>& args) {
        static_cast<SkinChanger*>(self)->OnSkinAdd(args);
    }, this);
    event.commands->RegisterCommand("skin.clear", [](void* self, std::vector<std::string>& args) {
        static_cast<SkinChanger*>(self)->OnSkinClear(args);
    }, this);
}
}
