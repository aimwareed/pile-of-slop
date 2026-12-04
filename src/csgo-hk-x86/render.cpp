#include "view_events.hpp"
#include "../aw-hk-x86/vtable.hpp"

namespace aw::csgo::hk::impl {
class Render : public hk::Render {
public:
    Render();
protected:
    static void __fastcall HkDrawWorldLists(sdk::Render*, int, sdk::MatRenderContext*, sdk::WorldRenderList*, unsigned int, float);
    static void __fastcall HkFrameEnd(sdk::Render*, int);
    void OnDrawWorldLists(DrawWorldLists&);
    void OnFrameEnd(FrameEnd&);
    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
private:
    unsigned int field8 = 0;
    aw::hk::VTable table;
    decltype(&HkFrameEnd) frameEnd = nullptr;
    decltype(&HkDrawWorldLists) drawWorldLists = nullptr;
};

Render::Render() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Render::OnHook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Render::OnUnhook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Render::OnDrawWorldLists);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Render::OnFrameEnd);
}

void __fastcall Render::HkDrawWorldLists(sdk::Render*, int, sdk::MatRenderContext* context,
        sdk::WorldRenderList* list, unsigned int flags, float waterZAdjust) {
    DrawWorldLists event;
    event.context = context;
    event.list = list;
    event.flags = flags;
    event.waterZAdjust = waterZAdjust;
    GetModuleSystem()->RunCallbacks(event);
}

void __fastcall Render::HkFrameEnd(sdk::Render*, int) {
    FrameEnd event;
    GetModuleSystem()->RunCallbacks(event);
}

void Render::OnDrawWorldLists(DrawWorldLists& event) {
    drawWorldLists(static_cast<sdk::Render*>(table.GetInstance()), 0, event.context, event.list, event.flags, event.waterZAdjust);
}

void Render::OnFrameEnd(FrameEnd&) {
    frameEnd(static_cast<sdk::Render*>(table.GetInstance()), 0);
}

void Render::OnHook(CommonHook&) {
    table.Hook(sdk::GetRender());
    table.HookMethod(1, reinterpret_cast<void*>(&HkFrameEnd), reinterpret_cast<void**>(&frameEnd));
    table.HookMethod(9, reinterpret_cast<void*>(&HkDrawWorldLists), reinterpret_cast<void**>(&drawWorldLists));
}

void Render::OnUnhook(CommonUnhook&) {
    table.Unhook();
}
}

namespace aw {
template<> csgo::hk::Render* ModuleWithFactory<csgo::hk::Render>::CreateModule() {
    return new csgo::hk::impl::Render();
}
}
