#include "hitboxselect.hpp"
#include "csgo_ui_rsrc_data.hpp"
#include "../csgo-sdk-x86/bonesetup.hpp"
#include "../aw-core-x86/round.hpp"
#include "../aw-gfx-x86/canvas_boxshadow.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-gfx-x86/renderresources.hpp"
#include "../aw-hk-x86/inputbase.hpp"
#include "../aw-ui-x86/context.hpp"
#include "../aw-ui-x86/objectupdate.hpp"
#include "../aw-ui-x86/resources.hpp"
#include <algorithm>
#include <cstdlib>

namespace aw::csgo::ui {
using aw::ui::Coord;
using aw::ui::ObjectBase;
using aw::ui::ObjectUpdate;
using aw::ui::Rect;
using gfx::CanvasTextAlign;

struct HitboxSelectPart { int left, top, right, bottom; };
const std::vector<std::vector<HitboxSelectPart>> HitboxSelectBox{
    {{235, 40, 300, 104}}, {{215, 104, 315, 174}},
    {{85, 112, 215, 200}, {85, 200, 190, 254}, {315, 112, 420, 220}, {340, 220, 430, 256}},
    {{210, 174, 317, 220}}, {{200, 220, 326, 283}},
    {{200, 283, 340, 358}}, {{200, 358, 340, 457}}, {{200, 457, 340, 505}}
};
const std::vector<std::vector<Coord>> HitboxSelectPos{
    {{266, 72}}, {{267, 139}}, {{170, 174}, {352, 182}}, {{270, 198}}, {{275, 251}},
    {{239, 324}, {297, 324}}, {{230, 412}, {297, 412}}, {{236, 478}, {308, 472}}
};
const std::vector<gfx::Color> HitboxSelectColor{
    {0, 0, 0, 0}, {0, 165, 227, 255}, {29, 197, 50, 255},
    {243, 139, 24, 255}, {227, 36, 15, 255}, {250, 20, 125, 255}
};
const std::vector<float> HitboxSelectDamage{0, 10, 25, 50, 100, 130};

HitboxSelection::HitboxSelection(ObjectBase* parent) : Object(parent) {
    rect.w = rect.h = 256;
    auto* resources = context->resources->renderResources;
    characters[0] = resources->LoadTexture(&rsrc::csgo_ui_rsrc_character0_png, 3);
    characters[1] = resources->LoadTexture(&rsrc::csgo_ui_rsrc_character1_png, 3);
    masks[0] = resources->LoadTexture(&rsrc::csgo_ui_rsrc_character0_mask_png, 3);
    masks[1] = resources->LoadTexture(&rsrc::csgo_ui_rsrc_character1_mask_png, 3);
}
HitboxSelection::~HitboxSelection() = default;
bool HitboxSelection::AllowVarHelper() { return false; }
HitboxSelect HitboxSelection::FromStudio(int index, sdk::StudioHitbox* box) {
    switch (box->group) {
    case 2: case 8: return HitboxSelect::Chest;
    case 3: return index == 2 ? HitboxSelect::Pelvis : HitboxSelect::Stomach;
    case 4: case 5: return HitboxSelect::Arms;
    case 6: case 7:
        if (index == 9 || index == 10) return HitboxSelect::Calves;
        if (index == 11 || index == 12) return HitboxSelect::Feet;
        return HitboxSelect::Thighs;
    default: return HitboxSelect::Head;
    }
}
HitboxFactor HitboxSelection::GetHitboxFactor(HitboxSelect part) {
    return factors[static_cast<int>(part)];
}
void HitboxSelection::Load(std::string_view value) {
    const int max = mode == Damage ? static_cast<int>(HitboxSelectDamage.back()) : mode == Factor ? 4 : 1;
    for (size_t i = 0; i < factors.size() && !value.empty(); ++i) {
        const int n = std::clamp(std::atoi(std::string(value).c_str()), 0, max);
        if (mode == Damage) damage[i] = static_cast<float>(n);
        else factors[i] = static_cast<HitboxFactor>(n);
        const auto next = value.find(' ');
        if (next == value.npos) break;
        value.remove_prefix(next + 1);
    }
}
std::string HitboxSelection::Save() {
    std::string result;
    for (size_t i = 0; i < factors.size(); ++i) {
        result += std::to_string(mode == Damage ? static_cast<int>(damage[i] + 0.5f) : static_cast<int>(factors[i]));
        result += ' ';
    }
    return result;
}
void HitboxSelection::Reset() {
    factors = defaultFactors;
    damage = defaultDamage;
}
void HitboxSelection::SetDefaultValue(std::initializer_list<HitboxFactor> values) {
    if (values.size() > factors.size()) return;
    std::copy(values.begin(), values.end(), factors.begin());
    std::copy(values.begin(), values.end(), defaultFactors.begin());
}

namespace {
Coord onImage(ObjectUpdate& update, const Rect& image, Coord point) {
    point = update.CalcDpi(point);
    return {image.x + point.x / 2, image.y + point.y / 2};
}
Rect partBounds(ObjectUpdate& update, const Rect& image, HitboxSelectPart part) {
    const auto a = onImage(update, image, {part.left, part.top});
    const auto b = onImage(update, image, {part.right, part.bottom});
    return {a.x, a.y, b.x - a.x, b.y - a.y};
}
Coord sliderAnchor(ObjectUpdate& update, const Rect& image, int region) {
    const auto& points = HitboxSelectPos[region];
    Coord result{};
    if (region == static_cast<int>(HitboxSelect::Arms)) {
        int best = std::numeric_limits<int>::max();
        for (auto point : points) {
            point = onImage(update, image, point);
            const int dx = update.cursor.x - point.x, dy = update.cursor.y - point.y;
            const int distance = dx * dx + dy * dy;
            if (distance < best) {
                best = distance;
                result = point;
            }
        }
        return result;
    }
    for (auto point : points) {
        result.x += point.x;
        result.y += point.y;
    }
    const int count = static_cast<int>(points.size());
    return onImage(update, image, {result.x / count, result.y / count});
}
gfx::Color damageColor(int value) {
    const auto end = HitboxSelectDamage.end();
    auto next = std::upper_bound(HitboxSelectDamage.begin() + 1, end, value);
    if (next == end) return HitboxSelectColor.back();
    const auto i = next - HitboxSelectDamage.begin() - 1;
    float t = (value - HitboxSelectDamage[i]) / (*next - HitboxSelectDamage[i]);
    if (i == 0 && value > 0) t = (t + 1) * 0.5f;
    return gfx::InterpolateColor(HitboxSelectColor[i].ToColorF(), HitboxSelectColor[i + 1].ToColorF(), t).ToColor();
}
void drawNumber(gfx::CanvasText& text, Coord pos, int stroke) {
    constexpr CanvasTextAlign center = CanvasTextAlign::Center;
    static const Coord nearOffsets[]{{-1, -1}, {1, 1}, {-1, 1}, {1, -1}, {-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    static const Coord farOffsets[]{{-2, 0}, {2, 0}, {0, -2}, {0, 2}};
    text.SetColor({0, 0, 0, 50});
    for (auto p : nearOffsets) text.DrawAlign({pos.x + p.x * stroke, pos.y + p.y * stroke}, center, center);
    text.SetColor({0, 0, 0, 25});
    for (auto p : farOffsets) text.DrawAlign({pos.x + p.x * stroke, pos.y + p.y * stroke}, center, center);
    text.SetColor({255, 255, 255, 255});
    text.DrawAlign(pos, center, center);
}
}

void HitboxSelection::Update(ObjectUpdate& update) {
    auto image = CalcRect(update);
    auto& list = update.render->GetRenderList();
    if (!description.empty()) {
        gfx::CanvasText text(&list, update.resources->labelFont.Get());
        text.SetText(description.c_str());
        text.SetColor({160, 160, 160, 255});
        text.Draw(static_cast<float>(image.x), static_cast<float>(image.y - update.CalcDpi(16)), INT_MAX);
    }
    if (legend.empty() && mode == Damage) legend = {"Off", "10", "25", "50", "100", "HP+"};
    if (legend.size() > 1) {
        const int inset = update.CalcDpi(6);
        for (size_t i = 0; i < legend.size() && i < HitboxSelectColor.size(); ++i) {
            const int y = image.y + update.CalcDpi(60) + static_cast<int>(i) * update.CalcDpi(18);
            const Rect square{image.x + inset, y + inset, inset, inset};
            gfx::CanvasRect swatch(&list, nullptr);
            swatch.SetColor(HitboxSelectColor[i]);
            swatch.DrawFilled(square);
            swatch.SetColor({255, 255, 255, 50});
            swatch.DrawOutline(square, 1);
            gfx::CanvasText caption(&list, update.resources->semiboldFont.Get());
            caption.SetText(legend[i].c_str());
            caption.DrawAlign({image.x + 3 * inset, y + update.CalcDpi(9)}, CanvasTextAlign::Left, CanvasTextAlign::Center);
        }
        image.x += update.CalcDpi(32);
    }
    gfx::CanvasRect picture(&list, characters[character].Get());
    picture.DrawFilled(image);
    const auto savedClip = list.GetScissor();
    const int active = static_cast<int>(std::count_if(factors.begin(), factors.end(), [](HitboxFactor f) {
        return f != HitboxFactor::Off;
    }));
    const int maxFactor = mode == Toggle ? 1 : 4;
    const bool left = update.input->IsButtonPressed(aw::hk::Button::Mouse1);
    const bool right = update.input->IsButtonPressed(aw::hk::Button::Mouse2);
    if (left) leftClickTime = update.elapsedSeconds;
    if (right) rightClickTime = update.elapsedSeconds;
    if (!update.input->IsButtonDown(aw::hk::Button::Mouse1)) dragged = -1;
    else if (dragged >= 0) {
        const float t = std::clamp(static_cast<float>(update.cursor.x - slider.x) / slider.w, 0.0f, 1.0f);
        damage[dragged] = RoundFloat(t * 130, t < 0.1f ? 1.0f : 2.0f);
    }
    bool anyHover = false;
    for (int i = 0; i < 8; ++i) {
        const auto& parts = HitboxSelectBox[i];
        const bool over = dragged >= 0 ? dragged == i : std::any_of(parts.begin(), parts.end(), [&](auto part) {
            return partBounds(update, image, part).IsOver(update.cursor);
        });
        if (over) {
            anyHover = true;
            hover[i] = std::min(1.0f, hover[i] + update.deltaSeconds * 15);
            if (lastClicked != i) lastClicked = -1;
            if (mode == Damage) {
                if (left) {
                    auto anchor = sliderAnchor(update, image, i);
                    const int width = update.CalcDpi(100);
                    slider = {anchor.x - width / 2, anchor.y + update.CalcDpi(10), width, update.CalcDpi(6)};
                    lastClicked = dragged = i;
                }
            } else if (left) {
                factors[i] = static_cast<HitboxFactor>(std::min(static_cast<int>(factors[i]) + 1, maxFactor));
                lastClicked = i;
            } else if (right && (active != 1 || factors[i] != HitboxFactor::First)) {
                factors[i] = static_cast<HitboxFactor>(std::max(0, static_cast<int>(factors[i]) - 1));
                lastClicked = i;
            }
        } else hover[i] = std::max(0.0f, hover[i] - update.deltaSeconds * 7.5f);

        const int value = static_cast<int>(damage[i] + 0.5f);
        gfx::Color fill{0, 0, 0, 0}, highlight{0, 0, 0, 0};
        if (mode == Damage) {
            fill = damageColor(value);
            if (over) highlight = value > 0 ? gfx::Color{255, 255, 255, 60} : gfx::Color{240, 240, 240, 30};
        } else {
            const auto factor = static_cast<int>(factors[i]);
            if (factor > 0) {
                fill = HitboxSelectColor[factor];
                fill.a = 220;
            }
            if (lastClicked != i && factor + 1 <= maxFactor) {
                highlight = HitboxSelectColor[factor + 1];
                highlight.a = static_cast<unsigned char>(hover[i] * 127);
            }
        }
        gfx::CanvasRect mask(&list, masks[character].Get());
        for (auto part : parts) {
            auto bounds = partBounds(update, image, part);
            if (bounds.y + bounds.h < savedClip.y) continue;
            if (bounds.y < savedClip.y) {
                bounds.h -= savedClip.y - bounds.y;
                bounds.y = savedClip.y;
            }
            list.SetScissor(gfx::Scissor(bounds));
            if (fill.a) { mask.SetColor(fill); mask.DrawFilled(image); }
            if (highlight.a) { mask.SetColor(highlight); mask.DrawFilled(image); }
        }
        if (mode == Damage && (value > 0 || over)) {
            list.SetScissor(savedClip);
            gfx::CanvasText number(&list, update.resources->labelFont.Get());
            const std::string caption = value > 100 ? "H" + std::to_string(value - 100) : std::to_string(value);
            number.SetText(caption.c_str());
            for (auto point : HitboxSelectPos[i])
                drawNumber(number, onImage(update, image, point), std::max(1, update.CalcDpi(1)));
        }
    }
    list.SetScissor(savedClip);
    if (mode == Damage && dragged >= 0) {
        gfx::CanvasBoxShadow shadow(&list);
        shadow.SetColor({0, 0, 0, 150});
        shadow.SetRadius(static_cast<float>(update.CalcDpi(24)));
        shadow.DrawOutline(slider);
        gfx::CanvasRoundRect track(&list);
        track.SetRoundFactor(static_cast<float>(update.CalcDpi(3)));
        track.SetColor({75, 75, 75, 255});
        track.Draw(slider, true);
        track.SetColor({255, 255, 255, 50});
        track.Draw(slider, false);
        const int end = slider.x + static_cast<int>(slider.w * damage[dragged] / 130.0f);
        gfx::AutoScissorScope clip(update.render, {0, slider.y, end, slider.h});
        track.SetColor({220, 220, 220, 150});
        track.Draw(slider, true);
    }
    if (!anyHover) lastClicked = -1;
    update.origin.y += image.h;
}
}
