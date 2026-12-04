#include "gamesceneview.hpp"
#include "../csgo-x86/gamescene.hpp"
#include "../aw-core-x86/angletype.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-hk-x86/inputbase.hpp"
#include "../aw-ui-x86/objectmgr.hpp"
#include "../aw-ui-x86/objectupdate.hpp"
#include <algorithm>

namespace aw::csgo::ui {
using aw::hk::Button;
using aw::ui::ObjectBase;
using aw::ui::ObjectUpdate;
using aw::ui::Rect;

GameSceneView::GameSceneView(ObjectBase* parent, mod::GameScene* scene) : Object(parent), scene(scene) {}
GameSceneView::~GameSceneView() = default;
bool GameSceneView::AllowVarHelper() { return false; }

void GameSceneView::Update(ObjectUpdate& update) {
    const auto box = CalcRect(update);
    if (!update.disabled) {
        scene->requested = true;
        auto& list = update.render->GetRenderList();
        {
            auto preview = scene->preview;
            auto* target = scene->target;
            if (preview && target && target->handles && *target->handles && (*target->handles)->native) {
                preview->AttachTexture((*target->handles)->native);
                gfx::CanvasRect image(&list, preview.Get());
                image.SetColor(tint);
                image.DrawFilled(box);
            }
        }
        const auto& scissor = list.GetScissor();
        const Rect clip{scissor.x, scissor.y, scissor.w, scissor.h};
        const auto* lock = update.objectMgr->locked;
        const bool hover = (!lock || lock == this) && clip.IsOver(update.cursor) &&
                           box.IsOver(update.cursor) && mouseEnabled;
        if (hover) {
            if (update.input->IsButtonPressed(Button::Mouse1)) {
                rotationCursor = update.originalCursor;
                rotating = true;
            }
            if (update.input->IsButtonPressed(Button::Mouse2)) {
                zoomCursor = update.originalCursor;
                zooming = true;
            }
        }
        const bool capture = hover || rotating || zooming;
        if (cameraEnabled && capture) {
            const float scale = 1.0f / update.CalcDpi(1.0f);
            const float wheel = update.input->GetScrollDelta();
            if (wheel != 0) zoom = std::clamp(zoom - wheel * 0.1f, minZoom, maxZoom);
            if (rotating && update.input->IsButtonDown(Button::Mouse1)) {
                angles.pitch += (update.originalCursor.y - rotationCursor.y) * scale * pitchScale;
                angles.yaw -= (update.originalCursor.x - rotationCursor.x) * scale;
                angles.pitch = AngleNormalize(std::clamp(angles.pitch, minAngles.pitch, maxAngles.pitch));
                angles.yaw = AngleNormalize(std::clamp(angles.yaw, minAngles.yaw, maxAngles.yaw));
                angles.roll = AngleNormalize(std::clamp(0.0f, minAngles.roll, maxAngles.roll));
                rotationCursor = update.originalCursor;
            } else rotating = false;
            if (zooming && update.input->IsButtonDown(Button::Mouse2)) {
                const float drag = static_cast<float>(update.originalCursor.y - zoomCursor.y) / update.CalcDpi(600);
                zoom = std::clamp(zoom - maxZoom * drag, minZoom, maxZoom);
                zoomCursor = update.originalCursor;
            } else zooming = false;
        }
        scene->distance = scene->baseDistance * zoom;
        scene->angles = angles;
        if (capture) update.objectMgr->SetObjectLock(this);
        else if (update.objectMgr->locked == this) update.objectMgr->SetObjectLock(nullptr);
    }
    update.origin.y += box.h;
}
}
