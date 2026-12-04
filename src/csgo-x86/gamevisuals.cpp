#include "gamevisuals.hpp"
#include "common_ui.hpp"
#include "cheatsecurity.hpp"
#include "../aw-core-x86/findpattern.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/colorpicker.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../csgo-hk-x86/gameevent.hpp"
#include "../csgo-hk-x86/view_events.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/gamerules.hpp"
#include "../csgo-sdk-x86/materialsystem.hpp"
#include "../csgo-sdk-x86/sdk.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <cstring>
#include <vector>

namespace aw {
template<> csgo::mod::GameVisuals* ModuleWithFactory<csgo::mod::GameVisuals>::CreateModule() {
    return new csgo::mod::impl::GameVisuals();
}
}
namespace aw::csgo::mod::impl {
GameVisuals::GameVisuals() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &GameVisuals::OnPreRender);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &GameVisuals::OnGameEvent);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &GameVisuals::OnDrawWorldLists);
}

void GameVisuals::ApplySkyMaterialSuppression(bool suppress) {
    auto* system = sdk::MaterialSystem::Get();
    constexpr const char* group = "Other textures";
    std::vector<sdk::Material*> materials;
    for (const auto* path : {"models/props/de_nuke/hr_nuke/nuke_skydome_001/nuke_skydome_001",
                             "models/props/de_dust/hr_dust/dust_skybox/sky_dust2"})
        materials.push_back(system->vtable->findMaterial(system, path, group, false, nullptr));
    for (auto* material : materials) {
        if (!material) continue;
        material->vtable->addRef(material);
        material->vtable->refresh(material);
        material->vtable->setMaterialVarFlag(material, 4, suppress);
        material->vtable->release(material);
    }
}

void GameVisuals::HandleSkyColor() {
    const gfx::ColorF white{1, 1, 1, 1};
    auto* engine = sdk::EngineClient::Get();
    if (!engine->vtable->isInGame(engine)) {
        skyColor = white;
        return;
    }
    auto color = white;
    if (g_menuVisuals->IsMasterEnabled() && g_menuVisualsWorld->skybox->GetValue())
        color = g_menuVisualsWorld->skyColor->GetValue().ToColorF() * (1.0f / 255);
    if (!refreshSkyColor && !(color != skyColor)) return;

    auto* system = sdk::MaterialSystem::Get();
    const auto* api = system->vtable;
    for (auto h = api->firstMaterial(system); h != api->invalidMaterial(system); h = api->nextMaterial(system, h)) {
        auto* material = api->getMaterial(system, h);
        if (material) material = material->vtable->getRealTimeVersion(material);
        if (!material) continue;
        const char* group = material->vtable->getTextureGroupName(material);
        if (!group || std::strncmp(group, "Sky", 3) != 0) continue;
        const char* name = material->vtable->getName(material);
        if (!name || std::strncmp(name, "maps", 4) == 0) continue;
        material->vtable->colorModulate(material, color.r, color.g, color.b);
        material->vtable->alphaModulate(material, color.a);
    }
    skyColor = color;
    refreshSkyColor = false;
}

void GameVisuals::OnDrawWorldLists(hk::DrawWorldLists& event) {
    auto* engine = sdk::EngineClient::Get();
    if (!engine->vtable->isInGame(engine) || !(event.flags & 0x1a00)) return;
    auto* combo = g_menuVisualsWorld->skybox.get();
    const int selection = g_menuVisuals->IsMasterEnabled() ? combo->GetValue() : 0;
    if (skySelection == selection) return;
    skySelection = selection;
    if (selection) {
        const char* name = selection == 1 ? sdk::sv_skyname->SilentGetString() : combo->GetSelectedOption().c_str();
        ApplySkyMaterialSuppression(true);
        sdk::R_LoadNamedSkys(name);
    } else {
        ApplySkyMaterialSuppression(false);
        sdk::R_LoadNamedSkys(sdk::sv_skyname->SilentGetString());
    }
    refreshSkyColor = true;
}

void GameVisuals::OnGameEvent(hk::GameEvent& event) {
    if (event.nameHash == 0x35df71f0) skySelection = 0;
}

void** GameVisuals::LocateChatDictionarySlot() {
    const auto match = FindPattern(sdk::clientdll.textStart, sdk::clientdll.textSize,
        {0xff, 0x50, 0x00, 0x5e, 0x85, 0xc0, 0x74, 0x00, 0x8b, 0xc8, 0xe8,
         0x00, 0x00, 0x00, 0x00, 0xa3, 0x00, 0x00, 0x00, 0x00, 0xb0, 0x00,
         0xc3, 0x33, 0xc0, 0xa3, 0x00, 0x00, 0x00, 0x00, 0xb0, 0x00, 0xc3},
        {0xff, 0xff, 0x00, 0xff, 0xff, 0xff, 0xff, 0x00, 0xff, 0xff, 0xff,
         0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00,
         0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0xff}, true);

    // The first moffs32 store writes to the client chat dictionary slot.
    void** slot;
    std::memcpy(&slot, reinterpret_cast<const void*>(match + 16), sizeof(slot));
    return slot;
}

void GameVisuals::HandleCensorship() {
    static void** const dictionary = LocateChatDictionarySlot();
    if (!dictionary) return;
    if (!savedDictionary) {
        if (!*dictionary) return;
        savedDictionary = *dictionary;
    }
    *dictionary = g_menuMiscGeneral->disableCensorship->GetValue() ? nullptr : savedDictionary;
}

void GameVisuals::HandleSvCheats() {
    bool allowed = false;
    if (!g_cheatSecurity->IsValveDS() && g_menuMisc->IsMasterEnabled() &&
        g_menuMiscGeneral->bypassCheats->GetValue()) {
        const bool respectValveRestrictions = g_menuMiscGeneral->antiUntrusted->GetValue();
        allowed = !respectValveRestrictions ||
            (sdk::s_gameRulesPtr && !sdk::CSGameRules::Get()->IsValveDS());
    }

    static bool wasAllowed = false;
    if (allowed != wasAllowed) sdk::sv_cheats->SilentSetInt(allowed);
    wasAllowed = allowed;
}

void GameVisuals::HandlePostProcess() {
    static bool wasAllowed = false;
    const bool disable = g_menuVisuals->IsMasterEnabled() && g_menuVisualsOther->noPostProcess->GetValue();
    if (disable != wasAllowed) {
        const int current = sdk::mat_postprocess_enable->SilentGetInt();
        if (disable && current == 1) sdk::mat_postprocess_enable->SilentSetInt(0);
        else if (!disable && current == 0) sdk::mat_postprocess_enable->SilentSetInt(1);
    }
    wasAllowed = disable;
}

void GameVisuals::OnPreRender(gfx::RenderFrame&) {
    HandleSvCheats();
    const bool hideSky = g_menuVisualsOther->noSky->GetValue() && g_menuVisuals->IsMasterEnabled();
    sdk::gl_clear->SilentSetInt(hideSky ? 1 : 0);
    sdk::r_drawskybox->SilentSetInt(hideSky ? 0 : 1);
    sdk::r_3dsky->SilentSetInt(hideSky ? 0 : 1);
    HandlePostProcess();
    HandleSkyColor();
    HandleCensorship();
}
}
