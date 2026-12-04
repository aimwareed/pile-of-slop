#pragma once
#include "../aw-lua-x86/class.hpp"
#include "../csgo-sdk-x86/basehandle.hpp"

namespace aw::csgo::lua {
class EntityCache;
class ClsEntity : public aw::lua::Class<ClsEntity, sdk::BaseHandle, true> {
public:
    void Init(aw::lua::Context* owner) override;
protected:
    void* GetPropPointer(sdk::BaseHandle* handle, aw::lua::State& state, int firstKey);
    void __tostring(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetName(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetModelName(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetClass(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetIndex(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetTeamNumber(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetAbsOrigin(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetAbsAngles(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetMins(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetMaxs(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetHitboxPosition(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetBonePosition(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetHealth(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetMaxHealth(sdk::BaseHandle* handle, aw::lua::State& state);
    void IsPlayer(sdk::BaseHandle* handle, aw::lua::State& state);
    void IsAlive(sdk::BaseHandle* handle, aw::lua::State& state);
    void IsDormant(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetProp(sdk::BaseHandle* handle, aw::lua::State& state);
    void SetProp(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetPropFloat(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetPropInt(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetPropBool(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetPropString(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetPropVector(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetPropEntity(sdk::BaseHandle* handle, aw::lua::State& state);
    void SetPropFloat(sdk::BaseHandle* handle, aw::lua::State& state);
    void SetPropInt(sdk::BaseHandle* handle, aw::lua::State& state);
    void SetPropBool(sdk::BaseHandle* handle, aw::lua::State& state);
    void SetPropVector(sdk::BaseHandle* handle, aw::lua::State& state);
    void SetPropEntity(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetWeaponID(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetWeaponType(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetWeaponSpread(sdk::BaseHandle* handle, aw::lua::State& state);
    void GetWeaponInaccuracy(sdk::BaseHandle* handle, aw::lua::State& state);
private:
    EntityCache* cache;
};
}
