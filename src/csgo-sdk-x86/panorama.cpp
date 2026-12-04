#include "panorama.hpp"
#include "engineclient.hpp"
#include "interface.hpp"
#include "../aw-core-x86/crc32.hpp"

namespace aw::csgo::sdk {
PanoramaUIEngine* PanoramaUIEngine::GetDynamic() {
    return static_cast<PanoramaUIEngine*>(GetModuleInterface(0xd3c25539, 0x155bf75c));
}
PanoramaUIEngine* PanoramaUIEngine::s_ptr = GetDynamic();
PanoramaUIEngine* PanoramaUIEngine::Get() { return s_ptr; }

panorama::UIPanel* GetPanoramaRootPanel(panorama::UIEngine* ui) {
    static panorama::UIPanel* csgoHud;
    static panorama::UIPanel* csgoMainMenu;
    auto* engine = EngineClient::Get();
    auto* cached = engine->vtable->isInGame(engine) ? csgoHud : csgoMainMenu;
    if (cached) return cached;

    auto* panel = ui->vtable->getLastTargetPanel(ui);
    if (!panel || !ui->vtable->isValidPanel(ui, panel)) return nullptr;
    while (auto* parent = panel->vtable->getParent(panel)) panel = parent;
    switch (Crc32Str(panel->vtable->getID(panel))) {
    case 758116987u: csgoHud = panel; break;
    case static_cast<unsigned>(-890600153): csgoMainMenu = panel; break;
    }
    return panel;
}
}
