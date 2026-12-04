#include "legit_aimbot.hpp"
#include "common_modules.hpp"
#include "cheatsecurity.hpp"
#include "replicated_gamestate.hpp"
#include "replicated_player.hpp"
#include "serverstate.hpp"
#include "tracehidedirection.hpp"
#include "traceknifeattack.hpp"
#include "../aw-core-x86/simplerandom.hpp"
#include "../aw-core-x86/sincos.hpp"
#include "../aw-ui-x86/keybox.hpp"
#include "../aw-ui-x86/radio.hpp"
#include "../aw-ui-x86/slider.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include "../csgo-ui-x86/weapongroupbox.hpp"
#include <algorithm>
#include <cmath>
#include <new>

namespace aw {
template<> csgo::mod::LegitAimbot* ModuleWithFactory<csgo::mod::LegitAimbot>::CreateModule() {
    return new (std::nothrow) csgo::mod::impl::LegitAimbot();
}
}

namespace aw::csgo::mod {
LegitAimbot* g_legitbot;

namespace impl {
LegitAimbot::LegitAimbot() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &LegitAimbot::OnInit);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &LegitAimbot::OnPostMove);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &LegitAimbot::OnPreMove);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &LegitAimbot::OnRender);
}

bool LegitAimbot::IsActive() {
    return g_menuLegitbot->IsMasterEnabled();
}

float LegitAimbot::GetBacktrackingTime() {
    if (g_menuLegitSemirage->backtracking->GetValue()) return 1.0f;
    return g_menuLegitOther->backtrack->GetValue() * 0.001f;
}

void LegitAimbot::OnInit(CommonInit&) {
    timer.Start(PerfTimer::GetCounter());
}

void LegitAimbot::OnRender(gfx::RenderFrame&) {
    const auto key = g_menuLegitAimbot->toggleKey->GetValue();
    if (key == aw::hk::Button::None) toggled = true;
    else if (g_input->IsButtonPressedFiltered(key)) toggled = !toggled;
}

void LegitAimbot::UpdateWeaponConfig(sdk::CSPlayer* player) {
    auto* entity = player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
    if (!entity) return;
    const auto category = ui::WeaponGroupbox::FromCSWeapon(reinterpret_cast<sdk::WeaponCSBase*>(entity));
    g_menuLegitWeapon->UpdateWeapon(category);
    g_menuLegitTriggerbot->UpdateWeapon(category);
    g_menuLegitAimbot->UpdateWeapon(category);
}

void LegitAimbot::OnPreMove(LocalPreMove& event) {
    if (!g_menuLegitbot->IsMasterEnabled() || !sdk::IsLocalPlayerAlive()) return;
    UpdateWeaponConfig(event.player);
    if (!g_localMovement->IsWalking(event.player) || (event.input->buttons & 2)) return;

    auto& command = *event.command;
    constexpr int walk = 0x20000;
    if (g_menuLegitOther->walkCustom->GetValue() && (event.input->buttons & walk)) {
        command.buttons &= ~walk;
        const float forward = command.forwardMove, side = command.sideMove;
        if (std::sqrt(side * side + forward * forward) > 0.0f) {
            float speed = g_menuLegitOther->walkSpeed->GetValue();
            if (command.buttons & 4) speed *= 2.9411764f;
            float sine, cosine;
            SinCos(std::atan2(forward, side), &sine, &cosine);
            command.forwardMove = sine * speed;
            command.sideMove = cosine * speed;
        }
    }
    if (g_menuLegitOther->quickStop->GetValue() && !event.IsInputMoving())
        g_localMovement->CounterStrafe(event);
}

void LegitAimbot::CalcSmoothDelta(EulerAngles& delta) {
    const auto category = g_menuLegitWeapon->aiming->effectiveCategory;
    const float smooth = std::max(tickScale, g_menuLegitWeapon->smooth[category]->GetValue());
    const int mode = g_menuLegitWeapon->smoothType[category]->GetValue();
    float scale;
    if (mode == 0) {
        scale = tickScale / smooth;
    } else if (mode == 1) {
        const float length = std::max(std::sqrt(delta.yaw * delta.yaw + delta.pitch * delta.pitch), 0.01f);
        const float inverse = 1.0f / length;
        delta.pitch *= inverse;
        delta.yaw *= inverse;
        delta.roll *= inverse;
        constexpr double samplesPerSecond = 1.0 / static_cast<double>(0.1f);
        const int sample = static_cast<int>(elapsed * samplesPerSecond);
        SimpleRandomBase<SimpleRandomBase32> random(static_cast<int>(static_cast<unsigned>(sample) ^ 0xa0000000u));
        scale = std::min(tickScale / (random.Float(-0.1f, 0.1f) + smooth), length);
    } else {
        return;
    }
    delta.pitch *= scale;
    delta.yaw *= scale;
    delta.roll *= scale;
}

