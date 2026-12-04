#pragma once
#include "../aw-core-x86/modulesystem.hpp"

namespace aw::csgo::mod {
class OverwatchRevealer : public Module<OverwatchRevealer> {};
}
namespace aw {
template<> csgo::mod::OverwatchRevealer* ModuleWithFactory<csgo::mod::OverwatchRevealer>::CreateModule();
}
