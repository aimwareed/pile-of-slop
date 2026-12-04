#include "colorpicker.hpp"
#include "checkbox.hpp"
#include "groupbox.hpp"
#include "multibox.hpp"
#include "objectmgr.hpp"
#include "objectupdate.hpp"
#include "resources.hpp"
#include "tab.hpp"
#include "window.hpp"
#include "../aw-gfx-x86/canvas_boxshadow.hpp"
#include "../aw-gfx-x86/canvas_line.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/canvas_resources.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-hk-x86/inputbase.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "../aw-core-x86/format.hpp"

namespace aw::ui {
namespace {
constexpr float fullTurn = 6.2831855f;
Vector2 pointOnCircle(float cx, float cy, float radius, float angle) {
    return {cx + std::cos(angle) * radius, cy + std::sin(angle) * radius};
}

gfx::Color decodeHex(unsigned int n, size_t length) {
    auto nibble = [n](unsigned shift) { return static_cast<uint8_t>(((n >> shift) & 15) * 17); };
    auto byte = [n](unsigned shift) { return static_cast<uint8_t>(n >> shift); };
    switch (length) {
    case 3: return {nibble(8), nibble(4), nibble(0), 255};
    case 4: return {nibble(12), nibble(8), nibble(4), nibble(0)};
    case 6: return {byte(16), byte(8), byte(0), 255};
    case 8: return {byte(24), byte(16), byte(8), byte(0)};
    default: return {255, 255, 255, 255};
    }
}
}

ColorPicker::ColorPicker(ObjectBase* parent) : Object(parent),
    defaultColor{255, 255, 255, 255}, value(defaultColor), lastHexColor(value) {
    const auto type = parent->GetType();
    labeled = type == Groupbox::typeId || type == Tab::typeId || type == Window::typeId;
    if (labeled) {
        rect.h = 18;
    } else {
        rect.w = 24;
        rect.h = 12;
        inMultibox = type == Checkbox::typeId && parent->parent->GetType() == Multibox::typeId;
    }
    SetName("", "clr");
    --lastHexColor.r;
    UpdateHexText();
}

ColorPicker::~ColorPicker() = default;
bool ColorPicker::AllowVarHelper() { return false; }
void ColorPicker::Reset() { value = defaultColor; }
void ColorPicker::SetDefault() { defaultColor = value; }

void ColorPicker::SetValue(gfx::Color color) {
    value = color;
    uint8_t h, s, v;
    color.ToHSV(h, s, v);
    const float halfAngle = h * 0.012319972f;
    hueAngle = halfAngle + halfAngle;
    UpdateHexText();
}

std::string ColorPicker::Save() {
    return FormatString("{} {} {} {}", value.r, value.g, value.b, value.a);
}

void ColorPicker::Load(std::string_view text) {
    int r, g, b, a = 255;
    std::string buffer(text);
    if (std::sscanf(buffer.c_str(), "%i %i %i %i", &r, &g, &b, &a) >= 3)
        SetValue({static_cast<uint8_t>(r), static_cast<uint8_t>(g), static_cast<uint8_t>(b), static_cast<uint8_t>(a)});
}

void ColorPicker::UpdateHexText() {
    if (lastHexColor != value) {
        lastHexColor = value;
        editor.SetText(FormatString("#{:02x}{:02x}{:02x}{:02x}", value.r, value.g, value.b, value.a));
    }
}

void ColorPicker::QueueTopmost(ObjectUpdate& update, Window* window) {
    window->QueueTopmostObject({this, update.origin,
        {0, 0, update.render->GetScreenWidth(), update.render->GetScreenHeight()}});
}

void ColorPicker::DrawAlphaBar(Rect& box, ObjectUpdate& update) {
    auto* list = &update.render->GetRenderList();
    gfx::CanvasBoxShadow shadow(list);
    shadow.SetColor({0, 0, 0, 150});
    shadow.SetRadius(static_cast<float>(update.CalcDpi(8)));
    shadow.DrawOutline(box);
    gfx::CanvasRect grid(list, update.resources->alphaGrid.Get());
    const float tile = update.CalcDpi(16.f);
    grid.SetUVScale(box.w / tile, box.h / tile);
    grid.SetColor({255, 255, 255, 150});
    grid.DrawFilled(box);
    auto opaque = value, transparent = value;
    opaque.a = 255;
    transparent.a = 0;
    gfx::CanvasRect fill(list, nullptr);
    fill.SetGradient(opaque, opaque, transparent, transparent);
    fill.DrawFilled(box);
    const int y = static_cast<int>(box.h - value.a * float(box.h) * (1.f / 255.f) + box.y);
    gfx::CanvasLine marker(list);
    marker.SetColor({0, 0, 0, 255});
    marker.Draw(box.x + 0.5f, y + 0.5f, box.x + box.w + 0.5f, y + 0.5f);
}

void ColorPicker::DrawCircleAndTriangle(ObjectUpdate& update, int segments, float cx, float inner, float cy, float outer,
                                        const Vector2& a, const gfx::Color& ca, const Vector2& b, const gfx::Color& cb,
                                        const Vector2& c, const gfx::Color& cc) {
    auto& list = update.render->GetRenderList();
    list.BindTexture(nullptr);
    void* buffer;
    const int count = 6 * segments + 3;
    list.DrawDynamicVertexPtr(gfx::PrimitiveType::Triangles, gfx::kVertex2DFormat, buffer, count, sizeof(gfx::Vertex2D));
    auto* vertices = static_cast<gfx::Vertex2D*>(buffer);
    auto* out = vertices;
    auto emit = [&](Vector2 pos, gfx::Color color) { *out++ = {pos.x, pos.y, 0, 0, color}; };
    for (int i = 0; i < segments; ++i) {
        const float start = i * (1.f / segments), end = (i + 1) * (1.f / segments);
        const auto in0 = pointOnCircle(cx, cy, inner, start * fullTurn);
        const auto in1 = pointOnCircle(cx, cy, inner, end * fullTurn);
        const auto out0 = pointOnCircle(cx, cy, outer, start * fullTurn);
        const auto out1 = pointOnCircle(cx, cy, outer, end * fullTurn);
        gfx::Color first, next;
        first.FromHSV(static_cast<uint8_t>(start * 255), 255, 255);
        next.FromHSV(static_cast<uint8_t>(end * 255), 255, 255);
        emit(in0, first);
        emit(in1, next);
        emit(out1, next);
        emit(out1, next);
        emit(out0, first);
        emit(in0, first);
    }
    emit(a, ca);
    emit(b, cb);
    emit(c, cc);
    const auto& matrix = list.GetTransform2D();
    if (!std::equal(&matrix.m[0][0], &matrix.m[0][0] + 3, Matrix2x3::Identity.m[0]) ||
        !std::equal(&matrix.m[1][0], &matrix.m[1][0] + 3, Matrix2x3::Identity.m[1])) {
        for (auto* p = vertices; p != out; ++p) {
            auto pos = Vector2{p->x, p->y}.Transform(matrix);
            p->x = pos.x;
            p->y = pos.y;
        }
    }
    auto start = pointOnCircle(cx, cy, inner, hueAngle);
    auto end = pointOnCircle(cx, cy, outer, hueAngle);
    gfx::CanvasLine marker(&list);
    marker.SetColor({0, 0, 0, 255});
    marker.Draw(start.x, start.y, end.x, end.y);
}

void ColorPicker::UpdateSelection(ObjectUpdate& update, Vector2& delta, float inner, float outer,
                                  Rect& alpha, Rect& hex, const uint8_t& saturation, const uint8_t& brightness,
                                  Vector2& cursor, const Vector2& a, const Vector2& b, const Vector2& c,
                                  gfx::Color& ca, gfx::Color& cb, gfx::Color& cc) {
    if (update.input->IsButtonPressed(hk::Button::Mouse1)) {
        const float distance = delta.Length();
        if (distance >= inner && distance <= outer) selection = Selection::Hue;
        else if (distance <= inner) selection = Selection::Triangle;
        else if (alpha.IsOver(update.cursor)) selection = Selection::Alpha;
        else if (hex.IsOver(update.cursor)) selection = Selection::Hex;
        else {
            open = false;
            if (update.objectMgr->locked == this) update.objectMgr->SetObjectLock(nullptr);
        }
    } else if (!update.input->IsButtonDown(hk::Button::Mouse1)) {
        selection = Selection::None;
    }
    const auto opacity = value.a;
    switch (selection) {
    case Selection::Hue:
        hueAngle = std::atan2(delta.y, delta.x);
        if (hueAngle < 0) hueAngle += fullTurn;
        value.FromHSV(static_cast<uint8_t>(hueAngle * 40.584507f), saturation, brightness);
        value.a = opacity;
        break;
    case Selection::Triangle: {
        float u, v, w;
        cursor.Barycentric(a, b, c, u, v, w);
        auto color = ca.ToColorF() * std::clamp(u, 0.f, 1.f) + cb.ToColorF() * std::clamp(v, 0.f, 1.f)
                   + cc.ToColorF() * std::clamp(w, 0.f, 1.f);
        color.Clamp();
        value = color.ToColor();
        value.a = opacity;
        break;
    }
    case Selection::Alpha: {
        const float amount = std::clamp((update.cursor.y - alpha.y) / float(alpha.h), 0.f, 1.f);
        value.a = static_cast<uint8_t>(255.f - amount * 255.f);
        break;
    }
    default: break;
    }
}

void ColorPicker::Update(ObjectUpdate& update) {
    if (!labeled) {
        int previousWidth = 0;
        for (auto* sibling : parent->children) {
            if (sibling == this) break;
            if (sibling->GetType() == typeId && !sibling->GetFlag(ObjectFlag::Hidden))
                previousWidth += sibling->GetRect().w + 4;
        }
        const auto& owner = parent->GetRect();
        rect.x = owner.x + owner.w - previousWidth - rect.w + (inMultibox ? 18 : 0);
    }
    const Rect row = CalcRect(update);
    if (open && update.window) {
        QueueTopmost(update, update.window);
        if (labeled) update.origin.y += row.h;
        return;
    }
    auto& list = update.render->GetRenderList();
    Rect swatch = row;
    if (labeled) {
        swatch.w = update.CalcDpi(24);
        swatch.x += row.w - swatch.w;
        swatch.h = update.CalcDpi(12);
        gfx::CanvasText label(&list, update.resources->semiboldFont.Get());
        label.SetText(name.c_str());
        label.Draw(Coord{row.x, row.y});
    }
    if (inMultibox) {
        const int inset = update.CalcDpi(2);
        swatch.x += inset;
        swatch.y += inset;
        swatch.w -= 2 * inset;
        swatch.h -= inset;
    }
    if (!open) {
        if (swatch.IsOver(update.cursor) && update.input->IsButtonPressed(hk::Button::Mouse1)) {
            open = true;
            update.objectMgr->SetObjectLock(this);
        }
    } else {
        const float inner = static_cast<float>(update.CalcDpi(64));
        const float outer = static_cast<float>(update.CalcDpi(80));
        float cx = swatch.x + swatch.w + update.CalcDpi(8) + outer, cy = swatch.y + outer;
        if (cx + 2 * outer > update.render->GetScreenWidth()) cx -= 2 * outer;
        if (cy + 2 * outer > update.render->GetScreenHeight()) cy -= 2 * outer;
        const int size = static_cast<int>(outer * 3);
        gfx::CanvasRect shadow(&list, list.GetCanvasResources()->circleShadowOutline.Get());
        shadow.SetColor({0, 0, 0, 255});
        shadow.DrawFilled({static_cast<int>(cx - size / 2), static_cast<int>(cy - size / 2), size, size});
        uint8_t hue, saturation, brightness;
        value.ToHSV(hue, saturation, brightness);
        gfx::Color pure, black{0, 0, 0, 255}, white{255, 255, 255, 255};
        pure.FromHSV(static_cast<uint8_t>(hueAngle * 40.584507f), 255, 255);
        const auto a = pointOnCircle(cx, cy, inner, hueAngle);
        const auto b = pointOnCircle(cx, cy, inner, hueAngle + fullTurn / 3);
        const auto c = pointOnCircle(cx, cy, inner, hueAngle - fullTurn / 3);
        DrawCircleAndTriangle(update, 64, cx, inner, cy, outer, a, pure, b, black, c, white);
        const int barHeight = update.CalcDpi(160), offset = update.CalcDpi(92);
        Rect alpha{static_cast<int>(cx + offset), static_cast<int>(cy - barHeight / 2), update.CalcDpi(16), barHeight};
        DrawAlphaBar(alpha, update);
        const int width = update.CalcDpi(80);
        Rect hex{static_cast<int>(cx - width / 2), static_cast<int>(cy + offset), width, update.CalcDpi(20)};
        Vector2 cursor{static_cast<float>(update.cursor.x), static_cast<float>(update.cursor.y)};
        Vector2 delta{cursor.x - cx, cursor.y - cy};
        UpdateSelection(update, delta, inner, outer, alpha, hex, saturation, brightness, cursor, a, b, c, pure, black, white);
        UpdateHexText();
        editor.bounds = hex;
        const auto previousText = editor.text;
        editor.Update(update);
        if (previousText != editor.text) {
            const char* digits = editor.text.c_str();
            if (*digits == '#') ++digits;
            unsigned int number;
            if (std::sscanf(digits, "%x", &number) == 1) {
                lastHexColor = decodeHex(number, std::strlen(digits));
                SetValue(lastHexColor);
            }
        }
    }
    gfx::CanvasRect fill(&list, nullptr);
    gfx::CanvasRect grid(&list, update.resources->alphaGrid.Get());
    const float tile = update.CalcDpi(inMultibox ? 14.f : 16.f);
    grid.SetUVScale(swatch.w / tile, swatch.h / tile);
    grid.DrawFilled(swatch);
    fill.SetColor(value);
    fill.DrawFilled(swatch);
    fill.SetColor({255, 255, 255, 100});
    fill.DrawOutline(swatch, 1);
    if (labeled) update.origin.y += row.h;
}
} // namespace aw::ui
