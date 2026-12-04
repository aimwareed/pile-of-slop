#include "replicated_player.hpp"
#include "localmove.hpp"
#include "common_ui.hpp"
#include "tracehitchance.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/grenade.hpp"
#include "../csgo-sdk-x86/netvarcompress.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include <algorithm>

namespace aw::csgo::sdk {
int BaseCombatWeapon::__offset_IsInReload() {
    static int offset;
    auto* entity = reinterpret_cast<BaseEntity*>(this);
    if (!offset) offset = GetDataMapOffset(entity->vtable->getPredDescMap(entity), 0x33c09a8a);
    return offset;
}
}
namespace aw::csgo::mod {
ReplicatedLocalPlayer::ReplicatedLocalPlayer(sdk::CSPlayer* entity)
    : ReplicatedPlayer(entity), transmittedAnimation(&bones, entity) {
    layers.count = 13;
    for (int i = 0; i < layers.count; ++i) layers.layers[i].owner = entity;
}
ReplicatedType ReplicatedLocalPlayer::GetType() { return ReplicatedType::Local; }
EulerAngles& ReplicatedLocalPlayer::GetAbsAngles() { return modelAngles; }
EulerAngles& ReplicatedLocalPlayer::GetEyeAngles() { return eyeAngles; }
std::array<float, 24>& ReplicatedLocalPlayer::GetPoseParams() { return pose; }
ReplicatedAnimLayers& ReplicatedLocalPlayer::GetAnimLayers() { return layers; }
void ReplicatedLocalPlayer::DoAnimationEvent(sdk::PlayerAnimEvent_t event) {
    animation.DoAnimationEvent(event, 0);
    transmittedAnimation.DoAnimationEvent(event, 0);
}
void ReplicatedLocalPlayer::PostDataUpdate(sdk::DataUpdateType) {
    const auto ack = sdk::GetClientState()->CommandField(sdk::BaseClientState::lastoutgoingcommand + 16);
    auto& frame = history[static_cast<unsigned int>(ack) % history.size()];
    frame.animation.ProcessNetworkedLayers(networkLayers, true);
    frame.transmitted.ProcessNetworkedLayers(networkLayers, true);
}
void ReplicatedLocalPlayer::PreMove(sdk::UserCmd*) {
    wasGrounded = player->IsOnGround();
    previousShots = player->Property<int>(sdk::CSPlayer::__prop_GetShotsFired);
    auto* weapon = player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
    if (weapon) {
        previousAttackTime = weapon->Property<float>(sdk::BaseCombatWeapon::__prop_GetNextPrimaryAttack);
        reloading = weapon->Property<bool>(reinterpret_cast<sdk::BaseCombatWeapon*>(weapon)->__offset_IsInReload());
        pinPulled = weapon->IsBaseClass(sdk::BaseCSGrenade::__table_DT_BaseCSGrenade, true) &&
                    weapon->Property<bool>(sdk::BaseCSGrenade::__prop_IsPinPulled);
    } else {
        previousAttackTime = 0;
        reloading = false;
    }
}
void ReplicatedLocalPlayer::PostMove(sdk::UserCmd* command) {
    auto angles = command->viewAngles;
    angles.pitch = CalcTargetPitch();
    CalcEyePosition(eyePosition, angles);
}
void ReplicatedLocalPlayer::ResimulatePredictedFrame(int command) {
    auto& frame = history[static_cast<unsigned int>(command) % history.size()];
    PostThink(command, frame.angles, frame.sent, frame.updated, false);
}
void ReplicatedLocalPlayer::RestoreEntityToPredictedFrame(int command) {
    auto& frame = history[static_cast<unsigned int>(command) % history.size()];
    if (frame.command != command) return;
    animation.CopyFrom(frame.animation);
    transmittedAnimation.CopyFrom(frame.transmitted);
    sdk::BaseEntity::m_SetAbsAngles(player, animation.angles);
}
void ReplicatedLocalPlayer::PostThink(int command, EulerAngles& angles, bool sendPacket, bool update, bool predicted) {
    ReplicatedPlayerLock lock(&bones, player, predicted ? sdk::GlobalVars::Client().interval_per_tick : 0, player->GetTimeBase());
    PostDataUpdateStart();
    const int buttons = player->Property<int>(player->__offset_GetButtons());
    if ((buttons & 2) && wasGrounded && !player->IsOnGround()) DoAnimationEvent(static_cast<sdk::PlayerAnimEvent_t>(8));
    if (auto* weapon = player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get()) {
        const int reloadOffset = reinterpret_cast<sdk::BaseCombatWeapon*>(weapon)->__offset_IsInReload();
        if (!reloading && weapon->Property<bool>(reloadOffset)) {
            DoAnimationEvent(static_cast<sdk::PlayerAnimEvent_t>(9));
        } else if (weapon->IsBaseClass(sdk::BaseCSGrenade::__table_DT_BaseCSGrenade, true)) {
            if (!(buttons & 1) && pinPulled && !weapon->Property<bool>(sdk::BaseCSGrenade::__prop_IsPinPulled)) {
                const bool highThrow = weapon->Property<float>(sdk::BaseCSGrenade::__prop_GetThrowStrength) > 0.33f;
                DoAnimationEvent(static_cast<sdk::PlayerAnimEvent_t>(highThrow ? 7 : 17));
            }
        } else if ((buttons & 1) && player->Property<int>(sdk::CSPlayer::__prop_GetShotsFired) > previousShots) {
            DoAnimationEvent(static_cast<sdk::PlayerAnimEvent_t>(0));
        }
    }
    animation.Update(angles.yaw, angles.pitch);
    if (predicted) {
        bones.SetupBones(bones.origin, animation.angles, angles, animation.pose, animation.layers, predictedBones.data(), 0x300);
    } else {
        bones.SetupBones_DispatchOnly(animation.layers);
    }
    if (sendPacket) {
        transmittedAngles = sdk::NetVarCompressEyeAngles(angles);
        transmittedAnimation.Update(transmittedAngles.yaw, transmittedAngles.pitch);
        if (update) {
            transmittedOrigin = bones.origin;
            if (!predicted || g_menuVisualsWorld->smoothGhost->GetValue()) {
                bones.SetupBones_DispatchOnly(transmittedAnimation.layers);
            } else {
                bones.SetupBones(bones.origin, transmittedAnimation.angles, transmittedAngles, transmittedAnimation.pose,
                                 transmittedAnimation.layers, transmittedBones.data(), 0xfff00);
            }
            modelAngles = animation.angles;
            eyeAngles = angles;
            layers = animation.layers;
            pose = animation.pose;
        }
    }
    PostDataUpdateEnd();
    player->Property<int>(sdk::BaseAnimating::__prop_GetSequence) = 0;
    player->Property<float>(player->__offset_GetPlaybackRate()) = 0;
    player->Property<float>(sdk::BaseAnimating::__prop_GetCycle) = 0;
    sdk::BaseEntity::m_SetAbsAngles(player, animation.angles);
    auto& frame = history[static_cast<unsigned int>(command) % history.size()];
    frame.command = command;
    frame.angles = angles;
    frame.sent = sendPacket;
    frame.updated = update;
    frame.animation.CopyFrom(animation);
    frame.transmitted.CopyFrom(transmittedAnimation);
}
void ReplicatedLocalPlayer::SetupFakeBones(Matrix3x4* output) {
    ReplicatedPlayerLock lock(&bones, player, 0, sdk::GlobalVars::Client().curtime);
    bones.SetupBones(player->vtable->getAbsOrigin(player), transmittedAnimation.angles, transmittedAngles,
                     transmittedAnimation.pose, transmittedAnimation.layers, output, 0xfff00);
}
void ReplicatedLocalPlayer::CalcEyePosition(Vector3& eye, const EulerAngles& angles) {
    ReplicatedPlayerLock lock(&bones, player, 0, 0);
    const auto pitchParam = static_cast<sdk::animstate_pose_param_idx_t>(7);
    const float oldPitch = animation.GetPoseMappingParameter(pitchParam);
    const float pitch = angles.pitch > 180 ? angles.pitch - 360 : angles.pitch;
    animation.SetPoseMappingParameter(pitchParam, std::clamp(pitch, -90.0f, 90.0f));
    alignas(16) std::array<Matrix3x4, 256> matrices;
    bones.SetupBones(player->vtable->getAbsOrigin(player), animation.angles, angles, animation.pose, animation.layers, matrices.data(), 0x300);
    const auto& origin = player->vtable->getAbsOrigin(player);
    const auto view = player->ReplicateViewOffset();
    eye = {origin.x + view.x, origin.y + view.y, origin.z + view.z};
    animation.ModifyEyePosition(eye, matrices.data());
    animation.SetPoseMappingParameter(pitchParam, oldPitch);
}
float ReplicatedLocalPlayer::CalcTargetPitch() {
    Vector3 sum;
    int count = 0;
    for (int i = 1; i < sdk::GlobalVars::Client().maxClients; ++i) {
        auto* list = sdk::ClientEntityList::Get();
        auto* entity = list->vtable->getClientEntity(list, i);
        if (!entity || !entity->IsA<sdk::CSPlayer>(true)) continue;
        auto* other = static_cast<sdk::CSPlayer*>(entity);
        if (other->networkable.vtable->isDormant(&other->networkable) || !other->IsAlive() || !player->IsEnemyTo(other))
            continue;
        const auto& origin = other->vtable->getAbsOrigin(other);
        const auto offset = other->ReplicateViewOffset();
        sum.x += (origin.x + offset.x) - eyePosition.x;
        sum.y += (origin.y + offset.y) - eyePosition.y;
        sum.z += (origin.z + offset.z) - eyePosition.z;
        ++count;
    }
    if (!count) return 0;
    const float scale = 1.0f / count;
    return Vector3{sum.x * scale, sum.y * scale, sum.z * scale}.Angles().pitch;
}
void ReplicatedLocalPlayer::CalcViewPosition(Vector3& eye) {
    auto angles = transmittedAngles;
    angles.pitch = CalcTargetPitch();
    CalcEyePosition(eye, angles);
    if (animation.GetLayerWeight(sdk::WholeBody) != 0 && static_cast<int>(animation.GetLayerActivity(sdk::WholeBody)) == 978)
        eye.z = player->vtable->getAbsOrigin(player).z + player->Property<Vector3>(sdk::BasePlayer::__prop_GetViewOffset).z;
    if (g_ragebot->IsActive(nullptr) && g_antiaim->IsFakeDucking())
        eye.z = player->vtable->getAbsOrigin(player).z + 64;
}
}
