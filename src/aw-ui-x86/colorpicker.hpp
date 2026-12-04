#pragma once

#include "object.hpp"
#include "textedit.hpp"
#include "../aw-core-x86/vector2.hpp"
#include "../aw-gfx-x86/color.hpp"

namespace aw::ui {

class Window;
class ColorPicker : public Object<ColorPicker> {
public:
    static constexpr unsigned int typeId = 0x7837d608;
    explicit ColorPicker(ObjectBase* parent);
    ~ColorPicker() override;
    void Update(ObjectUpdate& update) override;
    std::string Save() override;
    void Load(std::string_view value) override;
    void Reset() override;
    void SetDefault() override;
    bool AllowVarHelper() override;
    gfx::Color GetValue() const { return value; }
    void SetValue(gfx::Color color);
    void QueueTopmost(ObjectUpdate& update, Window* window);
private:
    void UpdateHexText();
    void DrawAlphaBar(Rect& box, ObjectUpdate& update);
    void DrawCircleAndTriangle(ObjectUpdate& update, int segments, float cx, float inner, float cy, float outer,
                               const Vector2& a, const gfx::Color& ca, const Vector2& b, const gfx::Color& cb,
                               const Vector2& c, const gfx::Color& cc);
    void UpdateSelection(ObjectUpdate& update, Vector2& delta, float inner, float outer, Rect& alpha, Rect& hex,
                         const uint8_t& saturation, const uint8_t& brightness, Vector2& cursor,
                         const Vector2& a, const Vector2& b, const Vector2& c,
                         gfx::Color& ca, gfx::Color& cb, gfx::Color& cc);
    friend class Multibox;
    friend class Window;
    friend class Tablist;
    friend class component::WindowTablist;
    // SetDefault copies the selected color to the value used by Reset.
    gfx::Color defaultColor, value;
    bool open = false, labeled = false, inMultibox = false;
    enum class Selection { None, Hue, Triangle, Alpha, Hex };
    Selection selection = Selection::None;
    float hueAngle = 0;
    gfx::Color lastHexColor;
    component::TextEdit editor;
};

#if defined(_MSC_VER) && defined(_M_IX86) && _ITERATOR_DEBUG_LEVEL == 0
static_assert(sizeof(ColorPicker) == 340);
#endif
} // namespace aw::ui
