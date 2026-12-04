#include "antiaimselect.hpp"
#include "menu_pages.hpp"
#include "gamesceneview.hpp"
#include "vis_chams_builder.hpp"
#include "weapon_menu_controls.hpp"
#include "../aw-core-x86/angletype.hpp"
#include "../aw-core-x86/round.hpp"
#include "../aw-core-x86/string.hpp"
#include "../aw-hk-x86/inputbase.hpp"
#include "../aw-ui-x86/objectmgr.hpp"
#include "../aw-ui-x86/objectupdate.hpp"
#include "../csgo-sdk-x86/memalloc.hpp"
#include "../csgo-sdk-x86/netvarcompress.hpp"
#include "../csgo-x86/draw_chams_model.hpp"
#include "../csgo-x86/gamescene_renderer.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fmt/format.h>

namespace aw::csgo::ui {
using aw::ui::ObjectFlag;
using aw::ui::ObjectUpdate;
using aw::ui::Rect;

const char* AntiAimStyleName[5]{"Off", "Backward", "Spinbot", "Desync", "Desync Jitter"};

AntiAimSelection::AntiAimSelection(aw::ui::ObjectBase* parent, RageAntiAimTab* page)
    : Object(parent), page(page), primaryState(&bones, nullptr), secondaryState(&bones, nullptr) {
    rect.w = 128;
    rect.h = 208;
    scene = mod::g_gameSceneRenderer->CreateScene();
    scene->width = 128;
    scene->height = 168;
    scene->distance = scene->baseDistance = 72;
    scene->fov = 45;
    view = std::make_unique<GameSceneView>(this, scene.get());
    view->SetRect(0, 0, 128, 168);
    view->angles = {15, 0, 0};
    view->zoom = 1.6f;
    view->mouseEnabled = false;

    auto makeModel = [this] {
        auto model = std::make_unique<AntiAimSelectionEntity>(this);
        model->SetBaseModel("models/player/custom_player/legacy/tm_leet_variantd.mdl");
        model->AddMergedModel("models/weapons/w_snip_g3sg1.mdl");
        model->SetOrigin({0, 0, -32});
        return model;
    };
    primary = makeModel();
    secondary = makeModel();
    bones.origin = primary->origin;
    auto material = [this](gfx::Color visible, ChamsMaterialType base, ChamsMaterialType overlay) {
        auto builder = std::make_unique<VisualsChamsBuilder>(this, ChamsEntityType::Player);
        builder->SetDefaultColors({147, 149, 166, 150}, visible, {255, 255, 255, 25});
        builder->SetDefaultMaterials(ChamsMaterialType::Off, base, overlay);
        builder->SetFlag(ObjectFlag::Hidden, true, false);
        builder->SetFlag(ObjectFlag::SkipConfig, true, false);
        return builder;
    };
    primaryMaterial = material({0, 21, 255, 255}, ChamsMaterialType::Textured, ChamsMaterialType::Off);
    secondaryMaterial = material({191, 194, 223, 200}, ChamsMaterialType::Flat, ChamsMaterialType::Wireframe);
    scene->AttachEntity(primary.get());
    scene->AttachEntity(secondary.get());
    rotation = detail::makeSlider(this, "Rotation Offset", "rotation", nullptr, -58, 58, 2, 58, aw::ui::SliderFormatDegrees);
    rotation->SetRect(-16, 176, rect.w + 32, 32);
    spinSpeed = detail::makeSlider(this, "Spinbot Speed", "spinspeed", nullptr, 1, 720, 1, 60, aw::ui::SliderFormatRPM);
    spinSpeed->SetRect(-16, 176, rect.w + 32, 32);
}

AntiAimSelection::~AntiAimSelection() = default;

void AntiAimSelectionEntity::PreDrawModel(hk::DrawModel& event) {
    mod::DrawChamsModel draw(event);
    draw.type = 4;
    if (this == owner->primary.get()) draw.settings = owner->primaryMaterial.get();
    else if (this == owner->secondary.get()) draw.settings = owner->secondaryMaterial.get();
    else return;
    GetModuleSystem()->RunCallbacks(draw);
}

void AntiAimSelection::Load(std::string_view input) {
    if (input.size() >= 2 && input.front() == '"' && input.back() == '"')
        input = input.substr(1, input.size() - 2);
    float value = static_cast<float>(std::atof(std::string(input).c_str()));
    angle = value <= 180 ? std::max(-180.0f, value) : 180;
    const auto space = input.find(' ');
    if (space == input.npos) return;
    for (int i = 0; i < 5; ++i) {
        if (AnsiLowerCompare(input.substr(space + 1), AntiAimStyleName[i])) {
            style = static_cast<AntiAimStyle>(i);
            break;
        }
    }
}
std::string AntiAimSelection::Save() {
    return fmt::format("\"{} {}\"", angle, AntiAimStyleName[static_cast<int>(style)]);
}
void AntiAimSelection::Reset() {
    style = defaultStyle;
    angle = defaultAngle;
}

void AntiAimSelection::SimulateAntiAim(EulerAngles& first, EulerAngles& second, bool& rebuild, float interval) {
    first.roll = second.roll = 0;
    first.pitch = second.pitch = style == AntiAimStyle::Off ? 0 : page->GetPitch(0);
    switch (style) {
    case AntiAimStyle::Off: first.yaw = 0; break;
    case AntiAimStyle::Backward: first.yaw = angle; break;
    case AntiAimStyle::Spinbot:
        spin = std::fmod(spin + spinSpeed->GetValue() * (interval * 360) / 60, 360.0f);
        first.yaw = angle + spin;
        break;
    case AntiAimStyle::Desync:
        first.yaw = second.yaw = angle;
        if (tick & 1) first.roll = rotation->GetValue() > 0 ? -page->GetRoll() : page->GetRoll();
        else {
            rebuild = false;
            first.yaw += rotation->GetValue() * 2;
        }
        break;
    case AntiAimStyle::DesyncJitter:
        first.yaw = second.yaw = angle;
        if (!(tick & 1)) {
            first.yaw += 180 + (180 - rotation->GetValue() * 2) * jitterSide;
            first.roll = page->GetRoll() * jitterSide;
            jitterSide = -jitterSide;
        }
        break;
    }
    second = sdk::NetVarCompressEyeAngles(second);
}

void AntiAimSelection::SimulateAnimState(ObjectUpdate& update) {
    constexpr float interval = 1.0f / 64;
    accumulator += update.deltaSeconds;
    if (accumulator < interval) return;
    int elapsed = static_cast<int>(std::floor(accumulator * 64));
    accumulator -= elapsed * static_cast<double>(interval);
    for (int i = 0; i < std::clamp(elapsed, 1, 3); ++i) {
        mod::ReplicatedPlayerLock lock(&bones, playerHdr.get(), weaponHdr.get(), interval, simulationTime);
        float velocity = std::sin(simulationTime * 0.62831855f) * 215;
        bones.velocity.x = std::min(velocity, 0.11f);
        bones.walking = velocity <= 0.11f;
        bones.buttons = bones.walking ? 8 : 0;
        EulerAngles first, second;
        bool rebuild = true;
        SimulateAntiAim(first, second, rebuild, interval);
        primaryState.Update(first.yaw, first.pitch);
        secondaryState.Update(second.yaw, second.pitch);
        if (rebuild) {
            bones.SetupBones(bones.origin, primaryState.angles, first, primaryState.pose, primaryState.layers, primaryBones, 0xfff00);
            bones.SetupBones(bones.origin, secondaryState.angles, second, secondaryState.pose, secondaryState.layers, secondaryBones, 0xfff00);
        }
        simulationTime += interval;
        ++tick;
    }
}

void AntiAimSelection::UpdateModel(ObjectUpdate& update) {
    auto load = [](Model& slot, sdk::StudioHdr* studio) {
        if (slot || !studio) return;
        auto* allocator = sdk::GetMemAlloc();
        auto* model = static_cast<sdk::ModelHdr*>(allocator->vtable->allocate(allocator, sizeof(sdk::ModelHdr)));
        reinterpret_cast<void (__thiscall *)(sdk::ModelHdr*)>(sdk::ModelHdr::m_Constructor)(model);
        using Initialize = void (__thiscall *)(sdk::ModelHdr*, sdk::StudioHdr*, sdk::MDLCache*);
        reinterpret_cast<Initialize>(sdk::ModelHdr::m_Init)(model, studio, sdk::MDLCache::Get());
        slot = Model(model, sdk::ModelHdr::Destruct);
    };
    load(playerHdr, primary->base.header);
    load(weaponHdr, primary->merged.front().header);
    if (!playerHdr || !weaponHdr) return;
    secondary->enabled = style == AntiAimStyle::Desync || style == AntiAimStyle::DesyncJitter;
    SimulateAnimState(update);
    primary->bones = primaryBones;
    secondary->bones = secondaryBones;
}

void AntiAimSelection::Update(ObjectUpdate& update) {
    Rect bounds = CalcRect(update);
    Rect circle{bounds.x, bounds.y + update.CalcDpi(16), bounds.w, bounds.w};
    UpdateButtons(update, {circle.x, circle.y + circle.h, circle.w, update.CalcDpi(24)});
    view->tint = style == AntiAimStyle::Off ? gfx::Color{64, 64, 64, 128} : gfx::Color{255, 255, 255, 255};
    int cx = circle.x + circle.w / 2, cy = circle.y + circle.h / 2;
    float cursorAngle = RadToDeg(-std::atan2(float(update.originalCursor.y - cy), float(update.originalCursor.x - cx)));
    if (circle.IsOver(update.cursor)) {
        if (update.input->IsButtonPressed(aw::hk::Button::Mouse1)) {
            dragging = true;
            dragOffset = angle - cursorAngle;
            update.objectMgr->SetObjectLock(this);
        }
        hover = std::min(1.0f, hover + update.deltaSeconds * 15);
    } else hover = std::max(0.0f, hover - update.deltaSeconds * 7.5f);
    if (!update.state74 || !update.input->IsButtonDown(aw::hk::Button::Mouse1)) {
        dragging = false;
        if (update.objectMgr->locked == this) update.objectMgr->SetObjectLock(nullptr);
    }
    if (dragging && style != AntiAimStyle::Spinbot) {
        hover = 1;
        angle = RoundFloat(AngleNormalize(cursorAngle + dragOffset), 1);
    }
    UpdateModel(update);
    DrawRadius(update, circle, bounds, float(cx), float(cy));
    rotation->SetFlag(ObjectFlag::Hidden, style != AntiAimStyle::Desync && style != AntiAimStyle::DesyncJitter, false);
    spinSpeed->SetFlag(ObjectFlag::Hidden, style != AntiAimStyle::Spinbot, false);
    auto next = update.origin;
    next.y += update.CalcDpi(rect.h);
    ObjectBase::Update(update);
    update.origin = next;
}
} // namespace aw::csgo::ui
