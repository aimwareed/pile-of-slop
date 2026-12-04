#pragma once
#include "class.hpp"

namespace aw::gfx { class Texture; }
namespace aw::lua {
class ClsTexture : public Class<ClsTexture, gfx::Texture, false> {
public:
    void Init(Context* owner) override;
protected:
    void __gc(gfx::Texture* value, State& state);
};
} // namespace aw::lua
