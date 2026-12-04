#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "../csgo-sdk-x86/gameevent.hpp"
#include <string_view>

namespace aw::csgo::hk {
struct GameEvent : TypedObject<GameEvent, CallbackVars> {
    sdk::GameEvent* event;
    unsigned int nameHash;
};
struct GameEventClientSide : TypedObject<GameEventClientSide, CallbackVars> {
    sdk::GameEventManager* manager;
    sdk::GameEvent* event;
    unsigned int nameHash;
    bool result;
};
class GameEventManager : public Module<GameEventManager> {
public:
    virtual void AllowListener(std::string_view name) = 0;
};
}

namespace aw {
template<> csgo::hk::GameEventManager* ModuleWithFactory<csgo::hk::GameEventManager>::CreateModule();
}
