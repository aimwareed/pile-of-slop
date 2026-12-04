#pragma once
namespace aw::csgo::mod::impl { class CommonUI; }
#include "../aw-ui-x86/tabnavigationbase.hpp"

namespace aw::csgo::ui {
class LegitbotTab : public aw::ui::TabNavigationBase {
public:
    explicit LegitbotTab(aw::ui::ObjectBase* parent);
    ~LegitbotTab() override;
};
class RagebotTab : public aw::ui::TabNavigationBase {
public:
    explicit RagebotTab(aw::ui::ObjectBase* parent);
    ~RagebotTab() override;
};
class VisualsTab : public aw::ui::TabNavigationBase {
    friend class aw::csgo::mod::impl::CommonUI;
public:
    explicit VisualsTab(aw::ui::ObjectBase* parent);
    ~VisualsTab() override;
private:
    aw::ui::Tab *world, *chams, *skins, *other, *overlay;
};
class MiscTab : public aw::ui::TabNavigationBase {
public:
    explicit MiscTab(aw::ui::ObjectBase* parent);
    ~MiscTab() override;
};
#if defined(_MSC_VER) && defined(_M_IX86) && _ITERATOR_DEBUG_LEVEL == 0
static_assert(sizeof(LegitbotTab) == 244 && sizeof(VisualsTab) == 264);
#endif
}
