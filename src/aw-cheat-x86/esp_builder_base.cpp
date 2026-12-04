#include "esp_builder_base.hpp"
#include "esp_base.hpp"
#include "../aw-core-x86/round.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-gfx-x86/texture.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fmt/format.h>
#include <string>

namespace aw::cheat {

namespace {

constexpr aw::gfx::Color kOutlineShadowColor{0, 0, 0, 150};

} // namespace

EspBuilderBase::EspBuilderBase(EspBase* esp, aw::gfx::RenderContext* context, double extra)
    : m_esp(esp)
    , m_ctx(context)
    , m_extra(extra) {}

aw::gfx::RenderList* EspBuilderBase::GetRenderList() const {
    return m_ctx ? &m_ctx->GetRenderList() : nullptr;
}

void EspBuilderBase::DrawBar(
    float progress,
    int displayValue,
    EspPosition pos,
    aw::gfx::Color c1,
    aw::gfx::Color c2) {
    const int idx = static_cast<int>(pos);
    if (idx < 0 || idx > 4) {
        return;
    }

    float x0 = 0.0f;
    float y0 = 0.0f;
    float x1 = 0.0f;
    float y1 = 0.0f;

    switch (pos) {
        case EspPosition::Top:
            x0 = m_left;
            y0 = (m_top - 5.0f) - m_barOffsets[0];
            x1 = m_right;
            y1 = (m_top - 3.0f) - m_barOffsets[0];
            break;
        case EspPosition::Bottom:
            x0 = m_left;
            y0 = (m_bottom + 3.0f) + m_barOffsets[1];
            x1 = m_right;
            y1 = (m_bottom + 5.0f) + m_barOffsets[1];
            break;
        case EspPosition::Left:
            x0 = (m_left - 5.0f) - m_barOffsets[2];
            y0 = m_top;
            x1 = (m_left - 3.0f) - m_barOffsets[2];
            y1 = m_bottom;
            break;
        case EspPosition::Right:
            x0 = (m_right + 3.0f) + m_barOffsets[3];
            y0 = m_top;
            x1 = (m_right + 5.0f) + m_barOffsets[3];
            y1 = m_bottom;
            break;
        case EspPosition::Center: {
            const float midY = aw::RoundFloat((m_bottom + m_top) * 0.5f, 1.0f);
            const float offset = m_textOffsets[4] + m_barOffsets[4];
            x0 = m_left + 5.0f;
            y0 = midY + offset;
            x1 = m_right - 5.0f;
            y1 = y0 + 3.0f;
            break;
        }
    }

    aw::gfx::RenderList* list = GetRenderList();

    aw::gfx::CanvasRect bgRect(list, nullptr);
    bgRect.SetColor(kOutlineShadowColor);
    bgRect.DrawFilled(x0 - 1.0f, y0 - 1.0f, x1 + 1.0f, y1 + 1.0f);

    aw::gfx::CanvasRect fgRect(list, nullptr);
    const aw::gfx::Color fillColor =
        aw::gfx::InterpolateColor(c2.ToColorF(), c1.ToColorF(), progress).ToColor();
    fgRect.SetColor(fillColor);

    if (pos == EspPosition::Left || pos == EspPosition::Right) {
        fgRect.DrawFilled(x0, y1 - (y1 - y0) * progress, x1, y1);
    } else {
        fgRect.DrawFilled(x0, y0, (x1 - x0) * progress + x0, y1);
    }

    if (displayValue != -1) {
        const std::string label = fmt::format("{}", displayValue);
        aw::gfx::CanvasText textCanvas(list, m_esp->GetFontSmall());
        textCanvas.SetText(label.c_str());

        float tx = 0.0f;
        float ty = 0.0f;
        if (pos == EspPosition::Left || pos == EspPosition::Right) {
            tx = (x1 + x0) * 0.5f;
            ty = y1 - (y1 - y0) * progress;
        } else {
            tx = (x1 - x0) * progress + x0;
            ty = (y1 + y0) * 0.5f;
        }

        tx = aw::RoundFloat(tx, 1.0f);
        ty = aw::RoundFloat(ty, 1.0f);

        textCanvas.SetColor(aw::gfx::Color{255, 255, 255, 255});
        textCanvas.DrawAlign(tx, ty, aw::gfx::CanvasTextAlign::Center, aw::gfx::CanvasTextAlign::Center);
    }

    m_barOffsets[idx] += 5.0f;
    UpdateRegion(x0, y0, x1, y1);
}

void EspBuilderBase::DrawBox(bool outline) {
    aw::gfx::RenderList* list = GetRenderList();

    if (outline) {
        aw::gfx::CanvasRect outlineRect(list, nullptr);
        outlineRect.SetColor(kOutlineShadowColor);
        outlineRect.DrawOutline(m_left - 1.0f, m_top - 1.0f, m_right + 1.0f, m_bottom + 1.0f, 1.0f);
        outlineRect.DrawOutline(m_left + 1.0f, m_top + 1.0f, m_right - 1.0f, m_bottom - 1.0f, 1.0f);
    }

    aw::gfx::CanvasRect boxRect(list, nullptr);
    boxRect.SetColor(m_boxColor);
    boxRect.DrawOutline(m_left, m_top, m_right, m_bottom, 1.0f);
}

void EspBuilderBase::DrawIcon(
    aw::gfx::Texture* texture,
    int width,
    int height,
    EspPosition pos,
    aw::gfx::Color color) {
    const int idx = static_cast<int>(pos);
    if (!texture || idx < 0 || idx > 4) {
        return;
    }

    float x = 0.0f;
    float y = 0.0f;

    switch (pos) {
        case EspPosition::Top:
            x = aw::RoundFloat((m_right + m_left) * 0.5f, 1.0f) - static_cast<float>(width / 2);
            y = (m_top - 4.0f - static_cast<float>(height)) - (m_textOffsets[0] + m_barOffsets[0]);
            break;
        case EspPosition::Bottom:
            x = aw::RoundFloat((m_right + m_left) * 0.5f, 1.0f) - static_cast<float>(width / 2);
            y = (m_textOffsets[1] + m_barOffsets[1]) + (m_bottom + 4.0f);
            break;
        case EspPosition::Left:
            x = (m_left - 4.0f - static_cast<float>(width)) - m_barOffsets[2];
            y = m_textOffsets[2] + m_top;
            break;
        case EspPosition::Right:
            x = (m_right + 4.0f) + m_barOffsets[3];
            y = m_textOffsets[3] + m_top;
            break;
        case EspPosition::Center:
            x = aw::RoundFloat((m_right + m_left) * 0.5f, 1.0f) - static_cast<float>(width / 2);
            y = (m_textOffsets[4] + m_barOffsets[4]) + aw::RoundFloat((m_bottom + m_top) * 0.5f, 1.0f);
            break;
    }

    aw::gfx::CanvasRect iconRect(GetRenderList(), texture);
    const float texW = static_cast<float>(texture->GetWidth());
    const float texH = static_cast<float>(texture->GetHeight());

    const aw::gfx::Color shadowColor{
        0, 0, 0, static_cast<uint8_t>(static_cast<float>(color.a) * (80.0f / 255.0f))
    };
    iconRect.SetColor(shadowColor);
    for (int dx = -1; dx <= 1; ++dx) {
        for (int dy = -1; dy <= 1; ++dy) {
            const float fdx = static_cast<float>(dx);
            const float fdy = static_cast<float>(dy);
            iconRect.DrawFilled(x + fdx, y + fdy, x + texW + fdx, y + texH + fdy);
        }
    }

    iconRect.SetColor(color);
    iconRect.DrawFilled(x, y, x + texW, y + texH);

    m_textOffsets[idx] += static_cast<float>(height + 4);
    UpdateRegion(x, y, x + static_cast<float>(width), y + static_cast<float>(height) + 4.0f);
}

void EspBuilderBase::DrawText(
    const char* text,
    EspPosition pos,
    aw::gfx::Color color,
    EspFont font) {
    const int idx = static_cast<int>(pos);
    if (idx < 0 || idx > 4) {
        return;
    }

    aw::gfx::Font* selectedFont = nullptr;
    if (font == EspFont::Default || font == EspFont::Alt) {
        selectedFont = m_esp->GetFontMain();
    } else if (font == EspFont::Small) {
        selectedFont = m_esp->GetFontSmall();
    } else {
        return;
    }

    float x = 0.0f;
    float y = 0.0f;
    auto hAlign = aw::gfx::CanvasTextAlign::Top;
    auto vAlign = aw::gfx::CanvasTextAlign::Top;

    switch (pos) {
        case EspPosition::Top:
            hAlign = aw::gfx::CanvasTextAlign::Center;
            vAlign = aw::gfx::CanvasTextAlign::Bottom;
            x = aw::RoundFloat((m_right + m_left) * 0.5f, 1.0f);
            y = (m_top - 3.0f) - (m_textOffsets[0] + m_barOffsets[0]);
            break;
        case EspPosition::Bottom:
            hAlign = aw::gfx::CanvasTextAlign::Center;
            vAlign = aw::gfx::CanvasTextAlign::Top;
            x = aw::RoundFloat((m_right + m_left) * 0.5f, 1.0f);
            y = (m_textOffsets[1] + m_barOffsets[1]) + (m_bottom + 3.0f);
            break;
        case EspPosition::Left:
            hAlign = aw::gfx::CanvasTextAlign::Right;
            vAlign = aw::gfx::CanvasTextAlign::Top;
            x = (m_left - 3.0f) - m_barOffsets[2];
            y = m_textOffsets[2] + m_top;
            break;
        case EspPosition::Right:
            hAlign = aw::gfx::CanvasTextAlign::Left;
            vAlign = aw::gfx::CanvasTextAlign::Top;
            x = (m_right + 2.0f) + m_barOffsets[3];
            y = m_textOffsets[3] + m_top;
            break;
        case EspPosition::Center:
            hAlign = aw::gfx::CanvasTextAlign::Center;
            vAlign = aw::gfx::CanvasTextAlign::Center;
            x = aw::RoundFloat((m_right + m_left) * 0.5f, 1.0f);
            y = (m_textOffsets[4] + m_barOffsets[4]) + aw::RoundFloat((m_bottom + m_top) * 0.5f, 1.0f);
            break;
    }

    aw::gfx::CanvasText textCanvas(GetRenderList(), selectedFont);
    textCanvas.SetText(text);
    textCanvas.SetColor(color);
    textCanvas.DrawAlign(x, y, hAlign, vAlign);

    const int textHeight = textCanvas.GetHeight();
    const int textWidth = textCanvas.GetWidth(0x7FFFFFFF);
    m_textOffsets[idx] += static_cast<float>(textHeight + 3);

    const float rx0 = x - aw::gfx::CanvasText::CalcAlign(hAlign, static_cast<float>(textWidth));
    const float ry0 = y - aw::gfx::CanvasText::CalcAlign(vAlign, static_cast<float>(textHeight));
    UpdateRegion(
        rx0,
        ry0,
        rx0 + static_cast<float>(textWidth),
        ry0 + static_cast<float>(textHeight) + 3.0f);
}

void EspBuilderBase::ResetRegion() {
    m_regionReset = true;
    m_regionX = 0;
    m_regionY = 0;
    m_regionWidth = 0;
    m_regionHeight = 0;
}

void EspBuilderBase::SetBox(float left, float top, float right, float bottom, bool minSize) {
    m_left = std::floor(left);
    m_top = std::floor(top);
    m_right = std::ceil(right);
    m_bottom = std::ceil(bottom);

    if (minSize) {
        if ((m_right - m_left) < 8.0f) {
            const float center = aw::RoundFloat((m_right + m_left) * 0.5f, 1.0f);
            m_left = center - 4.0f;
            m_right = center + 4.0f;
        }
        if ((m_bottom - m_top) < 8.0f) {
            const float center = aw::RoundFloat((m_top + m_bottom) * 0.5f, 1.0f);
            m_top = center - 4.0f;
            m_bottom = center + 4.0f;
        }
    }
}

void EspBuilderBase::UpdateRegion(float left, float top, float right, float bottom) {
    const float width = right - left;
    const float height = bottom - top;

    if (m_regionReset) {
        m_regionReset = false;
        m_regionX = static_cast<int>(left);
        m_regionY = static_cast<int>(top);
        m_regionWidth = static_cast<int>(width);
        m_regionHeight = static_cast<int>(height);
    } else {
        if (static_cast<float>(m_regionX) > left) {
            m_regionX = static_cast<int>(left);
        }
        if (static_cast<float>(m_regionY) > top) {
            m_regionY = static_cast<int>(top);
        }
        if (width > static_cast<float>(m_regionWidth)) {
            m_regionWidth = static_cast<int>(width);
        }
        m_regionHeight = static_cast<int>(static_cast<float>(m_regionHeight) + height);
    }
}

} // namespace aw::cheat
