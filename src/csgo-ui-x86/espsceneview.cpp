#include "espsceneview.hpp"
#include "menu_pages.hpp"
#include "../aw-core-x86/perftimer.hpp"
#include "../aw-gfx-x86/canvas_boxshadow.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-hk-x86/inputbase.hpp"
#include "../aw-ui-x86/objectupdate.hpp"
#include "../csgo-sdk-x86/bonesetup.hpp"
#include "../csgo-x86/esp_entity_base.hpp"
#include "../csgo-x86/esp_overlay.hpp"
#include "../csgo-x86/gamescene.hpp"
#include "../csgo-x86/gamescene_entity.hpp"
#include <algorithm>
#include <cmath>

namespace aw::csgo::mod {
extern ui::VisualsEspBuilder* g_menuVisualsEsp;
}

namespace aw::csgo::ui {
EspSceneView::EspSceneView(aw::ui::ObjectBase* parent, mod::GameScene* scene) : GameSceneView(parent, scene) {
    dragStart.MakeInvalid();
}
EspSceneView::~EspSceneView() = default;

void EspSceneView::Update(aw::ui::ObjectUpdate& update) {
    using cheat::EspPosition;
    using aw::hk::Button;
    using mod::EntityRectType;

    viewport = CalcRect(update);
    auto* selected = mod::g_menuVisualsEsp->GetSelectedEntity();
    for (auto* element : selected->drawOrder) {
        if (!element->IsEnabled() || !element->GetAnchorPicker()) continue;
        auto hit = element->bounds;
        hit.Padding(2);
        if (hit.IsOver(update.cursor) && update.input->IsButtonPressed(Button::Mouse1)) {
            dragged = element;
            hoveredAnchor = element->GetAnchorPicker()->value;
            dragTime = 0;
            break;
        }
    }
    cameraEnabled = !dragged;
    if (!model) return;

    mod::EspBuilder builder(mod::g_espOverlay, update.render, GetRealTime());
    builder.entity = nullptr;
    builder.previewModel = model;
    Matrix4 view, projection;
    EulerAngles cameraAngles;
    scene->CalcCamera(cameraOrigin, cameraAngles, view, projection, worldToClip);
    projection.m[0][2] = 1.0f - 2.0f * (viewport.x + viewport.w / 2) / update.render->GetScreenWidth();
    projection.m[1][2] = 2.0f * (viewport.y + viewport.h / 2) / update.render->GetScreenHeight() - 1.0f;

    auto* header = model->base.header;
    Vector3 mins = header ? header->hullMin : Vector3{-16, -16, 0};
    Vector3 maxs = header ? header->hullMax : Vector3{16, 16, 72};
    float left = viewport.x, top = viewport.y, right = viewport.x + viewport.w, bottom = viewport.y + viewport.h;
    Matrix3x4 transform(model->angles, model->origin);
    if (model == mod::g_menuVisualsEsp->GetWeaponModel()) {
        const auto type = selected->box->IsEnabled() ? EntityRectType::Oriented : EntityRectType::Label;
        CalcEntityRect(nullptr, &transform, cameraAngles, mins, maxs, type, left, top, right, bottom);
    } else if (selected->box->IsPrecision()) {
        if (header && model->model) {
            Matrix3x4 bones[256];
            model->model->root.SetUpBones(transform, 256, bones, nullptr, nullptr, 0);
            CalcEntityRect(header, bones, cameraAngles, mins, maxs, EntityRectType::Hitboxes, left, top, right, bottom);
        }
    } else {
        CalcEntityRect(nullptr, &transform, cameraAngles, mins, maxs, EntityRectType::AxisAligned, left, top, right, bottom);
    }
    builder.SetBox(left, top, right, bottom);
    gfx::AutoScissorScope clip(update.render, gfx::Scissor(viewport));
    auto& list = update.render->GetRenderList();
    list.SetTransform(gfx::TransformType::View, view.Transpose());
    list.SetTransform(gfx::TransformType::Projection, projection.Transpose());

    const int x = static_cast<int>(left), y = static_cast<int>(top);
    const int w = static_cast<int>(right) - x, h = static_cast<int>(bottom) - y;
    const int reach = std::clamp(3 * std::min(w, h) / 4, 2, 128);
    struct DropZone { EspPosition anchor; aw::ui::Rect area; };
    const DropZone zones[] = {
        {EspPosition::Center, {x, y, w, h}},
        {EspPosition::Left, {x - reach, y, reach, h}},
        {EspPosition::Right, {static_cast<int>(right), y, reach, h}},
        {EspPosition::Top, {x, y - reach, w, reach}},
        {EspPosition::Bottom, {x, static_cast<int>(bottom), w, reach}}
    };
    if (dragged) {
        constexpr gfx::Color clear{0, 0, 0, 0};
        for (const auto& zone : zones) {
            float pulse = 0;
            if (zone.area.IsOver(update.cursor)) {
                if (hoveredAnchor != zone.anchor) {
                    hoveredAnchor = zone.anchor;
                    dragTime = 0;
                }
                dragTime = std::fmod(dragTime + update.deltaSeconds, 1.0f);
                pulse = (std::sin(6.28318530718f * dragTime) + 1.0f) * 0.5f;
                if (zone.anchor == EspPosition::Center) pulse *= 0.5f;
            }
            const auto color = gfx::InterpolateColor({198, 181, 152, 40}, {188, 157, 90, 120}, pulse).ToColor();
            gfx::CanvasRect rect(&list, nullptr);
            switch (zone.anchor) {
            case EspPosition::Top:    rect.SetGradient(clear, clear, color, color); break;
            case EspPosition::Bottom: rect.SetGradient(color, color, clear, clear); break;
            case EspPosition::Left:   rect.SetGradient(clear, color, color, clear); break;
            case EspPosition::Right:  rect.SetGradient(color, clear, clear, color); break;
            case EspPosition::Center: rect.SetColor(color); break;
            }
            rect.DrawFilled(zone.area);
        }
    }
    GameSceneView::Update(update);
    bool highlighted = false;
    for (auto* element : selected->drawOrder) {
        if (element->IsEnabled()) {
            if (!highlighted && element->GetAnchorPicker()) {
                auto hit = element->bounds;
                hit.Padding(2);
                if (dragged == element || (!dragged && hit.IsOver(update.cursor))) {
                    gfx::CanvasBoxShadow shadow(&list);
                    shadow.SetRadius(4);
                    shadow.SetColor({188, 157, 90, static_cast<unsigned char>(dragged ? 200 : 100)});
                    shadow.DrawOutline(hit);
                    highlighted = true;
                }
            }
            if (element == dragged) {
                if (dragStart.IsInvalid()) {
                    dragStart = {static_cast<int>(update.cursor.x - left), static_cast<int>(update.cursor.y - top)};
                }
                const float dx = update.cursor.x - dragStart.x, dy = update.cursor.y - dragStart.y;
                builder.SetBox(dx, dy, dx + (right - left), dy + (bottom - top));
            } else {
                builder.SetBox(left, top, right, bottom);
            }
            builder.ResetRegion();
            element->Render(builder);
            element->bounds = {builder.GetRegionX(), builder.GetRegionY(), builder.GetRegionWidth(), builder.GetRegionHeight()};
        }
        if (dragged && !update.input->IsButtonDown(Button::Mouse1)) {
            for (const auto& zone : zones) {
                if (zone.area.IsOver(update.cursor)) {
                    dragged->GetAnchorPicker()->value = zone.anchor;
                    break;
                }
            }
            dragStart.MakeInvalid();
            dragged = nullptr;
        }
    }
}

bool EspSceneView::WorldToScreen(const Vector3& point, Vector2* screen) {
    auto project = [&](const float* row) {
        return (point.x * row[0] + point.y * row[1]) + (point.z * row[2] + row[3]);
    };
    float w = project(worldToClip.m[3]);
    if (w < 0.125f) return false;
    float invW = 1.0f / w;
    screen->y = viewport.y + (0.5f - project(worldToClip.m[1]) * invW * 0.5f) * viewport.h;
    screen->x = viewport.x + (0.5f + project(worldToClip.m[0]) * invW * 0.5f) * viewport.w;
    return true;
}
}
