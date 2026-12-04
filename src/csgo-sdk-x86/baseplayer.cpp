#include "baseplayer.hpp"
#include "globalvars.hpp"
#include "interface.hpp"

namespace aw::csgo::sdk {
ClientEntityList* ClientEntityList::s_ptr = GetDynamic();
ClientEntityList* ClientEntityList::Get() { return s_ptr; }
ClientEntityList* ClientEntityList::GetDynamic() {
    return static_cast<ClientEntityList*>(GetModuleInterface(0xc9f4e76b, 0xe1b7d6ad));
}

RecvTable* BasePlayer::__init_DT_BasePlayer() { return GetRecvTableInternal(0xa20a9c95); }
RecvTable* BasePlayer::__table_DT_BasePlayer = __init_DT_BasePlayer();
int BasePlayer::__init_GetObserverTarget() { return GetRecvPropOffset(__table_DT_BasePlayer, 0x0a9d6db9); }
int BasePlayer::__init_GetFlags() { return GetRecvPropOffset(__table_DT_BasePlayer, 0x291a86b9); }
int BasePlayer::__init_GetLifeState() { return GetRecvPropOffset(__table_DT_BasePlayer, 0xd90493e2); }
int BasePlayer::__init_GetTickBase() { return GetRecvPropOffset(__table_DT_BasePlayer, 0x0eec086d); }
int BasePlayer::__prop_GetObserverTarget = __init_GetObserverTarget();
int BasePlayer::__prop_GetFlags = __init_GetFlags();
int BasePlayer::__prop_GetLifeState = __init_GetLifeState();
int BasePlayer::__prop_GetTickBase = __init_GetTickBase();

int BasePlayer::__init_GetAimPunchAngle() { return GetRecvPropOffset(__table_DT_BasePlayer, 0x3c3f3984); }
int BasePlayer::__init_GetAimPunchAngleVel() { return GetRecvPropOffset(__table_DT_BasePlayer, 0x95202a66); }
int BasePlayer::__init_GetDefaultFOV() { return GetRecvPropOffset(__table_DT_BasePlayer, 0xfbb37bb2); }
int BasePlayer::__init_GetDuckAmount() { return GetRecvPropOffset(__table_DT_BasePlayer, 0x9bb8e336); }
int BasePlayer::__init_GetDuckSpeed() { return GetRecvPropOffset(__table_DT_BasePlayer, 0xcc98c3ab); }
int BasePlayer::__init_GetFinalPredictedTick() { return GetRecvPropOffset(__table_DT_BasePlayer, 0xeec086d) + 4; }
int BasePlayer::__init_GetFOV() { return GetRecvPropOffset(__table_DT_BasePlayer, 0x783b0bcd); }
int BasePlayer::__init_GetHealth() { return GetRecvPropOffset(__table_DT_BasePlayer, 0xa1b91d87); }
int BasePlayer::__init_GetLadderNormal() { return GetRecvPropOffset(__table_DT_BasePlayer, 0x784197f2); }
int BasePlayer::__init_GetMaxSpeed() { return GetRecvPropOffset(__table_DT_BasePlayer, 0xf1ec92c6); }
int BasePlayer::__init_GetObserverMode() { return GetRecvPropOffset(__table_DT_BasePlayer, 0x7c850fee); }
int BasePlayer::__init_GetPlayerState() { return GetRecvPropOffset(__table_DT_BasePlayer, 0x2ae2467a); }
int BasePlayer::__init_GetViewModels() { return GetRecvPropOffset(__table_DT_BasePlayer, 0xc10bb838); }
int BasePlayer::__init_GetViewOffset() { return GetRecvPropOffset(__table_DT_BasePlayer, 0xeb20a078); }
int BasePlayer::__init_GetViewPunchAngle() { return GetRecvPropOffset(__table_DT_BasePlayer, 0x72a9da46); }
int BasePlayer::__init_GetWaterLevel() { return GetRecvPropOffset(__table_DT_BasePlayer, 0x3041c8df); }

int BasePlayer::__prop_GetAimPunchAngle = __init_GetAimPunchAngle();
int BasePlayer::__prop_GetAimPunchAngleVel = __init_GetAimPunchAngleVel();
int BasePlayer::__prop_GetDefaultFOV = __init_GetDefaultFOV();
int BasePlayer::__prop_GetDuckAmount = __init_GetDuckAmount();
int BasePlayer::__prop_GetDuckSpeed = __init_GetDuckSpeed();
int BasePlayer::__prop_GetFinalPredictedTick = __init_GetFinalPredictedTick();
int BasePlayer::__prop_GetFOV = __init_GetFOV();
int BasePlayer::__prop_GetHealth = __init_GetHealth();
int BasePlayer::__prop_GetLadderNormal = __init_GetLadderNormal();
int BasePlayer::__prop_GetMaxSpeed = __init_GetMaxSpeed();
int BasePlayer::__prop_GetObserverMode = __init_GetObserverMode();
int BasePlayer::__prop_GetPlayerState = __init_GetPlayerState();
int BasePlayer::__prop_GetViewModels = __init_GetViewModels();
int BasePlayer::__prop_GetViewOffset = __init_GetViewOffset();
int BasePlayer::__prop_GetViewPunchAngle = __init_GetViewPunchAngle();
int BasePlayer::__prop_GetWaterLevel = __init_GetWaterLevel();

int BaseEntity::__offset_GetGroundEntity() {
    static int offset;
    if (!offset) offset = GetDataMapOffset(vtable->getPredDescMap(this), 0x363f14f8);
    return offset;
}

int BaseEntity::__offset_GetWaterType() {
    static int offset;
    if (!offset) offset = GetDataMapOffset(vtable->getPredDescMap(this), 0x2d96c447);
    return offset;
}

int BasePlayer::__offset_GetWaterJumpTime() {
    static int offset;
    if (!offset) offset = GetDataMapOffset(vtable->getPredDescMap(this), 0xedd20437);
    return offset;
}

namespace {
template<typename T> const T& fieldAt(const BaseEntity* entity, int offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(entity) + offset);
}
}
float BasePlayer::GetTimeBase() {
    return fieldAt<int>(this, __prop_GetTickBase) * GlobalVars::Client().interval_per_tick;
}
bool BasePlayer::IsAlive() { return fieldAt<unsigned char>(this, __prop_GetLifeState) == 0; }
bool BasePlayer::IsBot() { return (fieldAt<int>(this, __prop_GetFlags) & 0x200) != 0; }
bool BasePlayer::IsOnGround() { return fieldAt<BaseHandle>(this, __offset_GetGroundEntity()).IsValid(); }
const BaseHandle& BasePlayer::GetObserverTarget() const {
    return fieldAt<BaseHandle>(this, __prop_GetObserverTarget);
}

int BasePlayer::__init_IsDucked() { return GetRecvPropOffset(__table_DT_BasePlayer, 0x44330737); }
int BasePlayer::__prop_IsDucked = __init_IsDucked();
int BasePlayer::__init_IsDucking() { return GetRecvPropOffset(__table_DT_BasePlayer, 0x4ad89c90); }
int BasePlayer::__prop_IsDucking = __init_IsDucking();
} // namespace aw::csgo::sdk
