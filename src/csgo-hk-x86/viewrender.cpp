#include "effect_events.hpp"
#include "../aw-hk-x86/vtable.hpp"

namespace aw::csgo::hk::impl {
class ViewRender : public hk::ViewRender {
public:
    ViewRender();
    RenderViewFn GetOrgRenderView() override;
protected:
    static void __fastcall HkOnRenderStart(sdk::ViewRender*, int);
    static void __fastcall HkRenderView(sdk::ViewRender*, int, sdk::ViewSetup&, sdk::ViewSetup&, int, int);
    static void __fastcall HkPostViewDrawScene(sdk::ViewRender*, int, sdk::ViewSetup*);
    void OnOnRenderStart(OnRenderStart&);
    void OnRenderView(RenderView&);
    void OnPostViewDrawScene(PostViewDrawScene&);
    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
private:
    std::byte fields8[8]{};
    aw::hk::VTable table;
    void (__fastcall *renderStart)(sdk::ViewRender*, int) = nullptr;
    RenderViewFn renderView = nullptr;
    void (__fastcall *postDrawScene)(sdk::ViewRender*, int, sdk::ViewSetup*) = nullptr;
};

ViewRender::ViewRender() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &ViewRender::OnHook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &ViewRender::OnUnhook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &ViewRender::OnOnRenderStart);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &ViewRender::OnRenderView);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &ViewRender::OnPostViewDrawScene);
}

ViewRender::RenderViewFn ViewRender::GetOrgRenderView() { return renderView; }

void __fastcall ViewRender::HkOnRenderStart(sdk::ViewRender* renderer, int) {
    OnRenderStart event;
    event.renderer = renderer;
    event.callOriginal = true;
    GetModuleSystem()->RunCallbacks(event);
}

void __fastcall ViewRender::HkPostViewDrawScene(sdk::ViewRender*, int, sdk::ViewSetup* view) {
    PostViewDrawScene event;
    event.view = view;
    GetModuleSystem()->RunCallbacks(event);
}

void __fastcall ViewRender::HkRenderView(sdk::ViewRender*, int, sdk::ViewSetup& view, sdk::ViewSetup& hud,
                                        int clearFlags, int drawFlags) {
    RenderView event;
    event.view = &view;
    event.hudView = &hud;
    event.clearFlags = clearFlags;
    event.drawFlags = drawFlags;
    GetModuleSystem()->RunCallbacks(event);
}

void ViewRender::OnOnRenderStart(OnRenderStart& event) {
    if (event.callOriginal) renderStart(static_cast<sdk::ViewRender*>(table.GetInstance()), 0);
}

void ViewRender::OnRenderView(RenderView& event) {
    renderView(static_cast<sdk::ViewRender*>(table.GetInstance()), 0,
               *event.view, *event.hudView, event.clearFlags, event.drawFlags);
}

void ViewRender::OnPostViewDrawScene(PostViewDrawScene& event) {
    postDrawScene(static_cast<sdk::ViewRender*>(table.GetInstance()), 0, event.view);
}

void ViewRender::OnHook(CommonHook&) {
    table.Hook(sdk::ViewRender::Get());
    table.HookMethod(4, reinterpret_cast<void*>(&HkOnRenderStart), reinterpret_cast<void**>(&renderStart));
    table.HookMethod(6, reinterpret_cast<void*>(&HkRenderView), reinterpret_cast<void**>(&renderView));
    table.HookMethod(35, reinterpret_cast<void*>(&HkPostViewDrawScene), reinterpret_cast<void**>(&postDrawScene));
}

void ViewRender::OnUnhook(CommonUnhook&) {
    table.Unhook();
}
}

namespace aw {
template<> csgo::hk::ViewRender* ModuleWithFactory<csgo::hk::ViewRender>::CreateModule() {
    return new csgo::hk::impl::ViewRender();
}
}
