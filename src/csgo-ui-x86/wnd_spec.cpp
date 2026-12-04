#include "wnd_spec.hpp"
#include "csgo_ui_rsrc_data.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-gfx-x86/renderresources.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-ui-x86/context.hpp"
#include "../aw-ui-x86/objectupdate.hpp"
#include "../aw-ui-x86/resources.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/playerinfo.hpp"
#include <climits>

namespace aw::csgo::ui {
SpectatorWindow::SpectatorWindow(aw::ui::Context* context) : Window(context) {
    auto* resources = context->renderSystem->GetResources();
    SetIcon(resources->LoadTexture(&rsrc::csgo_ui_rsrc_icon_eye_png, 4), 0.75f);
    SetName("Spectators", "spectators");
    SetFlag(aw::ui::ObjectFlag::OmitFromFullName, true, false);
    SetRect(20, 20, 200, 200);
    headerHeight = 18;
    showFooter = false;
}
SpectatorWindow::~SpectatorWindow() = default;

void SpectatorWindow::Update(aw::ui::ObjectUpdate& update) {
    Window::Update(update);
    if (!IsActive()) return;

    auto* font = update.resources->semiboldFont.Get();
    const auto bounds = GetRect();
    std::vector<std::string> names;
    auto* local = sdk::GetLocalPlayer();
    for (int index = 1; index <= sdk::GlobalVars::Client().maxClients; ++index) {
        auto* list = sdk::ClientEntityList::Get();
        auto* player = static_cast<sdk::BasePlayer*>(list->vtable->getClientEntity(list, index));
        if (!player || player->networkable.vtable->isDormant(&player->networkable)) continue;
        if (player->GetObserverTarget().Get() != local) continue;
        sdk::PlayerInfo info;
        auto* engine = sdk::EngineClient::Get();
        if (engine->vtable->getPlayerInfo(engine, index, &info)) names.emplace_back(info.name);
    }

    const int rowHeight = update.dpi->PhysicalToVirtual(font->GetHeight() + 8);
    SetHeight(36 + rowHeight * static_cast<int>(names.size()));
    int y = 30;
    for (const auto& name : names) {
        gfx::CanvasText text(update.render ? &update.render->GetRenderList() : nullptr, font);
        text.SetColor({255, 255, 255, 255});
        text.SetText(name.c_str());
        text.Draw(bounds.x + update.CalcDpi(10), bounds.y + update.CalcDpi(y), INT_MAX);
        y += rowHeight;
    }
}
} // namespace aw::csgo::ui
