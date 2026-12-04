#pragma once
#include "../aw-lua-x86/class.hpp"
#include "../csgo-sdk-x86/gameevent.hpp"

namespace aw::csgo::lua {
class ClsGameEvent : public aw::lua::Class<ClsGameEvent, sdk::GameEvent, false> {
public:
    void Init(aw::lua::Context* owner) override;
private:
    void GetName(sdk::GameEvent* event, aw::lua::State& state);
    void GetString(sdk::GameEvent* event, aw::lua::State& state);
    void GetInt(sdk::GameEvent* event, aw::lua::State& state);
    void GetFloat(sdk::GameEvent* event, aw::lua::State& state);
};
} // namespace aw::csgo::lua
