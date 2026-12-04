#include "lib_draw.hpp"
#include "cls_font.hpp"
#include "cls_texture.hpp"
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-gfx-x86/canvas_boxshadow.hpp"
#include "../aw-gfx-x86/canvas_circle.hpp"
#include "../aw-gfx-x86/canvas_line.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/canvas_triangle.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-gfx-x86/renderresources.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include <algorithm>
#include <climits>
#include <lua.hpp>

namespace aw::lua {
void LibDraw::Init(Context* owner) {
    LibraryBase::Init(owner);
    auto* system = GetModuleMgr()->FindModule<gfx::RenderSystem>();
    render = system->GetContext();
    resources = system->GetResources();
    gfx::FontStyle style{14, 400, false, true, false, false};
    defaultFont = resources->CreateFont("Verdana", style);
    BeginTable("draw");
    AddCFunction("Color", BindThunk<&LibDraw::Color>);
    AddCFunction("Line", BindThunk<&LibDraw::Line>);
    AddCFunction("FilledRect", BindThunk<&LibDraw::FilledRect>);
    AddCFunction("OutlinedRect", BindThunk<&LibDraw::OutlinedRect>);
    AddCFunction("RoundedRect", BindThunk<&LibDraw::RoundedRect>);
    AddCFunction("RoundedRectFill", BindThunk<&LibDraw::RoundedRectFill>);
    AddCFunction("ShadowRect", BindThunk<&LibDraw::ShadowRect>);
    AddCFunction("Triangle", BindThunk<&LibDraw::Triangle>);
    AddCFunction("FilledCircle", BindThunk<&LibDraw::FilledCircle>);
    AddCFunction("OutlinedCircle", BindThunk<&LibDraw::OutlinedCircle>);
    AddCFunction("GetScreenSize", BindThunk<&LibDraw::GetScreenSize>);
    AddCFunction("GetTextSize", BindThunk<&LibDraw::GetTextSize>);
    AddCFunction("Text", BindThunk<&LibDraw::Text>);
    AddCFunction("TextShadow", BindThunk<&LibDraw::TextShadow>);
    AddCFunction("CreateFont", BindThunk<&LibDraw::CreateFont>);
    AddCFunction("SetFont", BindThunk<&LibDraw::SetFont>);
    AddCFunction("CreateTexture", BindThunk<&LibDraw::CreateTexture>);
    AddCFunction("UpdateTexture", BindThunk<&LibDraw::UpdateTexture>);
    AddCFunction("SetTexture", BindThunk<&LibDraw::SetTexture>);
    AddCFunction("AddFontResource", BindThunk<&LibDraw::AddFontResource>);
    AddCFunction("SetScissorRect", BindThunk<&LibDraw::SetScissorRect>);
    EndTable();
}

void LibDraw::ResetDrawState() {
    color = {255, 255, 255, 255};
    texture.Reset();
    font = defaultFont;
}

void LibDraw::Color(State& state) {
    if (!render->IsDrawing() || state.GetArgCount() < 3) return;
    color.r = static_cast<uint8_t>(state.GetInteger(1));
    color.g = static_cast<uint8_t>(state.GetInteger(2));
    color.b = static_cast<uint8_t>(state.GetInteger(3));
    color.a = state.GetArgCount() >= 4 ? static_cast<uint8_t>(state.GetInteger(4)) : 255;
}

void LibDraw::Line(State& state) {
    if (!render->IsDrawing() || state.GetArgCount() != 4) return;
    gfx::CanvasLine canvas(&render->GetRenderList());
    canvas.SetColor(color);
    canvas.Draw(state.GetNumber(1), state.GetNumber(2), state.GetNumber(3), state.GetNumber(4));
}

void LibDraw::FilledRect(State& state) {
    if (!render->IsDrawing() || state.GetArgCount() != 4) return;
    gfx::CanvasRect canvas(&render->GetRenderList(), texture.Get());
    canvas.SetColor(color);
    canvas.DrawFilled(state.GetNumber(1), state.GetNumber(2), state.GetNumber(3), state.GetNumber(4));
}

void LibDraw::OutlinedRect(State& state) {
    if (!render->IsDrawing() || state.GetArgCount() != 4) return;
    gfx::CanvasRect canvas(&render->GetRenderList(), nullptr);
    canvas.SetColor(color);
    canvas.DrawOutline(state.GetNumber(1), state.GetNumber(2), state.GetNumber(3), state.GetNumber(4), 1.0f);
}

void LibDraw::RoundedRect(State& state) { RoundedRectShared(state, false); }
void LibDraw::RoundedRectFill(State& state) { RoundedRectShared(state, true); }

void LibDraw::RoundedRectShared(State& state, bool filled) {
    if (!render->IsDrawing() || state.GetArgCount() < 4) return;
    gfx::CanvasRoundRect canvas(&render->GetRenderList());
    canvas.SetColor(color);
    if (state.GetArgCount() >= 9) {
        canvas.SetRoundCorners(state.GetBoolean(6), state.GetBoolean(7), state.GetBoolean(8), state.GetBoolean(9));
    }
    canvas.SetRoundFactor(state.GetArgCount() >= 5 ? static_cast<float>(state.GetNumber(5)) : 4.0f);
    canvas.Draw(state.GetNumber(1), state.GetNumber(2), state.GetNumber(3), state.GetNumber(4), filled);
}

void LibDraw::ShadowRect(State& state) {
    if (!render->IsDrawing() || state.GetArgCount() < 4) return;
    gfx::CanvasBoxShadow canvas(&render->GetRenderList());
    canvas.SetColor(color);
    canvas.SetRadius(state.GetArgCount() >= 5 ? static_cast<float>(state.GetNumber(5)) : 8.0f);
    canvas.DrawOutline(state.GetNumber(1), state.GetNumber(2), state.GetNumber(3), state.GetNumber(4));
}

void LibDraw::Triangle(State& state) {
    if (!render->IsDrawing() || state.GetArgCount() != 6) return;
    gfx::CanvasTriangle canvas(&render->GetRenderList());
    canvas.SetColor(color);
    canvas.Draw(state.GetNumber(1), state.GetNumber(2), state.GetNumber(3),
                state.GetNumber(4), state.GetNumber(5), state.GetNumber(6), true);
}

void LibDraw::FilledCircle(State& state) { DrawCircle(state, true); }
void LibDraw::OutlinedCircle(State& state) { DrawCircle(state, false); }
void LibDraw::DrawCircle(State& state, bool filled) {
    if (!render->IsDrawing() || state.GetArgCount() != 3) return;
    gfx::CanvasCircle canvas(&render->GetRenderList());
    canvas.SetColor(color);
    canvas.Draw(state.GetNumber(1), state.GetNumber(2), state.GetNumber(3), filled, 4.0f);
}

void LibDraw::SetScissorRect(State& state) {
    if (state.GetArgCount() < 4) return;
    render->GetRenderList().SetScissor({state.GetInteger(1), state.GetInteger(2), state.GetInteger(3), state.GetInteger(4)});
}

void LibDraw::GetScreenSize(State& state) {
    if (!render->IsDrawing()) return;
    state.PushInteger(render->GetScreenWidth());
    state.PushInteger(render->GetScreenHeight());
}

void LibDraw::GetTextSize(State& state) {
    if (!render->IsDrawing() || state.GetArgCount() < 1) return;
    const auto text = state.GetString(1);
    if (!font) return;
    gfx::CanvasText canvas(&render->GetRenderList(), font.Get());
    canvas.SetText(text.data());
    state.PushInteger(canvas.GetWidth(INT_MAX));
    state.PushInteger(canvas.GetHeight());
}

void LibDraw::Text(State& state) { DrawText(state, false); }
void LibDraw::TextShadow(State& state) { DrawText(state, true); }
void LibDraw::DrawText(State& state, bool shadow) {
    if (!render->IsDrawing() || state.GetArgCount() < 3) return;
    const float x = static_cast<float>(state.GetNumber(1));
    const float y = static_cast<float>(state.GetNumber(2));
    const auto text = state.GetString(3);
    if (!font) return;
    gfx::CanvasText canvas(&render->GetRenderList(), font.Get());
    canvas.SetText(text.data());
    if (shadow) {
        canvas.SetColor({0, 0, 0, static_cast<uint8_t>(color.a * 0.58823532f)});
        canvas.Draw(x + 1.0f, y + 1.0f, INT_MAX);
    }
    canvas.SetColor(color);
    canvas.Draw(x, y, INT_MAX);
}

void LibDraw::CreateFont(State& state) {
    const int count = state.GetArgCount();
    if (count < 2) return;
    const auto face = state.GetString(1);
    gfx::FontStyle style;
    style.height = std::clamp(state.GetInteger(2), 4, 256);
    style.weight = count >= 3 ? state.GetInteger(3) : 400;
    style.outlined = count >= 4 && state.GetBoolean(4);
    style.antiAliased = count < 5 || state.GetBoolean(5);
    style.shadow = true;
    auto created = resources->CreateFont(face.data(), style);
    if (created) ClsFont::Push(state, created.Release());
}

void LibDraw::SetFont(State& state) {
    if (state.GetArgCount() < 1) return;
    if (auto* selected = ClsFont::GetInstance()->Get(state.L(), state.GetRetCount() + 1)) font.Reset(selected);
}

void LibDraw::AddFontResource(State& state) {
    if (state.GetArgCount() != 1) return;
    const auto bytes = state.GetString(1);
    const auto name = std::string(state.GetScriptName()) + "-font-" + std::to_string(fontResources.size());
    fontResources.push_back(resources->LoadFontResource(name.c_str(), bytes.data(), bytes.size()));
}

void LibDraw::CreateTexture(State& state) {
    if (state.GetArgCount() < 3) return;
    const auto pixels = state.GetString(1);
    const int width = state.GetInteger(2);
    const int height = state.GetInteger(3);
    if (width <= 0 || height <= 0 || pixels.size() != 4ull * width * height) return;
    auto created = resources->CreateTexture(width, height, 1);
    if (created) {
        created->QueueUpdate(reinterpret_cast<const unsigned char*>(pixels.data()));
        ClsTexture::Push(state, created.Release());
    }
}

void LibDraw::UpdateTexture(State& state) {
    if (state.GetArgCount() < 2) return;
    auto* target = ClsTexture::GetInstance()->Get(state.L(), state.GetRetCount() + 1);
    if (!target) return;
    const auto pixels = state.GetString(2);
    if (pixels.size() == 4ull * target->GetWidth() * target->GetHeight()) {
        target->QueueUpdate(reinterpret_cast<const unsigned char*>(pixels.data()));
    }
}

void LibDraw::SetTexture(State& state) {
    if (state.GetArgCount() < 1) return;
    if (state.GetType(1) == LUA_TNIL) texture.Reset();
    else if (auto* selected = ClsTexture::GetInstance()->Get(state.L(), state.GetRetCount() + 1)) texture.Reset(selected);
}
} // namespace aw::lua
