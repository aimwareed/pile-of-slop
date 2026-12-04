#include "replicated_animation.hpp"
#include "replicated_record.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include <algorithm>

namespace aw::csgo::sdk {
unsigned int ATTACHMENT_FLAG_WORLD_ALIGN = 0x10000;
}

namespace aw::csgo::mod {
ReplicatedBoneStateBackup::ReplicatedBoneStateBackup(ReplicatedBoneState* bones)
    : state(bones), origin(bones->origin), previousOrigin(bones->previousOrigin),
      velocity(bones->velocity), previousVelocity(bones->previousVelocity), estimatedVelocity(bones->estimatedVelocity),
      serverTime(bones->serverTime), simulationTime(bones->simulationTime), ground(bones->ground), flags(bones->flags) {}
ReplicatedBoneStateBackup::~ReplicatedBoneStateBackup() {
    state->origin = origin;
    state->previousOrigin = previousOrigin;
    state->velocity = velocity;
    state->previousVelocity = previousVelocity;
    state->estimatedVelocity = estimatedVelocity;
    state->serverTime = serverTime;
    state->simulationTime = simulationTime;
    state->ground = ground;
    state->flags = flags;
}

void ReplicatedBoneState::UpdateFromCSPlayer(sdk::CSPlayer* player, float interval, float time) {
    using namespace sdk;
    const bool sample = interval > 0 || interval == -1;
    const bool isLocal = player == GetLocalPlayer();
    if (sample) {
        previousOrigin = origin;
        origin = player->Property<Vector3>(BaseEntity::__prop_GetOrigin);
        previousFlags = currentFlags;
        currentFlags = player->Property<int>(BasePlayer::__prop_GetFlags);
        previousVelocity = velocity;
        if (interval <= 0) velocity = {};
        else if (isLocal) player->EstimateAbsVelocity(velocity);
        else {
            float previousZ = previousOrigin.z;
            if (!(currentFlags & 1) && ((currentFlags ^ previousFlags) & 4))
                previousZ += (currentFlags & 4) ? 9.0f : -9.0f;
            const float inverse = 1.0f / interval;
            velocity = {(origin.x - previousOrigin.x) * inverse, (origin.y - previousOrigin.y) * inverse,
                        (origin.z - previousZ) * inverse};
            if (currentFlags & 1) velocity.z = 0;
            else velocity.z -= sv_gravity->SilentGetFloat() * interval * 0.5f;
        }
        estimatedVelocity = velocity;
    }
    if (time == -1) {
        simulationTime = isLocal ? player->GetTimeBase() : player->Property<float>(BaseEntity::__prop_GetSimulationTime);
    } else if (time > 0) simulationTime = time;
    serverTime = g_serverState->GetTimeBase();
    viewOffset = player->ReplicateViewOffset();
    scale = player->Property<int>(BaseAnimating::__prop_GetModelScaleType) ? 1 : player->Property<float>(BaseAnimating::__prop_GetModelScale);
    collisionGroup = player->Property<int>(BaseEntity::__prop_GetCollisionGroup);
    model = player->GetModelPtr();
    team = player->GetTeamNumber();
    duckAmount = player->Property<float>(BasePlayer::__prop_GetDuckAmount);
    thirdPersonRecoil = player->Property<float>(CSPlayer::__prop_GetThirdpersonRecoil);
    local = isLocal;
    buttons = player->Property<int>(player->__offset_GetButtons());
    strafing = player->Property<bool>(CSPlayer::__prop_IsStrafing);
    walking = player->Property<bool>(CSPlayer::__prop_IsWalking);
    scoped = player->Property<bool>(CSPlayer::__prop_IsScoped);
    moveState = player->Property<int>(CSPlayer::__prop_GetMoveState);
    moveType = player->Property<unsigned char>(BaseEntity::__prop_GetMoveType);
    flags = player->Property<int>(BasePlayer::__prop_GetFlags);
    ground = player->Property<BaseHandle>(player->__offset_GetGroundEntity());
    modelIndex = player->Property<int>(600);
    ladderNormal = player->Property<Vector3>(BasePlayer::__prop_GetLadderNormal);
    defusing = team == 3 && player->Property<bool>(CSPlayer::__prop_IsDefusing);
    hasDefuser = team == 3 && player->Property<bool>(CSPlayer::__prop_HasDefuser);
    std::copy_n(&player->Property<float>(player->__offset_GetEncodedController()), 4, boneControllers);

    if (sample && !local && !(flags & 1) && origin.z > previousOrigin.z && previousVelocity.z < 0) {
        flags |= 1;
        ground = GetWorldEntityHandle();
    }
    if (auto* collision = player->vtable->getCollideable(player)) {
        mins = collision->vtable->mins(collision);
        maxs = collision->vtable->maxs(collision);
    }
    auto* active = player->Property<BaseHandle>(BaseCombatCharacter::__prop_GetActiveWeapon).Get();
    weaponModel = nullptr;
    if (player->Property<bool>(CSPlayer::m_useNewAnimState) && active) {
        auto* world = static_cast<BaseAnimating*>(active->Property<BaseHandle>(BaseCombatWeapon::__prop_GetWeaponWorldModel).Get());
        if (world) {
            auto* header = world->GetModelPtr();
            if (header && header->SequenceCount() > 2) {
                weaponModel = world->GetModelPtr();
                if (weaponModel) merge.Init(weaponModel, model);
            }
        }
    }
    head = player->LookupBone("head_0");
    spine = player->LookupBone("spine_3");
    ankleLeft = player->LookupBone("ankle_L");
    ankleRight = player->LookupBone("ankle_R");
    auto* anim = player->GetAnimState();
    animSetVersion = anim ? anim->animSetVersion : -1;
    weaponType = 0;
    itemDefinition = 42;
    if (active) {
        auto* item = reinterpret_cast<WeaponCSBase*>(active);
        weaponType = item->GetCSWpnData()->type;
        itemDefinition = item->GetItemDefinitionIndex();
    }
}

void ReplicatedBoneState::SetupBones_DispatchOnly(ReplicatedAnimLayers& layers) {
    if (!IsValid() || !weaponModel || !weaponModel->studio) return;
    for (int i = 0; i < layers.count; ++i) {
        auto* layer = layers.GetOverlay(i, true);
        if (layer->sequence > 1 && layer->weight > 0)
            UpdateDispatchLayer(layer, weaponModel, layer->sequence);
    }
}

void ReplicatedBoneState::SetupBones_AttachmentHelper(Matrix3x4* bones, std::vector<sdk::AttachmentData>& attachments) {
    if (!IsValid()) return;
    const int count = model->virtualModel ? model->virtualModel->attachmentCount : model->studio->attachmentCount;
    const auto& globals = sdk::GlobalVars::Client();
    for (int i = 0; i < count; ++i) {
        auto source = model->GetAttachment(i);
        int bone = source.localBone;
        if (const auto* combined = model->virtualModel) {
            bone = combined->groups[combined->attachments[i].group].masterBone[bone];
            if (bone == -1) bone = 0;
        }
        Matrix3x4 localMatrix = source.local;
        Matrix3x4 world;
        if (source.flags & sdk::ATTACHMENT_FLAG_WORLD_ALIGN) {
            world.SetIdentityMatrix();
            world.SetPosition(localMatrix.Position().Transform(bones[bone]));
        } else {
            world = localMatrix.ConcatTransforms(bones[bone]);
        }
        if (attachments.size() <= static_cast<std::size_t>(i)) attachments.resize(i + 1);
        auto& data = attachments[i];
        const int previousFrame = static_cast<int>(data.frame << 1) >> 1;
        if (globals.frametime > 0 && previousFrame > 0 && previousFrame == globals.framecount - 1) {
            const auto previous = data.world.Position();
            const auto current = world.Position();
            const float inverse = 1 / globals.frametime;
            data.velocity = {(current.x - previous.x) * inverse, (current.y - previous.y) * inverse,
                             (current.z - previous.z) * inverse};
        } else data.velocity = {};
        data.flags &= ~1u;
        data.frame = (data.frame & 0x80000000u) | (static_cast<unsigned>(globals.framecount) & 0x7fffffffu);
        data.world = world;
    }
}
} // namespace aw::csgo::mod
