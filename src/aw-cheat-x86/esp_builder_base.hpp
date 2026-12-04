#pragma once

#include "../aw-gfx-x86/color.hpp"
#include <array>

#ifdef DrawText
#undef DrawText
#endif

namespace aw::gfx {
class RenderContext;
class RenderList;
class Texture;
} // namespace aw::gfx

namespace aw::cheat {

class EspBase;

enum class EspPosition : int {
    Top = 0,
    Bottom = 1,
    Left = 2,
    Right = 3,
    Center = 4,
};

enum class EspFont : int {
    Default = 0,
    Alt = 1,
    Small = 2,
};

class EspBuilderBase {
public:
    EspBuilderBase(EspBase* esp, aw::gfx::RenderContext* context, double extra = 0.0);

    void DrawBar(float progress, int displayValue, EspPosition pos, aw::gfx::Color c1, aw::gfx::Color c2);
    void DrawBox(bool outline);
    void DrawIcon(aw::gfx::Texture* texture, int width, int height, EspPosition pos, aw::gfx::Color color);
    void DrawText(const char* text, EspPosition pos, aw::gfx::Color color, EspFont font = EspFont::Default);
    void ResetRegion();
    void SetBox(float left, float top, float right, float bottom, bool minSize = true);
    void UpdateRegion(float left, float top, float right, float bottom);

    std::array<float, 4> GetBox() const { return {m_left, m_top, m_right, m_bottom}; }
    void SetBoxColor(aw::gfx::Color color) { m_boxColor = color; }
    int GetRegionX() const { return m_regionX; }
    int GetRegionY() const { return m_regionY; }
    int GetRegionWidth() const { return m_regionWidth; }
    int GetRegionHeight() const { return m_regionHeight; }
    gfx::RenderContext* GetContext() const { return m_ctx; }
    EspBase* GetEsp() const { return m_esp; }
    double GetExtra() const { return m_extra; }

private:
    aw::gfx::RenderList* GetRenderList() const;

    bool m_regionReset = true;                        // +0x00
    int m_regionX = 0;                                // +0x04
    int m_regionY = 0;                                // +0x08
    int m_regionWidth = 0;                            // +0x0C
    int m_regionHeight = 0;                           // +0x10
    EspBase* m_esp = nullptr;                         // +0x14
    aw::gfx::RenderContext* m_ctx = nullptr;          // +0x18
    float m_left = 0.0f;                              // +0x1C
    float m_top = 0.0f;                               // +0x20
    float m_right = 0.0f;                             // +0x24
    float m_bottom = 0.0f;                            // +0x28
    aw::gfx::Color m_boxColor{255, 255, 255, 255};    // +0x2C
    float m_barOffsets[5]{};                          // +0x30..+0x40
    float m_textOffsets[5]{};                         // +0x44..+0x54
    double m_extra = 0.0;                             // +0x58
};

static_assert(sizeof(EspBuilderBase) == 96, "EspBuilderBase layout mismatch");

} // namespace aw::cheat
