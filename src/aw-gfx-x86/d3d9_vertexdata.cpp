#include "d3d9_vertexdata.hpp"

namespace aw::gfx {

namespace {
inline uint32_t ToD3DColor(const Color& c) {
    return (static_cast<uint32_t>(c.a) << 24) |
           (static_cast<uint32_t>(c.r) << 16) |
           (static_cast<uint32_t>(c.g) << 8) |
           static_cast<uint32_t>(c.b);
}
} // namespace

void D3D9Vertex2D::Translate(const Vertex2D* src) {
    x = src->x - 0.5f;
    y = src->y - 0.5f;
    z = 0.0f;
    rhw = 1.0f;
    color = ToD3DColor(src->color);
    u = src->u;
    v = src->v;
}

void D3D9Vertex3D::Translate(const Vertex3D* src) {
    x = src->x;
    y = src->y;
    z = src->z;
    color = ToD3DColor(src->color);
    u = src->u;
    v = src->v;
}

} // namespace aw::gfx
