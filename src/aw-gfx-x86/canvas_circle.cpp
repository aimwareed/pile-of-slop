#include "canvas_circle.hpp"
#include "renderlist.hpp"
#include "../aw-core-x86/vector3.hpp"

#include <algorithm>
#include <cmath>

namespace aw::gfx {

namespace {
constexpr float kTwoPi = 6.28318548f;
constexpr float kPi = 3.1415927f;

int ComputeCircleSegments(float radius, float quality) {
    return std::clamp(static_cast<int>(radius * kPi * quality), 12, 128);
}
} // namespace

CanvasCircle::CanvasCircle(RenderList* list) : CanvasBase(list) {}

void CanvasCircle::Draw3D(
    const aw::Vector3& origin,
    const aw::Vector3& normal,
    float radius,
    bool filled,
    float quality) {
    const int segments = ComputeCircleSegments(radius, quality);
    const unsigned int vertsPerSeg = filled ? 3u : 2u;

    m_list->BindTexture(nullptr);
    void* rawVerts = nullptr;
    m_list->DrawDynamicVertexPtr(
        filled ? PrimitiveType::Triangles : PrimitiveType::Lines,
        kVertex3DFormat,
        rawVerts,
        static_cast<unsigned int>(segments) * vertsPerSeg,
        sizeof(Vertex3D));
    auto* verts = static_cast<Vertex3D*>(rawVerts);

    Vector3 right{};
    Vector3 up{};
    normal.Vectors(right, up);
    right.x *= radius;
    right.y *= radius;
    right.z *= radius;
    up.x *= radius;
    up.y *= radius;
    up.z *= radius;

    const float step = kTwoPi / static_cast<float>(segments);
    for (int i = 0; i < segments; ++i) {
        const float a0 = step * static_cast<float>(i);
        const float a1 = step * static_cast<float>(i + 1);
        const float s0 = std::sin(a0);
        const float c0 = std::cos(a0);
        const float s1 = std::sin(a1);
        const float c1 = std::cos(a1);

        const Vertex3D p0{
            origin.x + right.x * s0 + up.x * c0,
            origin.y + right.y * s0 + up.y * c0,
            origin.z + right.z * s0 + up.z * c0,
            0.0f,
            0.0f,
            m_color
        };
        const Vertex3D p1{
            origin.x + right.x * s1 + up.x * c1,
            origin.y + right.y * s1 + up.y * c1,
            origin.z + right.z * s1 + up.z * c1,
            0.0f,
            0.0f,
            m_color
        };

        if (filled) {
            *verts++ = p0;
            *verts++ = {origin.x, origin.y, origin.z, 0.0f, 0.0f, m_color};
            *verts++ = p1;
        } else {
            *verts++ = p0;
            *verts++ = p1;
        }
    }
}

void CanvasCircle::Draw(float cx, float cy, float radius, bool filled, float quality) {
    const int segments = ComputeCircleSegments(radius, quality);
    const unsigned int vertsPerSeg = filled ? 3u : 2u;
    const unsigned int vertCount = static_cast<unsigned int>(segments) * vertsPerSeg;

    m_list->BindTexture(nullptr);
    void* rawVerts = nullptr;
    m_list->DrawDynamicVertexPtr(
        filled ? PrimitiveType::Triangles : PrimitiveType::Lines,
        kVertex2DFormat,
        rawVerts,
        vertCount,
        sizeof(Vertex2D));
    auto* verts = static_cast<Vertex2D*>(rawVerts);
    auto* write = verts;

    const float step = kTwoPi / static_cast<float>(segments);
    for (int i = 0; i < segments; ++i) {
        const float a0 = step * static_cast<float>(i);
        const float a1 = step * static_cast<float>(i + 1);

        const Vertex2D p0{cx + std::cos(a0) * radius, cy + std::sin(a0) * radius, 0.0f, 0.0f, m_color};
        const Vertex2D p1{cx + std::cos(a1) * radius, cy + std::sin(a1) * radius, 0.0f, 0.0f, m_color};

        if (filled) {
            *write++ = p0;
            *write++ = {cx, cy, 0.0f, 0.0f, m_color};
            *write++ = p1;
        } else {
            *write++ = p0;
            *write++ = p1;
        }
    }

    PostProcessVertex(verts, vertCount);
}

void CanvasCircle::DrawFade3D(
    const aw::Vector3& origin,
    const aw::Vector3& normal,
    float radius,
    Color innerColor,
    Color outerColor,
    float quality) {
    const int segments = ComputeCircleSegments(radius, quality);

    m_list->BindTexture(nullptr);
    void* rawVerts = nullptr;
    m_list->DrawDynamicVertexPtr(
        PrimitiveType::Triangles,
        kVertex3DFormat,
        rawVerts,
        static_cast<unsigned int>(segments) * 3u,
        sizeof(Vertex3D));
    auto* verts = static_cast<Vertex3D*>(rawVerts);

    Vector3 right{};
    Vector3 up{};
    normal.Vectors(right, up);
    right.x *= radius;
    right.y *= radius;
    right.z *= radius;
    up.x *= radius;
    up.y *= radius;
    up.z *= radius;

    const float step = kTwoPi / static_cast<float>(segments);
    for (int i = 0; i < segments; ++i) {
        const float a0 = step * static_cast<float>(i);
        const float a1 = step * static_cast<float>(i + 1);
        const float s0 = std::sin(a0);
        const float c0 = std::cos(a0);
        const float s1 = std::sin(a1);
        const float c1 = std::cos(a1);

        *verts++ = {
            origin.x + right.x * s0 + up.x * c0,
            origin.y + right.y * s0 + up.y * c0,
            origin.z + right.z * s0 + up.z * c0,
            0.0f,
            0.0f,
            outerColor
        };
        *verts++ = {origin.x, origin.y, origin.z, 0.0f, 0.0f, innerColor};
        *verts++ = {
            origin.x + right.x * s1 + up.x * c1,
            origin.y + right.y * s1 + up.y * c1,
            origin.z + right.z * s1 + up.z * c1,
            0.0f,
            0.0f,
            outerColor
        };
    }
}

void CanvasCircle::DrawFade(float cx, float cy, float radius, Color innerColor, Color outerColor, float quality) {
    const int segments = ComputeCircleSegments(radius, quality);

    m_list->BindTexture(nullptr);
    void* rawVerts = nullptr;
    m_list->DrawDynamicVertexPtr(
        PrimitiveType::Triangles,
        kVertex2DFormat,
        rawVerts,
        static_cast<unsigned int>(segments) * 3u,
        sizeof(Vertex2D));
    auto* verts = static_cast<Vertex2D*>(rawVerts);

    const float step = kTwoPi / static_cast<float>(segments);
    for (int i = 0; i < segments; ++i) {
        const float a0 = step * static_cast<float>(i);
        const float a1 = step * static_cast<float>(i + 1);

        *verts++ = {cx + std::cos(a0) * radius, cy + std::sin(a0) * radius, 0.0f, 0.0f, outerColor};
        *verts++ = {cx, cy, 0.0f, 0.0f, innerColor};
        *verts++ = {cx + std::cos(a1) * radius, cy + std::sin(a1) * radius, 0.0f, 0.0f, outerColor};
    }
}

} // namespace aw::gfx
