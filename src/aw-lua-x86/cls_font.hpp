#pragma once
#include "class.hpp"

namespace aw::gfx { class Font; }
namespace aw::lua {
class ClsFont : public Class<ClsFont, gfx::Font, false> {
public:
    void Init(Context* owner) override;
protected:
    void __gc(gfx::Font* value, State& state);
};
} // namespace aw::lua
