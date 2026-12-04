#include "esp_overlay.hpp"
#include "../aw-core-x86/vector2.hpp"
#include "../aw-gfx-x86/canvas_line.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/bonesetup.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"

namespace aw::csgo::mod::impl {
const Vector3& EspOverlay::GetViewPosition() { return viewPosition; }
const EulerAngles& EspOverlay::GetViewAngles() { return viewAngles; }
std::vector<EspEntity>& EspOverlay::GetDrawnEntities() { return entities; }
float EspOverlay::CalcDistanceMultipler(const Vector3& point) {
    const Vector3 offset{viewPosition.x - point.x, viewPosition.y - point.y, viewPosition.z - point.z};
    return offset.Length() * 0.001f + 0.35000002f;
}
bool EspOverlay::WorldToScreen(const Vector3& position, float* x, float* y) {
    auto dot = [&](const float* row) {
        return (position.x * row[0] + position.y * row[1]) + (position.z * row[2] + row[3]);
    };
    float w = dot(worldToClip.m[3]);
    if (w < 0.125f) return false;
    const float invW = 1.0f / w;
    *x = (0.5f + 0.5f * (dot(worldToClip.m[0]) * invW)) * width;
    *y = (0.5f - 0.5f * (dot(worldToClip.m[1]) * invW)) * height;
    return true;
}
bool EspOverlay::WorldToScreen(const Vector3& position, Vector2* point) {
    return WorldToScreen(position, &point->x, &point->y);
}
void EspOverlay::OnPreRender(gfx::RenderFrame& frame) {
    auto& list = frame.context->GetRenderList();
    list.SetTransform(gfx::TransformType::View, viewTransposed);
    list.SetTransform(gfx::TransformType::Projection, projectionTransposed);
    entities.clear();
}
void EspOverlay::GetEntityBounds(sdk::BaseEntity* entity, Vector3* mins, Vector3* maxs) {
    auto* collision = entity->vtable->getCollideable(entity);
    *mins = collision->vtable->mins(collision);
    collision = entity->vtable->getCollideable(entity);
    *maxs = collision->vtable->maxs(collision);
    if (entity->IsA<sdk::CSPlayer>(true))
        maxs->z = 72.0f - 18.0f * entity->Property<float>(sdk::BasePlayer::__prop_GetDuckAmount);
}
void EspOverlay::DrawRecordHitboxes(gfx::RenderContext*, sdk::CSPlayer*) {}
void EspOverlay::DrawSkeleton(gfx::RenderContext* context, gfx::Color color, sdk::BaseAnimating* entity) {
    auto* hdr = entity->GetStudioHdr();
    if (!hdr) return;
    Matrix3x4 bones[256];
    auto& renderable = entity->renderable;
    if (renderable.vtable->setupBones(&renderable, bones, 256, 0xfff00, sdk::GlobalVars::Client().curtime))
        DrawMatrixSkeleton(context, hdr, bones, color);
}
void EspOverlay::DrawMatrixSkeleton(gfx::RenderContext* context, sdk::StudioHdr* studio, Matrix3x4* bones, gfx::Color color) {
    const auto* info = studio->Bones();
    for (int i = 0; i < studio->boneCount; ++i) {
        if (!(info[i].flags & 0x100) || info[i].parent == -1) continue;
        gfx::CanvasLine line(context ? &context->GetRenderList() : nullptr);
        line.SetColor(color);
        line.Draw3D(bones[i].Position(), bones[info[i].parent].Position());
    }
}
void EspOverlay::DrawHitboxes(gfx::RenderContext* context, sdk::BaseAnimating* entity, gfx::Color color, int mode) {
    Matrix3x4 bones[256];
    auto& renderable = entity->renderable;
    if (renderable.vtable->setupBones(&renderable, bones, 256, 0xfff00, sdk::GlobalVars::Client().curtime))
        DrawMatrixHitboxes(context, entity, bones, color, mode);
}
void EspOverlay::DrawMatrixHitboxes(gfx::RenderContext* context, sdk::BaseAnimating* entity, Matrix3x4* bones,
                                    gfx::Color color, int mode) {
    if (auto* boxes = entity->GetHitboxes()) DrawMatrixHitboxSet(context, boxes, bones, color, mode);
}
}
