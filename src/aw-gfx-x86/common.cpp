#include "common.hpp"
#include "rendercontext.hpp"
#include "../aw-ui-x86/coord.hpp"

#include <algorithm>

namespace aw::gfx {
namespace {
void clipAxis(int& start, int& length, int parentStart, int parentLength) {
    using aw::ui::detail::addPixels;
    using aw::ui::detail::subtractPixels;
    if (start < parentStart) {
        length = addPixels(length, subtractPixels(start, parentStart));
        start = parentStart;
    }
    const int parentEnd = addPixels(parentStart, parentLength);
    start = std::min(start, parentEnd);
    length = std::min(length, subtractPixels(parentEnd, start));
}
} // namespace

Scissor::Scissor(aw::ui::Rect& rect)
    : x(rect.x), y(rect.y), w(rect.w), h(rect.h) {}

Scissor::Scissor(int x_, int y_, int w_, int h_)
    : x(x_), y(y_), w(w_), h(h_) {}

bool Scissor::operator==(const Scissor& other) const {
    return x == other.x && y == other.y && w == other.w && h == other.h;
}

AutoScissorScope::AutoScissorScope(RenderContext* ctx, Scissor scissor, bool clipToParent)
    : m_ctx(ctx), m_prevScissor(ctx->GetRenderList().GetScissor()) {
    if (clipToParent) {
        clipAxis(scissor.x, scissor.w, m_prevScissor.x, m_prevScissor.w);
        clipAxis(scissor.y, scissor.h, m_prevScissor.y, m_prevScissor.h);
    }

    m_ctx->GetRenderList().SetScissor(scissor);
}

AutoScissorScope::~AutoScissorScope() {
    m_ctx->GetRenderList().SetScissor(m_prevScissor);
}

} // namespace aw::gfx
