#include "vertexutils.hpp"

namespace aw::gfx {

void VertexUtils::GenerateLine(Vertex2D* outVerts, Vector2 p0, Vector2 p1, Color color) {
    outVerts[0] = {p0.x, p0.y, 0.0f, 0.0f, color};
    outVerts[1] = {p1.x, p1.y, 0.0f, 0.0f, color};
}

void VertexUtils::GenerateRect(Vertex2D* outVerts, Vector2 p0, Vector2 p1, Color color, Vector2 uv0, Vector2 uv1) {
    outVerts[0] = {p0.x, p0.y, uv0.x, uv0.y, color};
    outVerts[1] = {p1.x, p0.y, uv1.x, uv0.y, color};
    outVerts[2] = {p1.x, p1.y, uv1.x, uv1.y, color};
    outVerts[3] = {p0.x, p0.y, uv0.x, uv0.y, color};
    outVerts[4] = {p1.x, p1.y, uv1.x, uv1.y, color};
    outVerts[5] = {p0.x, p1.y, uv0.x, uv1.y, color};
}

void VertexUtils::GenerateRectRotated(
    Vertex2D* outVerts,
    Vector2 p0,
    Vector2 p1,
    float angleRadians,
    Color color,
    Vector2 uv0,
    Vector2 uv1) {
    const Vector2 center((p1.x + p0.x) * 0.5f, (p1.y + p0.y) * 0.5f);
    const Vector2 localMin(p0.x - center.x, p0.y - center.y);
    const Vector2 localMax(p1.x - center.x, p1.y - center.y);

    GenerateRect(outVerts, localMin, localMax, color, uv0, uv1);

    const Matrix2x3 rot(center, angleRadians);
    for (int i = 0; i < 6; ++i) {
        const Vector2 transformed = Vector2(outVerts[i].x, outVerts[i].y).Transform(rot);
        outVerts[i].x = transformed.x;
        outVerts[i].y = transformed.y;
    }
}

} // namespace aw::gfx
