#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "../csgo-sdk-x86/studiorender.hpp"

namespace aw::csgo::hk {
struct DrawModelVars {
    void* results;
    sdk::StudioDrawInfo* info;
    Matrix3x4* bones;
    int flexWeights, delayedFlexWeights;
    const Vector3* origin;
    int flags;
    bool drawOriginal;
};
struct DrawModel : TypedObject<DrawModel, CallbackVars>, DrawModelVars {};
class StudioRender : public Module<StudioRender> {
public:
    using DrawModelFn = void (__fastcall *)(sdk::StudioRender*, int, void*, sdk::StudioDrawInfo*,
                                            Matrix3x4*, int, int, const Vector3&, int);
    virtual DrawModelFn GetOrgDrawModel() = 0;
};
}

namespace aw {
template<> csgo::hk::StudioRender* ModuleWithFactory<csgo::hk::StudioRender>::CreateModule();
}
