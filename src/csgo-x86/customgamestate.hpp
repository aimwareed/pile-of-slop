#pragma once
#include "../aw-core-x86/modulesystem.hpp"

namespace aw::csgo::mod {
class CustomGameState : public Module<CustomGameState> {};
}
namespace aw {
template<> csgo::mod::CustomGameState* ModuleWithFactory<csgo::mod::CustomGameState>::CreateModule();
}
