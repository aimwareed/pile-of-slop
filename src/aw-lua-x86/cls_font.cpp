#include "cls_font.hpp"
#include "../aw-gfx-x86/font.hpp"

namespace aw::lua {
void ClsFont::Init(Context* owner) {
    Class::Init(owner);
    name = "Font";
    metamethods["__gc"] = Method<ClsFont, &ClsFont::__gc>;
}
void ClsFont::__gc(gfx::Font* value, State&) {
    value->DecrementReferenceCount();
}
} // namespace aw::lua
