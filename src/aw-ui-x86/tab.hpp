#pragma once

#include "object.hpp"
#include "scroll.hpp"
#include "../aw-gfx-x86/texture.hpp"

namespace aw::ui {

class Tab : public Object<Tab> {
public:
    static constexpr unsigned int typeId = 0xf214e4e7;
    explicit Tab(ObjectBase* parent);
    ~Tab() override;
    void Update(ObjectUpdate& update) override;
    bool AllowVarHelper() override;
    Tab& SetIcon(gfx::ResourceRef<gfx::Texture> texture, float scale);
private:
    friend class TabNavigationBase;
    friend class component::WindowTablist;
    gfx::ResourceRef<gfx::Texture> icon;
    float iconScale = 1;
    component::Scroll scroll;
    bool scrollEnabled = true;
};

#if defined(_MSC_VER) && defined(_M_IX86) && _ITERATOR_DEBUG_LEVEL == 0
static_assert(sizeof(Tab) == 224);
#endif
} // namespace aw::ui
