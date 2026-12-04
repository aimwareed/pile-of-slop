#pragma once

#include "../aw-core-x86/matrix2x3.hpp"
#include "../aw-gfx-x86/color.hpp"

#include <cstdint>

namespace aw::ui {
class Rect;
}

namespace aw::gfx {

class RenderContext;

enum class PrimitiveType : unsigned int {
    Lines = 0,
    Triangles = 1
};

enum class TransformType : unsigned int {
    Projection = 0,
    View = 1,
};

enum class CanvasTextAlign : int {
    Top = 0,
    Bottom = 1,
    Left = 2,
    Right = 3,
    Center = 4
};

struct SubTexture {
    float u0 = 0.0f;
    float v0 = 0.0f;
    float u1 = 1.0f;
    float v1 = 1.0f;
};

struct Vertex2D {
    float x = 0.0f;
    float y = 0.0f;
    float u = 0.0f;
    float v = 0.0f;
    Color color{};
};
static_assert(sizeof(Vertex2D) == 20, "Vertex2D layout mismatch");

struct Vertex3D {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float u = 0.0f;
    float v = 0.0f;
    Color color{};
};
static_assert(sizeof(Vertex3D) == 24, "Vertex3D layout mismatch");

enum : unsigned int {
    kVertex2DFormat = 0x3DAE2E7Bu,
    kVertex3DFormat = 0xA60B6214u
};

enum class CommandId : unsigned int {
    DrawDynamicVertex = 0xC528B86Bu, // -987187093
    BindTexture = 0x92460E4Fu,       // -1840902577
    SetScissor = 0x731CAEB8u,        // 1931259576
    SetTransform = 0xCFC3C51Au       // -809253606
};

struct CommandBase {
    CommandId id{};
    unsigned int size = 0;
};

struct Scissor {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;

    Scissor() = default;
    explicit Scissor(aw::ui::Rect& rect);
    Scissor(int x_, int y_, int w_, int h_);

    bool operator==(const Scissor& other) const;
};

class AutoScissorScope {
public:
    AutoScissorScope(RenderContext* ctx, Scissor scissor, bool clipToParent = true);
    ~AutoScissorScope();

    AutoScissorScope(const AutoScissorScope&) = delete;
    AutoScissorScope& operator=(const AutoScissorScope&) = delete;

private:
    RenderContext* m_ctx = nullptr;
    Scissor m_prevScissor{};
};

} // namespace aw::gfx
