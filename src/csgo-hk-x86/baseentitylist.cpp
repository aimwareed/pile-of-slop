#include "replication_events.hpp"
#include "../aw-core-x86/findpattern.hpp"
#include "../aw-hk-x86/vtable.hpp"
#include "../csgo-sdk-x86/sdk.hpp"
#include <cstring>

namespace aw::csgo::hk::impl {
class BaseEntityList : public hk::BaseEntityList {
public:
    BaseEntityList();
protected:
    static void __fastcall HkOnAddEntity(void*, int, sdk::BaseEntity*, sdk::BaseHandle);
    static void __fastcall HkOnRemoveEntity(void*, int, sdk::BaseEntity*, sdk::BaseHandle);
    void OnAddEntity(OnAddEntityCallback&);
    void OnRemoveEntity(OnRemoveEntityCallback&);
    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
private:
    unsigned int field8 = 0;
    aw::hk::VTable table;
    decltype(&HkOnAddEntity) addEntity = nullptr;
    decltype(&HkOnRemoveEntity) removeEntity = nullptr;
};

BaseEntityList::BaseEntityList() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &BaseEntityList::OnHook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &BaseEntityList::OnUnhook);
    system->RegisterCallback(this, -1000, CallbackFlags::Default, &BaseEntityList::OnAddEntity);
    system->RegisterCallback(this, 1000, CallbackFlags::Default, &BaseEntityList::OnRemoveEntity);
}

void __fastcall BaseEntityList::HkOnAddEntity(void*, int, sdk::BaseEntity* entity, sdk::BaseHandle handle) {
    OnAddEntityCallback event;
    event.entity = entity;
    event.handle = handle;
    GetModuleSystem()->RunCallbacks(event);
}

void __fastcall BaseEntityList::HkOnRemoveEntity(void*, int, sdk::BaseEntity* entity, sdk::BaseHandle handle) {
    OnRemoveEntityCallback event;
    event.entity = entity;
    event.handle = handle;
    event.callOriginal = true;
    GetModuleSystem()->RunCallbacks(event);
}

void BaseEntityList::OnAddEntity(OnAddEntityCallback& event) {
    addEntity(table.GetInstance(), 0, event.entity, event.handle);
}

void BaseEntityList::OnRemoveEntity(OnRemoveEntityCallback& event) {
    if (event.callOriginal) removeEntity(table.GetInstance(), 0, event.entity, event.handle);
}

void BaseEntityList::OnHook(CommonHook&) {
    const auto reference = FindPattern(sdk::clientdll.textStart, sdk::clientdll.textSize,
        {0xb9, 0, 0, 0, 0, 0x50, 0xe8, 0, 0, 0, 0, 0xff, 0x74, 0x24, 0, 0x8b,
         0x44, 0x24, 0, 0x51, 0x8b, 0xcc, 0xff, 0x75, 0, 0x89, 0x01, 0xe8, 0, 0, 0, 0,
         0x83, 0xc4, 0, 0xb9, 0, 0, 0, 0, 0x50, 0x8d, 0x44, 0x24, 0, 0x50, 0x8b, 0xc6,
         0x50, 0xa1, 0, 0, 0, 0, 0xff, 0x50, 0, 0x5f, 0x5e, 0x5b, 0x8b, 0xe5, 0x5d, 0xc2},
        {0xff, 0, 0, 0, 0, 0xff, 0xff, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0, 0xff,
         0xff, 0xff, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0xff, 0xff, 0xff, 0, 0, 0, 0,
         0xff, 0xff, 0, 0xff, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0, 0xff, 0xff, 0xff,
         0xff, 0xff, 0, 0, 0, 0, 0xff, 0xff, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff}, true);
    void* list;
    std::memcpy(&list, reinterpret_cast<const void*>(reference + 1), sizeof(list));
    table.Hook(list);
    table.HookMethod(0, reinterpret_cast<void*>(&HkOnAddEntity), reinterpret_cast<void**>(&addEntity));
    table.HookMethod(1, reinterpret_cast<void*>(&HkOnRemoveEntity), reinterpret_cast<void**>(&removeEntity));
}

void BaseEntityList::OnUnhook(CommonUnhook&) {
    table.Unhook();
}
}

namespace aw {
template<> csgo::hk::BaseEntityList* ModuleWithFactory<csgo::hk::BaseEntityList>::CreateModule() {
    return new csgo::hk::impl::BaseEntityList();
}
}
