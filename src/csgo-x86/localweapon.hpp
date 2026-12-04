#pragma once
#include "localmove.hpp"

namespace aw::csgo::hk { struct RunCommand; }
namespace aw::csgo::mod {
class LocalWeapon : public Module<LocalWeapon> {
public:
    virtual void UpdateWeaponFireVars(LocalPostMove&, float time, bool) = 0;
    virtual bool IsViewAnglesLocked() = 0;
    virtual EulerAngles& GetViewAnglesLock() = 0;
};
extern LocalWeapon* g_localWeapon;
namespace impl {
class LocalWeapon : public mod::LocalWeapon {
public:
    LocalWeapon();
    void UpdateWeaponFireVars(LocalPostMove&, float time, bool checkAngleLock) override;
    bool IsViewAnglesLocked() override;
    EulerAngles& GetViewAnglesLock() override;
private:
    void OnPreMove(LocalPreMove&);
    void OnFinishMove(LocalFinishMove&);
    void OnPreRunCommand(hk::RunCommand&);
    void OnPostRunCommand(hk::RunCommand&);
    bool attackReleased = false;
    int previousActivity = -1, readyCommand = 0;
    float activityStart = 0;
    bool anglesLocked = false;
    EulerAngles lockedAngles;
};
}
}
namespace aw {
template<> csgo::mod::LocalWeapon* ModuleWithFactory<csgo::mod::LocalWeapon>::CreateModule();
}
