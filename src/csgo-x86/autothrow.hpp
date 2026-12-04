#pragma once
#include "../aw-core-x86/modulesystem.hpp"

namespace aw::csgo::mod {
class AutoThrow : public Module<AutoThrow> {};
}
namespace aw {
template<> csgo::mod::AutoThrow* ModuleWithFactory<csgo::mod::AutoThrow>::CreateModule();
}
