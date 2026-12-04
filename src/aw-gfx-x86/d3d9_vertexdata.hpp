#pragma once

#include "common.hpp"

#include <cstdint>

namespace aw::gfx {

struct D3D9Vertex2D {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float rhw = 1.0f;
    uint32_t color = 0;
    float u = 0.0f;
    float v = 0.0f;

    void Translate(const Vertex2D* src);
};
static_assert(sizeof(D3D9Vertex2D) == 28, "D3D9Vertex2D size mismatch");

struct D3D9Vertex3D {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    uint32_t color = 0;
    float u = 0.0f;
    float v = 0.0f;

    void Translate(const Vertex3D* src);
};
static_assert(sizeof(D3D9Vertex3D) == 24, "D3D9Vertex3D size mismatch");

} // namespace aw::gfx
