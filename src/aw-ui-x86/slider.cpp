#include "slider.hpp"
#include "objectupdate.hpp"
#include "resources.hpp"
#include "../aw-core-x86/round.hpp"
#include "../aw-gfx-x86/canvas_boxshadow.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-hk-x86/inputbase.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fmt/format.h>

namespace aw::ui {
Slider::Slider(ObjectBase* parent) : Object(parent) { rect.h = 32; }
float Slider::Bounded(float number) const {
    if (number > maximum) return maximum;
    return number < minimum ? minimum : number;
}
float Slider::Snapped(float number) const {
    const auto clamped = Bounded(number);
    return clamped == minimum || clamped == maximum ? clamped : Bounded(aw::RoundFloat(clamped, step));
}
float Slider::GetValue() { return Bounded(value); }
void Slider::Reset() { value = defaultValue; }
void Slider::SetDefault() { defaultValue = value; }
void Slider::SetRange(float low, float high, float increment) {
    minimum = low;
    maximum = high;
    step = increment;
}
void Slider::SetValue(float number) {
    displayValue = value = maximum == minimum ? number : Snapped(number);
}
void Slider::Load(std::string_view text) {
    SetValue(static_cast<float>(std::atof(std::string(text).c_str())));
}
std::string Slider::Save() { return fmt::format("{}", value); }

void SliderFormatDefault(Slider* slider, char* buffer) {
    auto result = fmt::format_to_n(buffer, 127, "{:g}", slider->GetValue());
    *result.out = 0;
}
void SliderFormatDegrees(Slider* slider, char* buffer) {
    SliderFormatDefault(slider, buffer);
    std::strcat(buffer, "°");
}
void SliderFormatMilliseconds(Slider* slider, char* buffer) {
    SliderFormatDefault(slider, buffer);
    std::strcat(buffer, " ms");
}
void SliderFormatPercent(Slider* slider, char* buffer) {
    SliderFormatDefault(slider, buffer);
    std::strcat(buffer, "%");
}
void SliderFormatRPM(Slider* slider, char* buffer) {
    SliderFormatDefault(slider, buffer);
    std::strcat(buffer, " rpm");
}

void Slider::UpdateSliderButton(SliderUpdate& frame) {
    auto& update = frame.update;
    Rect hit = frame.track;
    hit.x = frame.bar.x;
    hit.w = frame.bar.w;
    const bool over = hit.IsOver(update.cursor);
    if (over) {
        hover = std::min(1.f, hover + update.deltaSeconds * 15);
        if (update.input->IsButtonPressed(hk::Button::Mouse1)) dragging = true;
    } else hover = std::max(.125f, hover - update.deltaSeconds * 7.5f);
    if (!update.state74 || !update.input->IsButtonDown(hk::Button::Mouse1)) dragging = false;
    if (dragging) {
        hover = std::min(1.f, hover + update.deltaSeconds * 15);
        const float fraction = std::clamp((update.originalCursor.x - frame.track.x) / float(frame.track.w), 0.f, 1.f);
        value = Snapped(minimum + fraction * (maximum - minimum));
    }
    const float range = maximum - minimum;
    const float distance = std::fabs(value - displayValue) > step ? range : 2 * (range * update.deltaSeconds);
    if (value > displayValue) displayValue = std::min(value, displayValue + distance);
    else if (value < displayValue) displayValue = std::max(value, displayValue - distance);
}

void Slider::DrawSliderBar(SliderUpdate& frame) {
    auto& update = frame.update;
    auto* list = &update.render->GetRenderList();
    gfx::CanvasBoxShadow shadow(list);
    shadow.SetColor({0, 0, 0, static_cast<uint8_t>(hover * 127)});
    shadow.SetRadius(static_cast<float>(update.CalcDpi(16)));
    shadow.DrawOutline(frame.bar);
    gfx::CanvasRoundRect bar(list);
    bar.SetRoundFactor(static_cast<float>(update.CalcDpi(3)));
    const auto shade = static_cast<uint8_t>(50 + static_cast<int>(hover * 25));
    bar.SetColor({shade, shade, shade, 255});
    bar.Draw(frame.bar, true);
    bar.SetColor({255, 255, 255, 50});
    bar.Draw(frame.bar, false);
    auto clip = gfx::Scissor(frame.track);
    const float position = Bounded(displayValue);
    const float range = maximum - minimum;
    if (minimum < 0 && maximum > 0) {
        const float fraction = position <= 0 ? -(position / minimum) : position / maximum;
        const float bias = ((maximum + minimum) * .5f / range) * .5f;
        const float end = fraction * .5f + bias + .5f;
        const float left = std::min(end, bias + .5f);
        const float right = std::max(end, bias + .5f);
        clip.x = static_cast<int>(left * clip.w + clip.x);
        clip.w = static_cast<int>((right - left) * clip.w);
    } else {
        clip.w = clip.x + static_cast<int>((position - minimum) / range * clip.w);
        clip.x = 0;
    }
    gfx::AutoScissorScope scope(update.render, clip);
    bar.SetColor({220, 220, 220, 150});
    bar.Draw(frame.bar, true);
}

void Slider::DrawSliderButton(SliderUpdate& frame) {
    auto& update = frame.update;
    auto* list = &update.render->GetRenderList();
    auto drawStep = [&](Rect bounds, gfx::Texture* texture, float amount) {
        gfx::CanvasRect icon(list, texture);
        icon.DrawFilled(bounds);
        gfx::CanvasRoundRect highlight(list);
        highlight.SetColor({255, 255, 255, static_cast<uint8_t>(amount * 50)});
        highlight.SetRoundFactor(static_cast<float>(update.CalcDpi(2)));
        highlight.Draw(bounds, true);
    };
    drawStep(frame.add, update.resources->sliderAdd.Get(), addHover);
    drawStep(frame.subtract, update.resources->sliderSubtract.Get(), subtractHover);
    const float fraction = (Bounded(displayValue) - minimum) / (maximum - minimum);
    const int x = frame.track.x + static_cast<int>(fraction * frame.track.w);
    const int y = frame.track.y + frame.track.h / 2;
    Rect thumb{x, y, 0, 0};
    thumb.Padding(update.CalcDpi(8));
    char buffer[128]{};
    format(this, buffer);
    gfx::CanvasText label(list, update.resources->labelFont.Get());
    label.SetText(buffer);
    int labelY = y + update.CalcDpi(14);
    if (dragging) {
        labelY = y - update.CalcDpi(14);
        const int pad = update.CalcDpi(8);
        const int halfW = label.GetWidth(std::numeric_limits<int>::max()) / 2 + pad;
        const int halfH = label.GetHeight() / 2 + pad;
        gfx::CanvasBoxShadow shadow(list);
        shadow.SetColor({0, 0, 0, 255});
        shadow.SetRadius(static_cast<float>(update.CalcDpi(16)));
        shadow.DrawOutline(float(x - halfW), float(labelY - halfH), float(x + halfW), float(labelY + halfH));
    }
    label.DrawAlign({x, labelY}, gfx::CanvasTextAlign::Center, gfx::CanvasTextAlign::Center);
    gfx::CanvasRect button(list, update.resources->sliderThumb.Get());
    const auto shade = static_cast<uint8_t>(static_cast<int>(hover * 50) + 200);
    button.SetColor({shade, shade, shade, 255});
    button.DrawFilled(thumb);
}

void Slider::Update(ObjectUpdate& update) {
    SliderUpdate frame{update, CalcRect(update), {}, {}, {}, {}};
    if (!description.empty()) frame.bounds.h += update.CalcDpi(14);
    const int inset = update.CalcDpi(3);
    const int height = update.CalcDpi(6);
    frame.bar = {frame.bounds.x + inset, frame.bounds.y + frame.bounds.h - 2 * height, frame.bounds.w - 2 * inset, height};
    frame.subtract = {frame.bar.x, frame.bar.y, height, height};
    frame.add = {frame.bar.x + frame.bar.w - height, frame.bar.y, height, height};
    frame.subtract.Padding(inset);
    frame.add.Padding(inset);
    frame.bar.x += frame.add.w;
    frame.bar.w -= frame.add.w + frame.subtract.w;
    const int pad = update.CalcDpi(4);
    frame.track = {frame.bar.x + pad, frame.bar.y - pad, frame.bar.w - 2 * pad, frame.bar.h + 2 * pad};
    UpdateSliderButton(frame);
    auto stepButton = [&](Rect& box, float& animation, bool add) {
        if (box.IsOver(update.cursor)) {
            animation = std::min(1.f, animation + update.deltaSeconds * 15.f);
            if (update.input->IsButtonPressed(hk::Button::Mouse1))
                value = add ? std::min(maximum, value + step) : std::max(minimum, value - step);
        } else animation = std::max(.125f, animation - update.deltaSeconds * 7.5f);
    };
    stepButton(frame.subtract, subtractHover, false);
    stepButton(frame.add, addHover, true);
    auto* list = &update.render->GetRenderList();
    gfx::CanvasText title(list, update.resources->semiboldFont.Get());
    title.SetText(name.c_str());
    title.Draw(Coord{frame.bounds.x, frame.bounds.y});
    if (!description.empty()) {
        gfx::CanvasText detail(list, update.resources->labelFont.Get());
        detail.SetText(description.c_str());
        detail.SetColor({160, 160, 160, 255});
        detail.Draw(Coord{frame.bounds.x, frame.bounds.y + title.GetHeight() + update.CalcDpi(8)});
    }
    DrawSliderBar(frame);
    DrawSliderButton(frame);
    update.origin = {frame.bounds.x, frame.bounds.y + frame.bounds.h};
}
} // namespace aw::ui
