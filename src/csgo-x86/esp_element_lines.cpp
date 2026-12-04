#include "esp_elements.hpp"
#include "esp_overlay.hpp"
#include "gamescene_entity.hpp"
#include "../aw-gfx-x86/canvas_line.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/bonesetup.hpp"
#include "../csgo-sdk-x86/enginetrace.hpp"
#include "../csgo-ui-x86/espsceneview.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"

namespace aw::csgo::mod {
extern ui::VisualsEspBuilder* g_menuVisualsEsp;

void EspElementSkeleton::Render(EspBuilder& builder) {
    auto* context = builder.GetContext();
    if (auto* entity = builder.GetBaseEntity()) {
        if (!entity->networkable.vtable->isDormant(&entity->networkable) && entity->IsA<sdk::CSPlayer>(true))
            g_espOverlay->DrawSkeleton(context, GetColor(), static_cast<sdk::BaseAnimating*>(entity));
        return;
    }
    auto* preview = builder.previewModel;
    if (!preview || !preview->base.header || !preview->model) return;
    Matrix3x4 bones[256];
    preview->model->root.SetUpBones({preview->angles, preview->origin}, 256, bones, nullptr, nullptr, 0);
    auto* studio = preview->base.header;
    auto* view = g_menuVisualsEsp->GetPreviewView();
    const auto* info = studio->Bones();
    for (int i = 0; i < studio->boneCount; ++i) {
        if (!(info[i].flags & 0x100) || info[i].parent == -1) continue;
        Vector2 start, end;
        if (!view->WorldToScreen(bones[i].Position(), &start) ||
            !view->WorldToScreen(bones[info[i].parent].Position(), &end)) continue;
        gfx::CanvasLine line(context ? &context->GetRenderList() : nullptr);
        line.SetColor(GetColor());
        line.Draw(start.x, start.y, end.x, end.y);
    }
}
void EspElementBarrel::Render(EspBuilder& builder) {
    auto* context = builder.GetContext();
    auto* entity = builder.GetBaseEntity();
    if (!entity) {
        Vector2 start, end;
        auto* view = g_menuVisualsEsp->GetPreviewView();
        if (view->WorldToScreen({0, 0, 28}, &start) && view->WorldToScreen({64, 0, 28}, &end)) {
            gfx::CanvasLine line(context ? &context->GetRenderList() : nullptr);
            line.SetColor(GetColor());
            line.Draw(start.x, start.y, end.x, end.y);
        }
        return;
    }
    if (entity->networkable.vtable->isDormant(&entity->networkable) || !entity->IsA<sdk::CSPlayer>(true)) return;
    const auto forward = entity->Property<EulerAngles>(sdk::CSPlayer::__prop_GetEyeAngles).Forward();
    auto start = entity->vtable->getAbsOrigin(entity);
    Vector3 end{start.x + forward.x * 10000, start.y + forward.y * 10000, start.z + forward.z * 10000};
    start.z += (entity->Property<int>(sdk::BasePlayer::__prop_GetFlags) & 2) ? 46 : 64;
    sdk::TraceFilterSkipTwoEntities filter(builder.entity, nullptr);
    sdk::Trace trace;
    sdk::TraceLine(start, end, 1174421515, &filter, &trace);
    gfx::CanvasLine line(context ? &context->GetRenderList() : nullptr);
    line.SetColor(GetColor());
    line.Draw3D({start.x + forward.x * 16, start.y + forward.y * 16, start.z + forward.z * 16}, trace.end);
}
}
