#include "camera.hpp"
#include "replicated_record.hpp"
#include "common_ui.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/slider.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/enginetrace.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"

namespace aw {
template<> csgo::mod::Camera* ModuleWithFactory<csgo::mod::Camera>::CreateModule() {
    return new csgo::mod::impl::Camera();
}
}
namespace aw::csgo::mod::impl {
Camera::Camera() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Camera::OnFrame);
    system->RegisterCallback(this, 1, CallbackFlags::Default, &Camera::OnOverrideView);
    system->RegisterCallback(this, -1, CallbackFlags::Default, &Camera::OnPreCalcView);
    system->RegisterCallback(this, 1, CallbackFlags::Default, &Camera::OnPostCalcView);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Camera::OnAllowThirdPersonCamera);
}
void Camera::OnAllowThirdPersonCamera(hk::AllowThirdPersonCamera& event) {
    auto* engine = sdk::EngineClient::Get();
    if (!engine->vtable->isPlayingDemo(engine)) {
        event.callOriginal = false;
        event.allowed = true;
    }
}
void Camera::OnFrame(gfx::RenderFrame&) {
    if (!g_menuVisuals->IsMasterEnabled()) return;
    auto* engine = sdk::EngineClient::Get();
    if (engine->vtable->isPlayingDemo(engine)) return;
    const bool enabled = g_menuVisualsWorld->thirdPerson->GetValue();
    if (auto* local = sdk::GetLocalPlayer()) {
        auto* input = sdk::Input::s_input;
        const bool observing = local->GetObserverTarget().Get() != nullptr;
        if (observing) {
            if (enabled != lastThirdPerson) {
                auto& mode = local->Property<int>(sdk::BasePlayer::__prop_GetObserverMode);
                if (mode == 4 || mode == 5) mode = 9 - mode;
            }
        } else if (enabled) {
            input->vtable->toThirdPerson(input);
        } else if (input->vtable->isThirdPerson(input, 0)) {
            input->vtable->toFirstPerson(input);
        }
        if (input->vtable->isThirdPerson(input, 0) && observing) input->vtable->toFirstPerson(input);
    }
    lastThirdPerson = enabled;
}
void Camera::OnOverrideView(hk::OverrideView& event) {
    if (!g_menuVisuals->IsMasterEnabled()) return;
    auto* engine = sdk::EngineClient::Get();
    if (engine->vtable->isPlayingDemo(engine)) return;
    auto* local = sdk::GetLocalPlayer();
    auto* input = sdk::Input::s_input;
    if (!local || !local->IsAlive() || !input->vtable->isThirdPerson(input, 0)) return;
    EulerAngles angles;
    engine->vtable->getViewAngles(engine, angles);
    const auto forward = angles.Forward();
    const auto& origin = local->vtable->getAbsOrigin(local);
    const auto offset = local->ReplicateViewOffset();
    Vector3 eye{origin.x + offset.x, origin.y + offset.y, origin.z + offset.z};
    if (auto* entry = g_replicatedState->GetLocalPlayer()) entry->CalcViewPosition(eye);
    const float distance = g_menuVisualsWorld->distance->GetValue();
    Vector3 end{eye.x - forward.x * distance, eye.y - forward.y * distance, eye.z - forward.z * distance};
    sdk::TraceFilterSimple filter(reinterpret_cast<sdk::HandleEntity*>(local), 0);
    const auto trace = sdk::TraceHull(eye, end, {-14,-14,-14}, {14,14,14}, 0x400b, filter.GetBase());
    event.view->origin = trace.end;
    event.view->angles = angles;
}
void Camera::OnPreCalcView(hk::PlayerCalcView& event) {
    auto* target = event.player->GetObserverTarget().Get();
    if (!target) return;
    savedOrigin = target->vtable->getAbsOrigin(target);
    if (target == sdk::GetLocalPlayer() || !g_menuRagebot->IsMasterEnabled() || !g_menuRageAimbot->resolver->GetValue()) return;
    auto* player = target->IsA<sdk::CSPlayer>(true) ? static_cast<sdk::CSPlayer*>(target) : nullptr;
    if (auto* entry = g_replicatedState->GetPlayer(player)) sdk::BaseEntity::m_SetAbsOrigin(target, entry->GetAbsOrigin());
}
void Camera::OnPostCalcView(hk::PlayerCalcView& event) {
    if (auto* target = event.player->GetObserverTarget().Get()) sdk::BaseEntity::m_SetAbsOrigin(target, savedOrigin);
    auto* input = sdk::Input::s_input;
    if (input->vtable->isThirdPerson(input, 0) || !event.player->IsAlive()) return;
    auto* entry = g_replicatedState->GetPlayer(event.player);
    if (entry && entry->GetType() == ReplicatedType::Local)
        static_cast<ReplicatedLocalPlayer*>(entry)->CalcViewPosition(*event.origin);
}
}
