#pragma once

#include "common.hpp"
#include "../aw-core-x86/vector2.hpp"

namespace aw::gfx {

class VertexUtils {
public:
    static void GenerateLine(Vertex2D* outVerts, Vector2 p0, Vector2 p1, Color color);
    static void GenerateRect(Vertex2D* outVerts, Vector2 p0, Vector2 p1, Color color, Vector2 uv0, Vector2 uv1);
    static void GenerateRectRotated(Vertex2D* outVerts, Vector2 p0, Vector2 p1, float angleRadians, Color color, Vector2 uv0, Vector2 uv1);
};

} // namespace aw::gfx