void LegitAimbot::SetViewAngles(sdk::UserCmd* command) {
    auto& angles = command->viewAngles;
    angles.Validate();
    angles.Normalize();
    angles.Clamp();
    auto* engine = sdk::EngineClient::Get();
    engine->vtable->setViewAngles(engine, angles);
}

void LegitAimbot::AntiAim(sdk::UserCmd* command) {
    auto& settings = *g_menuLegitSemirage;
    const int type = settings.type->GetValue();
    if (g_input->IsButtonDownFiltered(settings.offKey->GetValue())) {
        directionMode = 0;
    } else if (g_input->IsButtonDownFiltered(settings.autoKey->GetValue())) {
        directionMode = 2;
    } else if (g_input->IsButtonDownFiltered(settings.leftKey->GetValue())) {
        side = 1;
        directionMode = 1;
    } else if (g_input->IsButtonDownFiltered(settings.rightKey->GetValue())) {
        side = -1;
        directionMode = 1;
    }
    if (directionMode == 0) return;
    if (directionMode == 2) {
        TraceHideDirection traceSide(move->player, move->eyePosition);
        float yaw;
        const auto direction = traceSide.CalcHideDirection(&targeting, &yaw);
        if (direction == HideDirection::Left) side = 1;
        if (direction == HideDirection::Right) side = -1;
    }

    const float currentSide = side;
    auto* local = g_replicatedState->GetLocalPlayer();
    if (!local) return;
    g_serverState->GetRequestData()->choke.Min(1);
    g_serverState->ProcessCreateMoveRequests(*move);
    if (g_serverState->GetTimeBase() > local->animation.nextLowerBodyUpdate && bodyUpdatePhase == 0) {
        bodyUpdatePhase = 1;
        if (type == 1) return;
        command->viewAngles.yaw -= currentSide * 93.0f;
    } else {
        bodyUpdatePhase = 0;
        if (sdk::GetClientState()->CommandField(sdk::BaseClientState::chokedcommands) != 0) return;
        command->viewAngles.yaw += currentSide * 116.0f;
    }
    move->sendPacket = false;
}

void LegitAimbot::OnPostMove(LocalPostMove& event) {
    if (!g_menuLegitbot->IsMasterEnabled() || !sdk::IsLocalPlayerAlive()) return;
    if (g_menuLegitOther->knifeTrigger->GetValue()) {
        TraceKnifeAttack knife;
        if (knife.Init(&targeting, event)) knife.SwingAnyPlayer(event.command, GetBacktrackingTime());
    }
    UpdateWeaponConfig(event.player);
    if (!trace.Init(event.player)) return;
    eyePosition = event.eyePosition;
    viewForward = event.inputAngles.Forward();
    canAttack = primaryReady = false;
    fired = event.fired;
    auto* entity = event.player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
    activeWeapon = reinterpret_cast<sdk::WeaponCSBase*>(entity);
    if (!activeWeapon) return;
    if (activeWeapon->IsHitscan()) {
        hitscanWeapon = activeWeapon;
        const auto now = sdk::GlobalVars::Client().curtime;
        canAttack = now >= event.player->Property<float>(sdk::BaseCombatCharacter::__prop_GetNextAttack);
        primaryReady = canAttack && now >= entity->Property<float>(sdk::BaseCombatWeapon::__prop_GetNextPrimaryAttack);
    }
    move = &event;
    hitPlayer = nullptr;
    elapsed = timer.GetElapsedSeconds();
    auto* command = event.command;
    if (activeWeapon->IsHitscan() && hitscanWeapon && entity->Property<int>(sdk::BaseCombatWeapon::__prop_GetClip1) > 0)
        CreateMove_Weapon(command);

    field1196 = std::numeric_limits<float>::max();
    auto& page = *g_menuLegitSemirage;
    if (page.type->GetValue() != 0 && !g_cheatSecurity->IsValveViewDeltaLimit() &&
        !(command->buttons & 0x20) && !fired && !((command->buttons & 0x801) && primaryReady) &&
        event.player->Property<unsigned char>(sdk::BaseEntity::__prop_GetMoveType) == 2) {
        auto* data = activeWeapon->GetCSWpnData();
        if ((!page.onKnife->GetValue() || !activeWeapon->IsKnife()) &&
            (!page.onGrenade->GetValue() || data->type != 9) &&
            (!page.enemy->GetValue() || IsEnemyAiming(nullptr))) AntiAim(command);
    }
    event.IsFiring();
}
}
}
