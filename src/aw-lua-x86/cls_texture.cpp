#include "cls_texture.hpp"
#include "../aw-gfx-x86/texture.hpp"

namespace aw::lua {
void ClsTexture::Init(Context* owner) {
    Class::Init(owner);
    name = "Texture";
    metamethods["__gc"] = Method<ClsTexture, &ClsTexture::__gc>;
}
void ClsTexture::__gc(gfx::Texture* value, State&) {
    value->DecrementReferenceCount();
}
} // namespace aw::lua
