#pragma once
#include "studiorender.hpp"

namespace aw::csgo::sdk {
class StudioOverrideColor {
public:
    explicit StudioOverrideColor(float* rgba);
    ~StudioOverrideColor();
private:
    float* rgba;
};
class StudioOverrideMaterial {
public:
    explicit StudioOverrideMaterial(Material* material);
    ~StudioOverrideMaterial();
private:
    StudioMaterialOverride saved;
};
}
