#include "convar.hpp"
#include <bit>

namespace aw::csgo::sdk {
const char* ConCommandBase::GetName() const { return name; }
int ConCommandBase::SilentGetFlags() const { return flags; }
void ConCommandBase::SilentSetFlags(int value) {
    field8 = value | (field8 & 1);
    flags = value;
}
const char* ConVar::GetDefaultValue() const { return defaultValue; }
const ConVar* ConVar::Root() const {
    auto* current = this;
    while (current != current->parent) current = current->parent;
    return current;
}
const char* ConVar::SilentGetString() const { return Root()->value; }
int ConVar::SilentGetInt() const {
    auto* root = Root();
    return static_cast<int>(root->intBits ^ reinterpret_cast<std::uintptr_t>(root));
}
void ConVar::SilentSetInt(int value) {
    auto* root = const_cast<ConVar*>(Root());
    root->intBits = root->intBitsCopy = value ^ static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(root));
}
bool ConVar::SilentGetBool() const { return SilentGetInt() != 0; }
float ConVar::SilentGetFloat() const {
    auto* root = Root();
    return std::bit_cast<float>(root->floatBits ^ static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(root)));
}
}
