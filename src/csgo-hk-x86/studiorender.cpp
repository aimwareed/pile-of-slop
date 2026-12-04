#include "drawmodel.hpp"
#include "../aw-hk-x86/vtable.hpp"
#include "../csgo-sdk-x86/studio_override.hpp"

namespace aw::csgo::hk::impl {
class StudioRender : public hk::StudioRender {
public:
    StudioRender();
    DrawModelFn GetOrgDrawModel() override;
protected:
    static void __fastcall HkDrawModel(sdk::StudioRender*, int, void*, sdk::StudioDrawInfo*, Matrix3x4*,
                                       int, int, const Vector3&, int);
    void OnDrawModel(DrawModel&);
    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
private:
    unsigned int field8 = 0;
    aw::hk::VTable table;
    DrawModelFn drawModel = nullptr;
};

StudioRender::StudioRender() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &StudioRender::OnHook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &StudioRender::OnUnhook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &StudioRender::OnDrawModel);
}

StudioRender::DrawModelFn StudioRender::GetOrgDrawModel() {
    return drawModel;
}

void __fastcall StudioRender::HkDrawModel(sdk::StudioRender*, int, void* results, sdk::StudioDrawInfo* info,
        Matrix3x4* bones, int flexWeights, int delayedFlexWeights, const Vector3& origin, int flags) {
    sdk::StudioOverrideMaterial saved(nullptr);
    DrawModel event;
    static_cast<DrawModelVars&>(event) = {results, info, bones, flexWeights, delayedFlexWeights, &origin, flags, true};
    GetModuleSystem()->RunCallbacks(event);
}

void StudioRender::OnDrawModel(DrawModel& event) {
    if (event.drawOriginal)
        drawModel(static_cast<sdk::StudioRender*>(table.GetInstance()), 0, event.results, event.info, event.bones,
                  event.flexWeights, event.delayedFlexWeights, *event.origin, event.flags);
}

void StudioRender::OnHook(CommonHook&) {
    table.Hook(sdk::StudioRender::Get());
    table.HookMethod(29, reinterpret_cast<void*>(&HkDrawModel), reinterpret_cast<void**>(&drawModel));
}

void StudioRender::OnUnhook(CommonUnhook&) {
    table.Unhook();
}
}

namespace aw {
template<> csgo::hk::StudioRender* ModuleWithFactory<csgo::hk::StudioRender>::CreateModule() {
    return new csgo::hk::impl::StudioRender();
}
}
