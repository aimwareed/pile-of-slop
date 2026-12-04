#pragma once

#include "resource.hpp"
#include "texture.hpp"

namespace aw::gfx {

class RenderResources;

class CanvasResources {
public:
    void LoadResources(RenderResources* resources);

    ResourceRef<Texture> boxShadowOutline;
    ResourceRef<Texture> boxShadowInset;
    ResourceRef<Texture> boxRoundFill;
    ResourceRef<Texture> boxRoundOutline;
    ResourceRef<Texture> circleShadowOutline;
    ResourceRef<Texture> white;
};

} // namespace aw::gfx
