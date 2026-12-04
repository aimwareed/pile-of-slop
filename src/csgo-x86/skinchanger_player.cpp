#include "skinchanger_interface.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/modelinfo.hpp"

namespace aw {
template<> csgo::mod::skinchanger::PlayerOverride* ModuleWithFactory<csgo::mod::skinchanger::PlayerOverride>::CreateModule() {
    return new csgo::mod::skinchanger::impl::PlayerOverride();
}
}
namespace aw::csgo::mod::skinchanger::impl {
void PlayerOverride::Update(sdk::CSPlayer* player, std::uint64_t) {
    if (designs.empty()) return;
    auto* info = sdk::ModelInfo::Get();
    const int index = info->vtable->getModelIndex(info, designs.front().definition->playerModel);
    player->vtable->setModelIndex(player, index);
}
}
