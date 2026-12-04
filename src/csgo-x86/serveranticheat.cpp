#include "serveranticheat.hpp"
#include <utility>

namespace aw::csgo::mod::impl {
ServerAntiCheat::~ServerAntiCheat() = default;

ServerAntiCheat& ServerAntiCheat::operator=(ServerAntiCheat&& other) {
    if (this != &other) {
        replicatedVars = std::move(other.replicatedVars);
        eventNames = std::move(other.eventNames);
        eventNameHashes = std::move(other.eventNameHashes);
        valveDedicated = other.valveDedicated;
    }
    return *this;
}

#if defined(_MSC_VER) && defined(_M_IX86) && _ITERATOR_DEBUG_LEVEL == 0
static_assert(sizeof(ServerAntiCheat) == 60);
#endif
}
