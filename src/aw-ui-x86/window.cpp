#include "window.hpp"
#include "context.hpp"
#include "objectmgr.hpp"
#include "objectupdate.hpp"
#include "resources.hpp"
#include "themetab.hpp"
#include "../aw-core-x86/angletype.hpp"
#include "../aw-gfx-x86/canvas_boxshadow.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-hk-x86/inputbase.hpp"

#include <fmt/core.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>

#if defined(_MSC_VER) && defined(_M_IX86)
extern "C" void __cdecl __libm_sse2_sinf();
#elif defined(_WIN32) && defined(__i386__)
extern "C" float __attribute__((sseregparm)) __libm_sse2_sinf(float);
#endif

namespace aw::ui {
namespace {
uint8_t colorByte(float value) {
    // CVTTSS2SI leaves a zero low byte for NaN and out-of-range values.
    if (!(value >= -2147483648.0f && value < 2147483648.0f)) return 0;
    return static_cast<uint8_t>(static_cast<int>(value));
}

// The original Win32 CRT helper receives and returns its argument in XMM0.
#if defined(_MSC_VER) && defined(_M_IX86)
__declspec(noinline)
#endif
float highlightSine(float value) {
#if defined(_MSC_VER) && defined(_M_IX86)
    __asm {
        movss xmm0, value
        call __libm_sse2_sinf
        movss value, xmm0
    }
    return value;
#elif defined(_WIN32) && defined(__i386__)
    return __libm_sse2_sinf(value);
#else
    return std::sin(value);
#endif
}
}

WindowHeaderButton::WindowHeaderButton(const WindowHeaderButton&) = default;
WindowHeaderButton::WindowHeaderButton(WindowHeaderButton&&) noexcept(false) = default;

Window::Window(Context* context) : Window(context->objectMgr) {}
Window::Window(ObjectBase* parent) : Object(parent) {}
Window::~Window() = default;

void Window::EnableSearchbar() {
    if (!search) search = std::make_unique<component::WindowSearch>(this);
}

void Window::QueueTopmostObject(const WindowTopmostObject& object) {
    topmostObjects.push_back(object);
}

void Window::AddHeaderButton(const WindowHeaderButton& button) {
    headerButtons.push_back(button);
}

void Window::UpdateHeaderButtons(WindowUpdate& frame) {
    auto& update = frame.update;
    int offset = 0;
    bool first = true;
    for (auto& button : headerButtons) {
        const int width = update.CalcDpi(button.width);
        const int height = update.CalcDpi(std::min(detail::subtractPixels(GetHeaderHeight(), 2), button.width));
        offset = detail::subtractPixels(offset, width);
        const int right = detail::addPixels(rect.x, update.CalcDpi(rect.w));
        const Rect bounds{detail::addPixels(right, offset), rect.y, width, height};

        if (bounds.IsOver(update.cursor)) {
            if (update.input->IsButtonPressed(hk::Button::Mouse1)) {
                button.callback(this);
                button.hover = 0.0f;
            } else if (fade >= 1.0f) {
                button.hover = std::min(update.deltaSeconds * 15.0f + button.hover, 1.0f);
            }
        } else {
            button.hover = std::max(button.hover - update.deltaSeconds * 7.5f, 0.0f);
        }

        auto* list = update.render ? &update.render->GetRenderList() : nullptr;
        if (button.hover > 0.0f) {
            const gfx::Color backgroundColor{0, 0, 0, colorByte(button.hover * 100.0f)};
            if (roundedCorners) {
                gfx::CanvasRoundRect background(list);
                background.SetColor(backgroundColor);
                background.SetRoundCorners(false, first, false, false);
                background.SetRoundFactor(frame.radius);
                background.Draw(bounds, true);
            } else {
                gfx::CanvasRect background(list, nullptr);
                background.SetColor(backgroundColor);
                background.DrawFilled(bounds);
            }
        }

        const auto shade = static_cast<uint8_t>(200 + colorByte(button.hover * 50.0f));
        const gfx::Color foreground{shade, shade, shade, 255};
        if (button.icon) {
            const int size = update.CalcDpi(button.iconSize);
            const int x = detail::addPixels(bounds.x, detail::subtractPixels(width, size) / 2);
            const int y = detail::addPixels(bounds.y, detail::subtractPixels(height, size) / 2);
            // The button selects icon mode. The bound texture comes from the UI resources.
            gfx::CanvasRect iconCanvas(list, update.resources->exitIcon.Get());
            iconCanvas.SetColor(foreground);
            iconCanvas.DrawFilled({x, y, size, size});
        } else {
            gfx::CanvasText text(list, update.resources->headerButtonFont.Get());
            text.SetColor(foreground);
            text.SetText(button.label.c_str());
            text.Draw(bounds, gfx::CanvasTextAlign::Center);
        }
        first = false;
    }
}

void WindowCloseExitCallback(Window* window) {
    window->open = false;
}

void WindowRemoveExitCallback(Window* window) {
    window->Delete();
}

WindowHeaderButton WindowExitButton(Window* window, void (*callback)(Window*)) {
    WindowHeaderButton button{};
    button.icon = window->context->resources->exitIcon;
    button.iconSize = 18;
    button.width = window->GetHeaderHeight();
    button.callback = callback;
    return button;
}

void Window::SetIcon(gfx::ResourceRef<gfx::Texture> texture, float scale) {
    icon = texture;
    iconScale = scale;
}

int Window::GetHeaderHeight() {
    if (headerHeight != -1) return headerHeight;
    return headerTabs ? 48 : 24;
}

int Window::GetFooterHeight() {
    return footerLeft.empty() && footerRight.empty() ? 4 : 24;
}

void Window::DrawFooter(WindowUpdate& frame) {
    auto& update = frame.update;
    auto& theme = *update.theme;
    auto color = theme.footerBackground->value;
    if (!showFooter) {
        if (!showBackground) return;
        color = theme.lowPolyBackground2->value;
    }

    auto* list = update.render ? &update.render->GetRenderList() : nullptr;
    auto& footer = frame.footer;
    if (roundedCorners) {
        Rect extended = footer;
        extended.y = detail::subtractPixels(footer.y, footer.h);
        extended.h = detail::addPixels(footer.h, footer.h);
        gfx::AutoScissorScope clip(update.render, gfx::Scissor(footer));
        gfx::CanvasRoundRect background(list);
        background.SetColor(color);
        background.SetRoundCorners(false, false, true, true);
        background.SetRoundFactor(frame.radius);
        background.Draw(extended, true);
    } else {
        gfx::CanvasRect background(list, nullptr);
        background.SetColor(color);
        background.DrawFilled(footer);
    }

    auto* font = update.resources->semiboldFont.Get();
    constexpr int allChars = std::numeric_limits<int>::max();
    auto drawLabel = [&](const std::string& label, bool left) {
        gfx::CanvasText text(list, font);
        text.SetColor(theme.footerText->value);
        text.SetText(label.c_str());
        const int margin = update.CalcDpi(8);
        int x;
        if (left) {
            text.SetRichTextEnabled(true);
            text.SetRichFonts(update.resources->headerButtonFont.Get(), update.resources->mediumFont.Get());
            x = detail::addPixels(footer.x, margin);
        } else {
            const int right = detail::addPixels(footer.x, footer.w);
            x = detail::subtractPixels(detail::subtractPixels(right, margin), text.GetWidth(allChars));
        }
        const int center = detail::addPixels(footer.y, footer.h / 2);
        const int y = detail::subtractPixels(center, text.GetHeight() / 2);
        text.Draw(static_cast<float>(x), static_cast<float>(y), allChars);
    };
    if (!footerLeft.empty()) drawLabel(footerLeft, true);
    if (!footerRight.empty()) drawLabel(footerRight, false);
}

void Window::DrawHeader(WindowUpdate& frame) {
    if (!showHeader) return;
    using detail::addPixels;
    using detail::subtractPixels;
    auto& update = frame.update;
    auto* list = update.render ? &update.render->GetRenderList() : nullptr;
    const Rect& header = frame.header;
    auto& theme = *update.theme;
    if (roundedCorners) {
        gfx::CanvasRoundRect background(list);
        background.SetColor(theme.headerBackground->value);
        background.SetRoundCorners(true, true, false, false);
        background.SetRoundFactor(frame.radius);
        background.Draw(header, true);
    } else {
        gfx::CanvasRect background(list, nullptr);
        background.SetColor(theme.headerBackground->value);
        background.DrawFilled(header);
    }

    gfx::CanvasRect line(list, nullptr);
    line.SetColor(theme.headerLine->value);
    const int thickness = update.CalcDpi(2);
    line.DrawFilled({header.x, addPixels(header.y, subtractPixels(header.h, thickness)), header.w, thickness});
    int& left = frame.headerLeftOffset;
    int& right = frame.headerRightOffset;
    const int gap = update.CalcDpi(8);
    if (icon) {
        gfx::CanvasRect image(list, icon.Get());
        const float half = std::floor(static_cast<float>(header.h) * iconScale * 0.5f);
        const float x = static_cast<float>(addPixels(addPixels(header.x, left), header.h / 2));
        const float y = static_cast<float>(addPixels(header.y, header.h / 2));
        image.DrawFilled(x - half, y - half, x + half, y + half);
        left = addPixels(left, header.h);
        if (headerTabs) left = addPixels(left, gap);
    } else {
        left = addPixels(left, gap);
    }
    if (!name.empty()) {
        gfx::CanvasText title(list, update.resources->semiboldFont.Get());
        title.SetColor(theme.headerText->value);
        title.SetText(name.c_str());
        title.SetRichTextEnabled(true);
        title.SetRichFonts(update.resources->headerButtonFont.Get(), update.resources->mediumFont.Get());
        const int y = addPixels(header.y, addPixels(header.h, std::max(2, thickness / 2)) / 2);
        title.DrawAlign(static_cast<float>(addPixels(header.x, left)), static_cast<float>(y),
                        gfx::CanvasTextAlign::Left, gfx::CanvasTextAlign::Center);
        left = addPixels(addPixels(left, title.GetWidth(std::numeric_limits<int>::max())), gap);
    }
    if (search) {
        const int width = update.CalcDpi(192);
        const int height = update.CalcDpi(20);
        const int inset = subtractPixels(header.h / 2, height / 2);
        const int x = subtractPixels(subtractPixels(addPixels(header.x, header.w), inset), width);
        search->editor.bounds = {x, addPixels(header.y, inset), width, height};
        search->Update(update);
        right = addPixels(addPixels(right, width), addPixels(inset, inset));
    }
    if (headerTabs) {
        right = addPixels(right, update.CalcDpi(tabRightPadding));
        const int height = update.CalcDpi(40);
        const unsigned int count = static_cast<unsigned int>(children.size());
        const unsigned int available = subtractPixels(subtractPixels(subtractPixels(header.w, left), right), gap);
        // The original uses unsigned division and requires at least one child.
        const int width = static_cast<int>((available / count) * count);
        headerTabs->bounds = {addPixels(header.x, left), addPixels(header.y, subtractPixels(header.h, height)),
                              width, subtractPixels(height, thickness)};
        headerTabs->Update(update);
        left = addPixels(addPixels(left, width), addPixels(gap, gap));
    }
}

int Window::CalcTakenHeight() {
    return detail::addPixels(GetHeaderHeight(), GetFooterHeight());
}

WindowUpdate::WindowUpdate(Window* window, ObjectUpdate& frame)
    : update(frame), bounds(window->CalcRect(frame)), headerLeftOffset(0), headerRightOffset(0) {
    const int headerSize = frame.CalcDpi(window->GetHeaderHeight());
    header = {bounds.x, bounds.y, bounds.w, window->showHeader ? headerSize : 0};
    int footerSize = frame.CalcDpi(window->GetFooterHeight());
    if (window->headerTabs) footerSize = std::max(footerSize, frame.CalcDpi(12));
    const int aboveFooter = detail::subtractPixels(bounds.h, footerSize);
    footer = {bounds.x, detail::addPixels(bounds.y, aboveFooter), bounds.w, footerSize};
    body = {bounds.x, detail::addPixels(bounds.y, header.h), bounds.w, detail::subtractPixels(aboveFooter, header.h)};
    radius = static_cast<float>(frame.CalcDpi(window->headerTabs || !window->footerLeft.empty()
                                             || !window->footerRight.empty() ? 6 : 4));
}

void Window::HandleMovement(ObjectUpdate& update) {
    if (movementDisabled) return;
    Rect header = CalcRect(update);
    header.h = update.CalcDpi(GetHeaderHeight());
    if (headerTabs) header.w = header.h;

    if (update.input->IsButtonDown(hk::Button::Mouse1)) {
        if (!dragging && update.input->IsButtonPressed(hk::Button::Mouse1) && header.IsOver(update.cursor)) {
            dragging = true;
            dragOffset = {detail::subtractPixels(update.originalCursor.x, header.x),
                          detail::subtractPixels(update.originalCursor.y, header.y)};
        }
        if (dragging) {
            rect.x = detail::subtractPixels(update.originalCursor.x, dragOffset.x);
            rect.y = detail::subtractPixels(update.originalCursor.y, dragOffset.y);
        }
    } else {
        dragging = false;
    }
    rect.x = std::min(std::max(rect.x, 0), detail::subtractPixels(update.render->GetScreenWidth(), header.h));
    rect.y = std::min(std::max(rect.y, 0), detail::subtractPixels(update.render->GetScreenHeight(), header.h));
}

void Window::HighlightObject(ObjectBase* object, float time) {
    highlighted = object;
    highlightTime = time;
}

void Window::PreUpdateObject(ObjectBase* object, ObjectUpdate& update) {
    if (object != highlighted) return;
    const float remaining = (highlightTime + 2.0f) - update.elapsedSeconds;
    if (!(remaining > 0.0f)) return;
    object->CalcRect(update);
    auto& color = update.render->GetRenderList().ColorModulation();
    const float phase = remaining * aw::kPi;
    const auto previous = color;
    color = {previous.r * 0.1f, (highlightSine(phase + phase) * 0.25f + 0.75f) * previous.g,
             previous.b * 0.1f, previous.a};
}

void Window::PostUpdateObject(ObjectBase* object, ObjectUpdate& update, Rect& rect) {
    if (!object->AllowVarHelper() || object->fullName.empty() || object->GetFlag(ObjectFlag::DisableVarHelper)) return;

    const bool hovered = rect.IsOver(update.cursor);
    if (hovered && !helperOpen && update.input->IsButtonPressed(hk::Button::Mouse2)) {
        helperOpen = true;
        capturingBind = false;
        helperJustOpened = true;
        helperAnchor = {rect.x, rect.y, rect.w, rect.h};
        helperObject = object;
        helperAction = 0;
        helperKey = hk::Button::None;
        bindValueCount = 0;
        update.objectMgr->SetObjectLock(object);
    }

    Coord label{detail::addPixels(rect.x, rect.w), rect.y};
    for (auto* child : object->children) {
        if (child->GetType() != ColorPicker::typeId || child->GetFlag(ObjectFlag::Hidden)) continue;
        const int offset = update.CalcDpi(detail::subtractPixels(child->GetRect().x, object->GetRect().x));
        label.x = std::min(label.x, detail::addPixels(detail::subtractPixels(rect.x, update.CalcDpi(4)), offset));
    }
    if (rect.w < update.CalcDpi(256)) label.y = detail::subtractPixels(label.y, update.CalcDpi(8));

    float opacity = 1.0f;
    if (object->boundButton == hk::Button::None && !(helperOpen && helperObject == object)) {
        if (!hovered || helperOpen) return;
        // IMUL and ADD wrap to 32 bits before the signed radius comparison.
        const unsigned dx = detail::subtractPixels(update.cursor.x, label.x);
        const unsigned dy = detail::subtractPixels(update.cursor.y, label.y);
        const int distanceSquared = static_cast<int>(dx * dx + dy * dy);
        const int radius = update.CalcDpi(256);
        const unsigned radiusBits = static_cast<unsigned>(radius);
        float proximity = 0.0f;
        if (distanceSquared < static_cast<int>(radiusBits * radiusBits)) {
            proximity = 1.0f - std::sqrt(static_cast<float>(distanceSquared)) * (1.0f / static_cast<float>(radius));
        }
        opacity = proximity > 0.5f ? proximity : 0.5f;
    }

    std::string key = object->boundButton == hk::Button::None ? "[]" :
        "[ " + std::string(update.input->GetButtonName(object->boundButton)) + " ]";
    auto* list = update.render ? &update.render->GetRenderList() : nullptr;
    gfx::CanvasText text(list, update.resources->labelFont.Get());
    text.SetText(key.c_str());
    constexpr int allChars = std::numeric_limits<int>::max();
    label.x = detail::subtractPixels(label.x, text.GetWidth(allChars));
    const Rect shadowRect{label.x, label.y, text.GetWidth(allChars), text.GetHeight()};
    gfx::CanvasBoxShadow shadow(list);
    shadow.SetRadius(static_cast<float>(update.CalcDpi(6)));
    const auto alpha = static_cast<uint8_t>(static_cast<int>(opacity * 255.0f));
    shadow.SetColor({0, 0, 0, alpha});
    shadow.DrawOutline(shadowRect);
    text.SetColor({255, 255, 255, alpha});
    text.Draw(label);
}

void Window::SetFooterLeft(const char* text) { footerLeft = text; }
void Window::SetFooterRight(const char* text) { footerRight = text; }
void Window::SetOpenKey(hk::Button button) { toggleButton = button; }
std::string Window::Save() {
    return fmt::format("{} {}", rect.x, rect.y);
}

void Window::Load(std::string_view value) {
    int x, y;
    // The original passes the data pointer directly to the CRT's C-string scanner.
#if defined(__MINGW32__)
    // MinGW's standard name redirects to its GNU scanner. This alias imports msvcrt!sscanf.
    constexpr auto scan = ::__ms_sscanf;
#else
    constexpr auto scan = std::sscanf;
#endif
    if (scan(value.data(), "%i %i", &x, &y) == 2) {
        rect.x = x;
        rect.y = y;
    }
}

void Window::Reset() {}
void Window::OnResize() {}
bool Window::AllowVarHelper() { return false; }
void Window::UpdateWindow(WindowUpdate&) {}

} // namespace aw::ui
