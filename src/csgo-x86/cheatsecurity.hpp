#pragma once
#include "../aw-core-x86/modulesystem.hpp"

namespace aw::csgo::sdk { class UserCmd; }
namespace aw::csgo::mod {
class CheatSecurity : public Module<CheatSecurity> {
public:
    bool IsAntiUntrustedValveDS();
    virtual bool IsValveDS() = 0;
    virtual bool IsValveViewDeltaLimit() = 0;
    virtual bool IsAntiUntrusted() = 0;
    virtual bool IsAntiSMAC() = 0;
    virtual bool IsServerInsecure() = 0;
    virtual int GetFreezeTickCount(int tick) = 0;
    virtual void AddDetectedGameEvent(unsigned int hash) = 0;
    virtual void ValidateUserCmd(sdk::UserCmd*) = 0;
};
extern CheatSecurity* g_cheatSecurity;
}

namespace aw {
template<> csgo::mod::CheatSecurity* ModuleWithFactory<csgo::mod::CheatSecurity>::CreateModule();
}
