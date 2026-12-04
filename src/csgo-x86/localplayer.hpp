#pragma once
#include "localmove.hpp"

namespace aw::csgo::hk { struct CreateMove; }
namespace aw::csgo::mod {
class LocalPlayer : public Module<LocalPlayer> {
public:
    virtual float GetFrameTime() = 0;
};
namespace impl {
class LocalPlayer : public mod::LocalPlayer {
public:
    LocalPlayer();
    float GetFrameTime() override;
protected:
    void OnCreateMove(hk::CreateMove&);
    void RunMoveCallbacks(hk::CreateMove&, sdk::CSPlayer*);
    void FinalizeMove(LocalFinishMove&, hk::CreateMove&);
private:
    float frameTime = 0;
};
#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(LocalPlayer) == 12);
#endif
}
}

namespace aw {
template<> csgo::mod::LocalPlayer* ModuleWithFactory<csgo::mod::LocalPlayer>::CreateModule();
}
