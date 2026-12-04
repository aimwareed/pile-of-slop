#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-core-x86/vector3.hpp"
#include "../aw-gfx-x86/color.hpp"
#include "../aw-gfx-x86/font.hpp"
#include <list>

namespace aw::csgo::hk { struct GameEvent; }
namespace aw::csgo::mod {
struct EspDraw;
class EspDamageIndicator : public Module<EspDamageIndicator> {};
namespace impl {
struct EspDamageIndicatorData {
    std::string text;
    gfx::Color color;
    double expires;
    float targetScale, scale;
    float verticalOffset = 0, speed = 40, alpha = 1;
    Vector3 position;
};
class EspDamageIndicator : public mod::EspDamageIndicator {
public:
    EspDamageIndicator();
private:
    void OnInit(CommonInit&);
    void OnGameEvent(hk::GameEvent&);
    void OnEspDraw(EspDraw&);
    unsigned int field8{};
    gfx::ResourceRef<gfx::Font> font;
    std::list<EspDamageIndicatorData> indicators;
};
#if defined(_MSC_VER) && defined(_M_IX86) && _ITERATOR_DEBUG_LEVEL == 0
static_assert(sizeof(EspDamageIndicatorData) == 72 && sizeof(EspDamageIndicator) == 24);
#endif
}
}
namespace aw {
template<> csgo::mod::EspDamageIndicator* ModuleWithFactory<csgo::mod::EspDamageIndicator>::CreateModule();
}
