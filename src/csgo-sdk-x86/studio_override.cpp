#include "studio_override.hpp"

namespace aw::csgo::sdk {
StudioOverrideColor::StudioOverrideColor(float* color) : rgba(color) {
    auto* studio = StudioRender::Get();
    studio->vtable->setColorModulation(studio, rgba);
    if (rgba[3] != 1.0f) studio->vtable->setAlphaModulation(studio, rgba[3]);
}
StudioOverrideColor::~StudioOverrideColor() {
    auto* studio = StudioRender::Get();
    const float white[3]{1, 1, 1};
    studio->vtable->setColorModulation(studio, white);
    if (rgba[3] != 1.0f) studio->vtable->setAlphaModulation(studio, 1.0f);
}

StudioOverrideMaterial::StudioOverrideMaterial(Material* material) {
    auto& state = StudioRender::Get()->materialOverride;
    saved = state;
    if (material) {
        state.materials[0] = material;
        state.materialIndices[0] = 0;
        state.count = 1;
        state.overrideType = 0;
    }
}
StudioOverrideMaterial::~StudioOverrideMaterial() { StudioRender::Get()->materialOverride = saved; }
}
