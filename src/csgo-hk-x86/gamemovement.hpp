#pragma once
#include "../aw-core-x86/modulesystem.hpp"

namespace aw::csgo::hk {
struct PlayerMove : TypedObject<PlayerMove, CallbackVars> {};
struct PlayerHeadCollisionUnknown : TypedObject<PlayerHeadCollisionUnknown, CallbackVars> { bool result; };
class GameMovement : public Module<GameMovement> {};
}

namespace aw {
template<> csgo::hk::GameMovement* ModuleWithFactory<csgo::hk::GameMovement>::CreateModule();
}
