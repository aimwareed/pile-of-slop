#include "basehandle.hpp"
#include "baseplayer.hpp"

namespace aw::csgo::sdk {
BaseHandle::BaseHandle() : value(UINT32_MAX) {}
BaseHandle::BaseHandle(unsigned long value) : value(value) {}
bool BaseHandle::operator==(const BaseHandle& other) const { return value == other.value; }
bool BaseHandle::operator!=(const BaseHandle& other) const { return value != other.value; }

unsigned int __init_s_gameRulesPtr();
unsigned int s_gameRulesPtr = __init_s_gameRulesPtr();

BaseEntity* BaseHandle::Get() const {
    auto* list = ClientEntityList::Get();
    if (auto* entity = list->vtable->getNetworkableFromHandle(list, value))
        return entity->vtable->getBaseEntity(entity);
    if (value == 0xfffffffeu) return *reinterpret_cast<BaseEntity**>(s_gameRulesPtr);
    return nullptr;
}
int BaseHandle::GetEntryIndex() const { return IsValid() ? static_cast<uint16_t>(value) : 0x1fff; }
bool BaseHandle::IsValid() const { return value != UINT32_MAX; }
void BaseHandle::Term() { value = UINT32_MAX; }
} // namespace aw::csgo::sdk
