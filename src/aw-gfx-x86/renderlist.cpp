#include "renderlist.hpp"
#include "../aw-core-x86/perftimer.hpp"

#include <cstring>
#include <intrin.h>

namespace aw::gfx {

namespace {

struct CmdBindTexture {
    CommandBase base;
    Texture* texture;
};

struct CmdSetScissor {
    CommandBase base;
    Scissor scissor;
};

struct CmdSetTransform {
    CommandBase base;
    TransformType type;
    Matrix4 matrix;
};

struct CmdDrawDynamicVertex {
    CommandBase base;
    PrimitiveType primitiveType;
    unsigned int vertexFormat;
    unsigned int startVertex;
    unsigned int vertexCount;
};

} // namespace

void RenderList::BindTexture(Texture* texture) {
    if (m_boundTexture != texture) {
        auto* cmd = static_cast<CmdBindTexture*>(m_curBuf->AddData(sizeof(CmdBindTexture)));
        cmd->base.id = CommandId::BindTexture;
        cmd->base.size = sizeof(CmdBindTexture);
        cmd->texture = texture;
        m_boundTexture = texture;
    }
}

void RenderList::ColorModulate(Color& color) {
    color = (color.ToColorF() * m_colorMod).ToColor();
}

void RenderList::DrawDynamicVertexPtr(
    PrimitiveType type,
    unsigned int vertexFormat,
    void*& outVertices,
    unsigned int vertexCount,
    unsigned int vertexStride) {
    CommandBase* lastCmd = m_curBuf->Back();
    if (lastCmd != m_curBuf->Front() && lastCmd->id == CommandId::DrawDynamicVertex) {
        auto* drawCmd = reinterpret_cast<CmdDrawDynamicVertex*>(lastCmd);
        if (drawCmd->primitiveType == type && drawCmd->vertexFormat == vertexFormat) {
            drawCmd->vertexCount += vertexCount;
            m_curBuf->AppendData(outVertices, vertexStride * vertexCount);
            return;
        }
    }

    const unsigned int totalBytes = sizeof(CmdDrawDynamicVertex) + vertexStride * vertexCount;
    auto* cmd = static_cast<CmdDrawDynamicVertex*>(m_curBuf->AddData(totalBytes));
    cmd->base.id = CommandId::DrawDynamicVertex;
    cmd->base.size = totalBytes;
    cmd->primitiveType = type;
    cmd->vertexFormat = vertexFormat;
    cmd->vertexCount = vertexCount;
    outVertices = cmd + 1;
}

void RenderList::FinishDrawing() {
    _InterlockedExchange(&m_readyIdx, m_writeIdx);
}

Texture* RenderList::GetBoundTexture() const {
    return m_boundTexture;
}

CanvasResources* RenderList::GetCanvasResources() const {
    return m_canvasResources;
}

CommandBuffer* RenderList::GetRenderCommandBuffer() {
    return &m_buffers[m_readyIdx];
}

void RenderList::ResetState() {
    m_transform = Matrix2x3::Identity;
    m_boundTexture = nullptr;
    m_colorMod = ColorF(1.0f, 1.0f, 1.0f, 1.0f);
    m_curBuf->Clear();

    auto* cmd = static_cast<CmdBindTexture*>(m_curBuf->AddData(sizeof(CmdBindTexture)));
    cmd->base.id = CommandId::BindTexture;
    cmd->base.size = sizeof(CmdBindTexture);
    cmd->texture = m_boundTexture;
}

void RenderList::SetRenderCompletedBuffer(CommandBuffer* buffer) {
    for (int i = 0; i < 2; ++i) {
        if (&m_buffers[i] == buffer) {
            _InterlockedExchange(&m_renderIdx, i);
            break;
        }
    }
    _InterlockedExchange(&m_renderIdx, 0);
}

void RenderList::SetScissor(Scissor scissor) {
    if (!(m_scissor == scissor)) {
        auto* cmd = static_cast<CmdSetScissor*>(m_curBuf->AddData(sizeof(CmdSetScissor)));
        cmd->base.id = CommandId::SetScissor;
        cmd->base.size = sizeof(CmdSetScissor);
        cmd->scissor = scissor;
        m_scissor = scissor;
    }
}

void RenderList::SetTransform(TransformType type, const Matrix4& matrix) {
    auto* cmd = static_cast<CmdSetTransform*>(m_curBuf->AddData(sizeof(CmdSetTransform)));
    cmd->base.id = CommandId::SetTransform;
    cmd->base.size = sizeof(CmdSetTransform);
    cmd->type = type;
    std::memcpy(&cmd->matrix, &matrix, sizeof(Matrix4));
}

bool RenderList::StartDrawing(RenderList* owner) {
    m_canvasResources = owner->m_canvasResources;
    const int nextIdx = (m_writeIdx + 1) % 2;
    if (nextIdx == m_readyIdx && m_readyIdx != m_renderIdx) {
        return false;
    }

    m_writeIdx = nextIdx;
    m_curBuf = &m_buffers[nextIdx];

    if (m_maxUsed < m_curBuf->GetSize()) {
        m_maxUsed = m_curBuf->GetSize();
    }

    const unsigned int cap = m_curBuf->GetCapacity();
    if (cap > 0x40000u && (cap >> 2) > m_maxUsed) {
        const double now = aw::GetRealTime();
        if (now > m_lastShrinkTime + 20.0) {
            m_curBuf->SetCapacity(cap >> 1);
            m_maxUsed = 0;
            m_lastShrinkTime = now;
        }
    }

    return true;
}

} // namespace aw::gfx
