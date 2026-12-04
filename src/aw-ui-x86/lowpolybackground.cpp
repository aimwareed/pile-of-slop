#include "window_components.hpp"
#include "objectupdate.hpp"
#include "../aw-core-x86/angletype.hpp"
#include "../aw-core-x86/vector2.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"

#include <algorithm>
#include <cmath>

namespace aw::ui::component {

void LowPolyBackground::Update(ObjectUpdate& update, Rect& bounds, const gfx::Color& first, const gfx::Color& second) {
    int side = update.CalcDpi(128);
    if (bounds.w / side > 32) side = bounds.w / 32;
    if (bounds.h / side > 32) side = bounds.h / 32;
    const float cell = static_cast<float>(side);
    auto jitter = [&](float interval) { return random.Float(-0.25f * interval, 0.25f * interval); };
    if (bounds.w != width || bounds.h != height) {
        width = bounds.w;
        height = bounds.h;
        columns = static_cast<int>(std::ceil((1.0f / cell) * width)) + 2;
        rows = static_cast<int>(std::ceil((1.0f / cell) * height)) + 2;
        points.resize(columns * rows);
        cellWidth = cell / width;
        cellHeight = cell / height;
        random.SetSeed(0);
        for (auto& p : points) {
            p = {};
            p.x = jitter(cellWidth);
            p.y = jitter(cellHeight);
        }
    }
    for (auto& p : points) {
        const float step = std::fmin(p.duration - p.elapsed, update.deltaSeconds);
        p.x += step * p.velocityX;
        p.y += step * p.velocityY;
        if (step > 0) {
            p.elapsed += update.deltaSeconds;
        } else {
            p.duration = random.Float(8.0f, 16.0f);
            p.elapsed = 0;
            const float rate = 1.0f / p.duration;
            p.velocityX = (jitter(cellWidth) - p.x) * rate;
            p.velocityY = (jitter(cellHeight) - p.y) * rate;
        }
    }

    auto& list = update.render->GetRenderList();
    list.BindTexture(nullptr);
    gfx::AutoScissorScope clip(update.render, gfx::Scissor(bounds), false);
    const unsigned count = 6 * (columns - 1) * (rows - 1);
    void* buffer = nullptr;
    list.DrawDynamicVertexPtr(gfx::PrimitiveType::Triangles, gfx::kVertex2DFormat, buffer, count, sizeof(gfx::Vertex2D));
    auto* vertices = static_cast<gfx::Vertex2D*>(buffer);
    const float originX = bounds.x - cell * 0.5f;
    const float originY = bounds.y - cell * 0.5f;
    auto position = [&](int col, int row) {
        const auto& p = points[row * columns + col];
        return Vector2{(col * cellWidth + p.x) * width + originX, (row * cellHeight + p.y) * height + originY};
    };
    const auto a = first.ToColorF();
    const auto b = second.ToColorF();
    auto shade = [&](Vector2 point, Vector2 middle) {
        float angle = std::atan2(point.y - middle.y, point.x - middle.x);
        float t = 1.0f - std::fabs(aw::RadiansDiff(2.3561945f, angle)) * 0.31830987f;
        return gfx::InterpolateColor(a, b, t).ToColor();
    };
    auto* out = vertices;
    auto emit = [&](const Vector2& pos, gfx::Color color) { *out++ = {pos.x, pos.y, 0, 0, color}; };
    for (int row = 0; row + 1 < rows; ++row) {
        for (int col = 0; col + 1 < columns; ++col) {
            const auto tl = position(col, row);
            const auto tr = position(col + 1, row);
            const auto bl = position(col, row + 1);
            const auto br = position(col + 1, row + 1);
            Vector2 middle{(tr.x + bl.x) * 0.5f, (tr.y + bl.y) * 0.5f};
            const auto upper = shade(tl, middle);
            const auto lower = shade(br, middle);
            emit(tl, upper);
            emit(tr, upper);
            emit(bl, upper);
            emit(tr, lower);
            emit(br, lower);
            emit(bl, lower);
        }
    }
    const auto& mod = list.ColorModulation();
    if (mod.r != 1 || mod.g != 1 || mod.b != 1 || mod.a != 1) {
        for (unsigned i = 0; i < count; ++i) list.ColorModulate(vertices[i].color);
    }
    if (!list.HasIdentityTransform2D()) {
        for (unsigned i = 0; i < count; ++i) {
            auto& v = vertices[i];
            const auto pos = Vector2(v.x, v.y).Transform(list.GetTransform2D());
            v.x = pos.x;
            v.y = pos.y;
        }
    }
}

} // namespace aw::ui::component
