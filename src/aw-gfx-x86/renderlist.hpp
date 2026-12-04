#pragma once

#include "color.hpp"
#include "commandbuffer.hpp"
#include "common.hpp"
#include "../aw-core-x86/matrix4.hpp"

namespace aw::gfx {

class CanvasResources;
class Texture;

class RenderList {
public:
    void BindTexture(Texture* texture);
    void ColorModulate(Color& color);
    void DrawDynamicVertexPtr(
        PrimitiveType type,
        unsigned int vertexFormat,
        void*& outVertices,
        unsigned int vertexCount,
        unsigned int vertexStride);
    void FinishDrawing();
    Texture* GetBoundTexture() const;
    CanvasResources* GetCanvasResources() const;
    CommandBuffer* GetRenderCommandBuffer();
    void ResetState();
    void SetRenderCompletedBuffer(CommandBuffer* buffer);
    void SetScissor(Scissor scissor);
    void SetTransform(TransformType type, const Matrix4& matrix);
    bool StartDrawing(RenderList* owner);

    ColorF& ColorModulation() { return m_colorMod; }
    const Scissor& GetScissor() const { return m_scissor; }
    const Matrix2x3& GetTransform2D() const { return m_transform; }
    bool HasIdentityTransform2D() const { return m_identityTransform; }
    void SetTransform2D(const Matrix2x3& mat, bool identity) {
        m_transform = mat;
        m_identityTransform = identity;
    }
    void SetCanvasResources(CanvasResources* res) { m_canvasResources = res; }
    void SetInitialScissorState(const Scissor& scissor) { m_scissor = scissor; }
    CommandBuffer* GetCurrentCommandBuffer() { return m_curBuf; }

private:
    CommandBuffer* m_curBuf = &m_buffers[0];
    int m_writeIdx = 0;
    volatile long m_readyIdx = 0;
    volatile long m_renderIdx = 0;
    CommandBuffer m_buffers[2];
    unsigned int m_maxUsed = 0;
    double m_lastShrinkTime = 0.0;
    Texture* m_boundTexture = nullptr;
    Scissor m_scissor{};
    ColorF m_colorMod{1.0f, 1.0f, 1.0f, 1.0f};
    Matrix2x3 m_transform{};
    bool m_identityTransform = true;
    CanvasResources* m_canvasResources = nullptr;
};

} // namespace aw::gfx
