#pragma once
#include "../aw-lua-x86/library.hpp"

namespace aw::csgo::lua {
class LibCheat : public aw::lua::Library<LibCheat> {
public:
    void Init(aw::lua::Context* owner) override;
protected:
    void GetUserName(aw::lua::State& state);
    void GetUserID(aw::lua::State& state);
    void RequestSpeedBurst(aw::lua::State& state);
    void IsFakeDucking(aw::lua::State& state);
};
}
