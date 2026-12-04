#pragma once

#include "prediction_events.hpp"
#include "replication_events.hpp"
#include "view_events.hpp"
#include "../aw-core-x86/mutex.hpp"
#include "../aw-hk-x86/vtable.hpp"
#include <set>

namespace aw::csgo::hk {
struct PlayerEyePosition : TypedObject<PlayerEyePosition, CallbackVars> {
    sdk::CSPlayer* player;
    Vector3* position;
    const void* caller;
};
struct PlayerEyeAngles : TypedObject<PlayerEyeAngles, CallbackVars> {
    sdk::CSPlayer* player;
    const EulerAngles* angles;
    const void* caller;
};
struct PlayerOnDataChanged : TypedObject<PlayerOnDataChanged, CallbackVars> {
    sdk::ClientNetworkable* networkable;
    sdk::DataUpdateType updateType;
};
struct PlayerUpdateAnimation : TypedObject<PlayerUpdateAnimation, CallbackVars> {
    sdk::CSPlayer* player;
    bool callOriginal;
};

class CSPlayer : public Module<CSPlayer> {
public:
    using UpdateAnimationFn = void (__fastcall *)(sdk::CSPlayer*);
    virtual UpdateAnimationFn GetOrgUpdateClientSideAnimation() = 0;
    virtual void** GetOldVTable() = 0;
};

namespace impl {
class CSPlayer : public hk::CSPlayer {
public:
    CSPlayer();
    ~CSPlayer() override;
    UpdateAnimationFn GetOrgUpdateClientSideAnimation() override;
    void** GetOldVTable() override;
protected:
    static void __fastcall HkCalcView(sdk::CSPlayer*, int, Vector3*, EulerAngles*, float*, float*, float*);
    static void __fastcall HkDataChanged(sdk::ClientNetworkable*, int, sdk::DataUpdateType);
    static const EulerAngles* __fastcall HkEyeAngles(sdk::CSPlayer*);
    static Vector3* __fastcall HkEyePosition(sdk::CSPlayer*, int, Vector3*);
    static void __fastcall HkLatchInterpVars(sdk::CSPlayer*, int, int);
    static void __fastcall HkPostDataUpdate(sdk::ClientNetworkable*, int, sdk::DataUpdateType);
    static void __fastcall HkPostThink(sdk::CSPlayer*);
    static bool __fastcall HkSetupBones(sdk::ClientRenderable*, int, Matrix3x4*, int, unsigned int, float);
    static bool __fastcall HkShouldCollide(sdk::CSPlayer*, int, int, int);
    static void __fastcall HkUpdateClientSideAnimation(sdk::CSPlayer*);

    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
    void OnAddEntity(OnAddEntityCallback&);
    void HookEntity(sdk::CSPlayer*);
    void OnRemoveEntity(OnRemoveEntityCallback&);
    void OnCalcView(PlayerCalcView&);
    void OnDataChanged(PlayerOnDataChanged&);
    void OnEyeAngles(PlayerEyeAngles&);
    void OnEyePosition(PlayerEyePosition&);
    void OnLatchInterpVars(PlayerLatchInterpVars&);
    void OnPostDataUpdate(PlayerPostDataUpdate&);
    void OnPostThink(PlayerPostThink&);
    void OnSetupBones(PlayerSetupBones&);
    void OnUpdateClientSideAnimation(PlayerUpdateAnimation&);
private:
    void RestoreTables(sdk::BaseEntity*);
    std::byte fields8[16]{};
    aw::hk::VTable playerTable, renderableTable, networkableTable;
    decltype(&HkEyePosition) eyePosition = nullptr;
    decltype(&HkEyeAngles) eyeAngles = nullptr;
    decltype(&HkPostThink) postThink = nullptr;
    decltype(&HkShouldCollide) shouldCollide = nullptr;
    decltype(&HkPostDataUpdate) postDataUpdate = nullptr;
    decltype(&HkDataChanged) dataChanged = nullptr;
    UpdateAnimationFn updateAnimation = nullptr;
    decltype(&HkSetupBones) setupBones = nullptr;
    decltype(&HkLatchInterpVars) latchInterpVars = nullptr;
    decltype(&HkCalcView) calcView = nullptr;
    std::set<sdk::CSPlayer*> players;
    Mutex mutex;
};
#if defined(_M_IX86) && defined(_MSC_VER) && _ITERATOR_DEBUG_LEVEL == 0
static_assert(sizeof(CSPlayer) == 0x74);
#endif
}
}

namespace aw {
template<> csgo::hk::CSPlayer* ModuleWithFactory<csgo::hk::CSPlayer>::CreateModule();
}
