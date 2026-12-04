#include "esp_overlay.hpp"
#include "capsule.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../csgo-sdk-x86/bonesetup.hpp"
#include <algorithm>

namespace aw::csgo::mod::impl {
namespace {
Vector3 add(const Vector3& a, const Vector3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vector3 subtract(const Vector3& a, const Vector3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vector3 scale(const Vector3& v, float f) { return {v.x * f, v.y * f, v.z * f}; }
Vector3 sumQuad(const Vector3* v) { return add(add(v[0], v[1]), add(v[2], v[3])); }

gfx::Color groupColor(int group, gfx::Color color, int mode) {
    if (mode == 1) {
        switch (group) {
        case 1: return {245, 50, 12, color.a};
        case 3: return {240, 132, 3, color.a};
        case 6: case 7: return {24, 237, 88, color.a};
        default: return {80, 220, 27, color.a};
        }
    }
    unsigned char intensity;
    switch (group) {
    case 1: intensity = 245; break;
    case 3: intensity = 220; break;
    case 6: case 7: intensity = 180; break;
    default: intensity = 200; break;
    }
    const auto inverse = static_cast<unsigned char>(255 - intensity);
    const auto half = static_cast<unsigned char>(inverse / 2);
    switch (mode) {
    case 2: return {intensity, inverse, half, color.a};
    case 3: return {half, intensity, half, color.a};
    case 4: return {half, inverse, intensity, color.a};
    default: return color;
    }
}
}

void EspOverlay::DrawFilledFace(std::vector<DrawHitboxFace>& faces, gfx::Color color, Vector3* vertices, Vector3* normals) {
    if (normals && sumQuad(normals).Dot(subtract(scale(sumQuad(vertices), 0.25f), viewPosition)) > 0) return;
    DrawHitboxFace face;
    const auto light = EulerAngles{45, -45, 0}.Forward();
    for (int i = 0; i < 4; ++i) {
        face.vertices[i] = vertices[i];
        face.colors[i] = color;
        if (normals) {
            float factor = 0.25f - normals[i].Dot(light) * 0.75f;
            if (factor < 0.5f) factor = factor * 0.5f + 0.25f;
            face.colors[i].r = static_cast<unsigned char>(color.r * factor);
            face.colors[i].g = static_cast<unsigned char>(color.g * factor);
            face.colors[i].b = static_cast<unsigned char>(color.b * factor);
        }
    }
    faces.push_back(face);
}

void EspOverlay::DrawFilledCube(std::vector<DrawHitboxFace>& faces, const Matrix3x4& transform,
                                const Vector3& mins, const Vector3& maxs, gfx::Color color, bool shaded) {
    const Vector3 directions[] = {{0, 0, -1}, {0, 0, 1}, {0, -1, 0}, {1, 0, 0}, {0, 1, 0}, {-1, 0, 0}};
    constexpr int indices[][4] = {{0, 1, 2, 3}, {4, 5, 6, 7}, {0, 1, 5, 4},
                                  {1, 2, 6, 5}, {2, 3, 7, 6}, {3, 0, 4, 7}};
    Vector3 corners[8];
    CalcAABBCorners(mins, maxs, corners);
    for (auto& corner : corners) corner = corner.Transform(transform);
    for (int face = 0; face < 6; ++face) {
        const auto normal = subtract(directions[face].Transform(transform), transform.Position());
        Vector3 vertices[4], normals[4];
        for (int j = 0; j < 4; ++j) {
            vertices[j] = corners[indices[face][j]];
            normals[j] = normal;
        }
        DrawFilledFace(faces, color, vertices, shaded ? normals : nullptr);
    }
}

void EspOverlay::DrawFilledCapsule(std::vector<DrawHitboxFace>& faces, const Vector3& start, const Vector3& end,
                                   float radius, gfx::Color color, bool shaded) {
    auto axis = subtract(end, start).Normalized();
    Vector3 right, up;
    axis.Vectors(right, up);
    axis = scale(axis, radius);
    up = scale(up, radius);
    right = scale(right, radius);
    const auto center = scale(add(start, end), 0.5f);
    const bool endIsFarther = axis.Dot(subtract(center, viewPosition)) > 0;
    Vector3 ring[12];
    for (int i = 0; i < 12; ++i) ring[i] = add(scale(up, g_capsuleCosTable[i]), scale(right, g_capsuleSinTable[i]));
    for (int band = 0; band < 7; ++band) {
        for (int i = 0; i < 12; ++i) {
            const auto& a = ring[i];
            const auto& b = ring[(i + 1) % 12];
            Vector3 vertices[4], normals[4];
            if (band == 3) {
                vertices[0] = add(start, a);
                vertices[1] = add(start, b);
                vertices[2] = add(end, b);
                vertices[3] = add(end, a);
                normals[0] = normals[3] = a.Normalized();
                normals[1] = normals[2] = b.Normalized();
            } else {
                const int lat = band < 3 ? band : band - 4;
                const bool atEnd = (band > 3) == endIsFarther;
                const auto& cap = atEnd ? end : start;
                auto offset = [&](const Vector3& radial, int angle) {
                    return add(scale(radial, g_capsuleCosTable[angle]), scale(axis, atEnd ? g_capsuleSinTable[angle] : -g_capsuleSinTable[angle]));
                };
                normals[0] = offset(a, lat);
                normals[1] = offset(b, lat);
                normals[2] = offset(b, lat + 1);
                normals[3] = offset(a, lat + 1);
                for (int j = 0; j < 4; ++j) {
                    vertices[j] = add(cap, normals[j]);
                    normals[j] = normals[j].Normalized();
                }
            }
            DrawFilledFace(faces, color, vertices, shaded ? normals : nullptr);
        }
    }
}

void EspOverlay::DrawMatrixHitboxSet(gfx::RenderContext* context, sdk::StudioHitboxSet* set,
                                     Matrix3x4* bones, gfx::Color color, int mode) {
    std::vector<DrawHitboxFace> faces;
    faces.reserve(16384);
    const auto* boxes = reinterpret_cast<const sdk::StudioHitbox*>(reinterpret_cast<const char*>(set) + set->hitboxOffset);
    for (int i = 0; i < set->count; ++i) {
        const auto& box = boxes[i];
        auto transform = bones[box.bone];
        if (box.rotation.pitch || box.rotation.yaw || box.rotation.roll)
            transform = Matrix3x4(box.rotation, {}).ConcatTransforms(transform);
        auto tint = groupColor(box.group, color, mode);
        if (box.radius > 0) {
            DrawFilledCapsule(faces, box.mins.Transform(transform), box.maxs.Transform(transform), box.radius, tint, true);
        } else {
            DrawFilledCube(faces, transform, box.mins, box.maxs, tint, true);
        }
    }
    for (auto& face : faces)
        face.depth = subtract(scale(sumQuad(face.vertices), 0.25f), viewPosition).LengthSqr();
    std::sort(faces.begin(), faces.end(), [](const auto& a, const auto& b) { return a.depth > b.depth; });
    auto& list = context->GetRenderList();
    list.BindTexture(nullptr);
    void* storage = nullptr;
    list.DrawDynamicVertexPtr(gfx::PrimitiveType::Triangles, gfx::kVertex3DFormat, storage,
                              static_cast<unsigned>(faces.size() * 6), sizeof(gfx::Vertex3D));
    auto* out = static_cast<gfx::Vertex3D*>(storage);
    for (const auto& face : faces) {
        for (int i : {0, 1, 2, 0, 2, 3}) {
            const auto& p = face.vertices[i];
            *out++ = {p.x, p.y, p.z, 0, 0, face.colors[i]};
        }
    }
}
}
