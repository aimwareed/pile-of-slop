#include "gamematerials.hpp"
#include "common_ui.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/colorpicker.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/materialsystem.hpp"
#include "../csgo-sdk-x86/mathlib.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <string_view>

namespace aw {
template<> csgo::mod::GameMaterials* ModuleWithFactory<csgo::mod::GameMaterials>::CreateModule() {
    return new csgo::mod::impl::GameMaterials();
}
}
namespace aw::csgo::mod::impl {
GameMaterials::GameMaterials() {
    static_cast<ModuleSystem*>(mgr)->RegisterCallback(this, 0, CallbackFlags::Default, &GameMaterials::OnPreRender);
}
void GameMaterials::OnPreRender(gfx::RenderFrame&) {
    const gfx::ColorF white{1,1,1,1};
    sdk::r_DrawSpecificStaticProp->SilentSetInt(props != white ? 0 : -1);
    auto* engine = sdk::EngineClient::Get();
    if (!engine->vtable->isInGame(engine)) {
        world = props = white;
        return;
    }
    auto worldColor = white, propsColor = white;
    if (g_menuVisuals->IsMasterEnabled()) {
        if (g_menuVisualsWorld->walls->GetValue())
            worldColor = g_menuVisualsWorld->wallsColor->GetValue().ToColorF() * (1.0f / 255);
        if (g_menuVisualsWorld->staticProps->GetValue())
            propsColor = g_menuVisualsWorld->propsColor->GetValue().ToColorF() * (1.0f / 255);
    }
    const bool worldChanged = worldColor != world;
    const bool propsChanged = propsColor != props;
    if (!worldChanged && !propsChanged) return;
    auto* system = sdk::MaterialSystem::Get();
    for (auto h = system->vtable->firstMaterial(system); h != system->vtable->invalidMaterial(system);
         h = system->vtable->nextMaterial(system, h)) {
        auto* handle = system->vtable->getMaterial(system, h);
        auto* material = handle ? handle->vtable->getRealTimeVersion(handle) : nullptr;
        if (!material) continue;
        const char* name = material->vtable->getTextureGroupName(material);
        if (!name) continue;
        const std::string_view group(name);
        const bool wall = group.size() >= 5 && group[0] == 'W' && group[4] == 'd';
        const bool prop = group.size() >= 7 && group[0] == 'S' && group[3] == 't' && group[6] == 'P';
        if ((!wall && !prop) || !material->vtable->getName(material)) continue;
        if (wall && worldChanged) {
            material->vtable->colorModulate(material, worldColor.r, worldColor.g, worldColor.b);
            material->vtable->alphaModulate(material, worldColor.a);
            material->vtable->setMaterialVarFlag(material, 0x8000, worldColor.a != 1);
        } else if (prop && propsChanged) {
            material->vtable->colorModulate(material, sdk::SrgbLinearToGamma(propsColor.r),
                sdk::SrgbLinearToGamma(propsColor.g), sdk::SrgbLinearToGamma(propsColor.b));
            material->vtable->alphaModulate(material, propsColor.a);
        }
    }
    world = worldColor;
    props = propsColor;
}
}
