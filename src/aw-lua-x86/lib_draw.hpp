#pragma once
#include "library.hpp"
#include "../aw-gfx-x86/color.hpp"
#include "../aw-gfx-x86/font.hpp"
#include "../aw-gfx-x86/fontresource.hpp"

namespace aw::gfx {
class RenderContext;
class RenderResources;
}

namespace aw::lua {
class LibDraw : public Library<LibDraw> {
public:
    void Init(Context* owner) override;
    void ResetDrawState();

protected:
    void Color(State& state);
    void Line(State& state);
    void FilledRect(State& state);
    void OutlinedRect(State& state);
    void RoundedRect(State& state);
    void RoundedRectFill(State& state);
    void ShadowRect(State& state);
    void Triangle(State& state);
    void FilledCircle(State& state);
    void OutlinedCircle(State& state);
    void GetScreenSize(State& state);
    void GetTextSize(State& state);
    void Text(State& state);
    void TextShadow(State& state);
    void CreateFont(State& state);
    void SetFont(State& state);
    void CreateTexture(State& state);
    void UpdateTexture(State& state);
    void SetTexture(State& state);
    void AddFontResource(State& state);
    void SetScissorRect(State& state);
    void RoundedRectShared(State& state, bool filled);

private:
    void DrawCircle(State& state, bool filled);
    void DrawText(State& state, bool shadow);
    gfx::Color color{0, 0, 0, 0};
    gfx::ResourceRef<gfx::Texture> texture;
    gfx::ResourceRef<gfx::Font> font;
    gfx::ResourceRef<gfx::Font> defaultFont;
    gfx::RenderContext* render = nullptr;
    gfx::RenderResources* resources = nullptr;
    std::vector<gfx::ResourceRef<gfx::FontResource>> fontResources;
};
} // namespace aw::lua
