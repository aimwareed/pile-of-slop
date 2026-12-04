#include "d3d9_thread.hpp"
#include "commandbuffer.hpp"
#include "common.hpp"
#include "d3d9_texture.hpp"
#include "d3d9_vertexdata.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <d3d9.h>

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
    float matrix[16];
};

struct CmdDrawDynamicVertex {
    CommandBase base;
    PrimitiveType primitiveType;
    unsigned int vertexFormat;
    unsigned int startVertex;
    unsigned int vertexCount;
};

} // namespace

void D3D9Thread::AttachDevice(IDirect3DDevice9* device) {
    m_device = device;
    m_state.AttachDevice(device);
}

void D3D9Thread::BeginFrame() {
    RenderThread::BeginFrame();
    m_state.Begin();
    SetDesiredState();

    if (m_vertexBuffers.empty()) {
        m_vertexBuffers[kVertex2DFormat] =
            std::make_unique<D3D9VertexBuffer>(m_device, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1, sizeof(D3D9Vertex2D));
        m_vertexBuffers[kVertex3DFormat] =
            std::make_unique<D3D9VertexBuffer>(m_device, D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1, sizeof(D3D9Vertex3D));
    }
}

void D3D9Thread::EndFrame() {
    m_state.End();
    RenderThread::EndFrame();
}

void D3D9Thread::FreeResources() {
    m_vertexBuffers.clear();
}

void D3D9Thread::ProcessCommandBuffer(CommandBuffer* buffer) {
    BeginFrame();
    ProcessVertexBuffers(buffer);
    ProcessCommands(buffer);
    EndFrame();
}

void D3D9Thread::ProcessCommands(CommandBuffer* buffer) {
    m_activeFormat = 0;

    auto* cmd = reinterpret_cast<uint8_t*>(buffer->Front());
    auto* end = reinterpret_cast<uint8_t*>(buffer->End());

    while (cmd != end) {
        auto* base = reinterpret_cast<CommandBase*>(cmd);
        switch (base->id) {
        case CommandId::BindTexture: {
            auto* c = reinterpret_cast<CmdBindTexture*>(base);
            IDirect3DBaseTexture9* d3dTex = nullptr;
            if (c->texture) {
                if (c->texture->IsRaw()) {
                    d3dTex = static_cast<D3D9RawTexture*>(c->texture)->GetTexture();
                } else {
                    d3dTex = static_cast<D3D9Texture*>(c->texture)->GetTexture();
                }
            }
            m_state.SetTexture(0u, d3dTex);
            break;
        }
        case CommandId::SetScissor: {
            auto* c = reinterpret_cast<CmdSetScissor*>(base);
            const RECT rect{
                c->scissor.x,
                c->scissor.y,
                c->scissor.x + c->scissor.w,
                c->scissor.y + c->scissor.h
            };
            m_state.SetScissorRect(&rect);
            break;
        }
        case CommandId::SetTransform: {
            auto* c = reinterpret_cast<CmdSetTransform*>(base);
            const D3DTRANSFORMSTATETYPE transformType =
                (c->type == TransformType::View) ? D3DTS_VIEW : D3DTS_PROJECTION;
            m_device->SetTransform(transformType, reinterpret_cast<const D3DMATRIX*>(c->matrix));
            break;
        }
        case CommandId::DrawDynamicVertex: {
            auto* c = reinterpret_cast<CmdDrawDynamicVertex*>(base);
            D3DPRIMITIVETYPE d3dPrim = D3DPT_POINTLIST;
            unsigned int primCount = c->vertexCount;
            if (c->primitiveType == PrimitiveType::Lines) {
                d3dPrim = D3DPT_LINELIST;
                primCount /= 2u;
            } else if (c->primitiveType == PrimitiveType::Triangles) {
                d3dPrim = D3DPT_TRIANGLELIST;
                primCount /= 3u;
            }

            if (m_activeFormat != c->vertexFormat) {
                m_activeFormat = c->vertexFormat;
                D3D9VertexBuffer* vb = m_vertexBuffers[c->vertexFormat].get();
                m_state.SetStreamSource(0u, vb->Get(), 0u, vb->GetStride());
                m_state.SetFVF(vb->GetFVF());
            }

            m_device->DrawPrimitive(d3dPrim, c->startVertex, primCount);
            break;
        }
        default:
            break;
        }
        cmd += base->size;
    }
}

void D3D9Thread::ProcessVertexBuffers(CommandBuffer* buffer) {
    // Pass 1: 2D vertices
    {
        D3D9VertexBuffer* vb2d = m_vertexBuffers[kVertex2DFormat].get();
        unsigned int total2d = 0;

        auto* cmd = reinterpret_cast<uint8_t*>(buffer->Front());
        auto* end = reinterpret_cast<uint8_t*>(buffer->End());
        for (; cmd != end; cmd += reinterpret_cast<CommandBase*>(cmd)->size) {
            auto* c = reinterpret_cast<CmdDrawDynamicVertex*>(cmd);
            if (c->base.id == CommandId::DrawDynamicVertex && c->vertexFormat == kVertex2DFormat) {
                c->startVertex = total2d;
                total2d += c->vertexCount;
            }
        }

        vb2d->EnsureSize(total2d);
        void* lockedData = nullptr;
        if (SUCCEEDED(vb2d->Lock(&lockedData))) {
            auto* dst = static_cast<D3D9Vertex2D*>(lockedData);
            cmd = reinterpret_cast<uint8_t*>(buffer->Front());
            for (; cmd != end; cmd += reinterpret_cast<CommandBase*>(cmd)->size) {
                auto* c = reinterpret_cast<CmdDrawDynamicVertex*>(cmd);
                if (c->base.id == CommandId::DrawDynamicVertex && c->vertexFormat == kVertex2DFormat) {
                    const auto* src = reinterpret_cast<const Vertex2D*>(c + 1);
                    for (unsigned int i = 0; i < c->vertexCount; ++i) {
                        dst->Translate(src);
                        ++src;
                        ++dst;
                    }
                }
            }
            vb2d->Unlock();
        }
    }

    // Pass 2: 3D vertices
    {
        D3D9VertexBuffer* vb3d = m_vertexBuffers[kVertex3DFormat].get();
        unsigned int total3d = 0;

        auto* cmd = reinterpret_cast<uint8_t*>(buffer->Front());
        auto* end = reinterpret_cast<uint8_t*>(buffer->End());
        for (; cmd != end; cmd += reinterpret_cast<CommandBase*>(cmd)->size) {
            auto* c = reinterpret_cast<CmdDrawDynamicVertex*>(cmd);
            if (c->base.id == CommandId::DrawDynamicVertex && c->vertexFormat == kVertex3DFormat) {
                c->startVertex = total3d;
                total3d += c->vertexCount;
            }
        }

        vb3d->EnsureSize(total3d);
        void* lockedData = nullptr;
        if (SUCCEEDED(vb3d->Lock(&lockedData))) {
            auto* dst = static_cast<D3D9Vertex3D*>(lockedData);
            cmd = reinterpret_cast<uint8_t*>(buffer->Front());
            for (; cmd != end; cmd += reinterpret_cast<CommandBase*>(cmd)->size) {
                auto* c = reinterpret_cast<CmdDrawDynamicVertex*>(cmd);
                if (c->base.id == CommandId::DrawDynamicVertex && c->vertexFormat == kVertex3DFormat) {
                    const auto* src = reinterpret_cast<const Vertex3D*>(c + 1);
                    for (unsigned int i = 0; i < c->vertexCount; ++i) {
                        dst->Translate(src);
                        ++src;
                        ++dst;
                    }
                }
            }
            vb3d->Unlock();
        }
    }
}

void D3D9Thread::SetDesiredState() {
    m_state.SetPixelShader(nullptr);
    m_state.SetVertexShader(nullptr);

    m_state.SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
    m_state.SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
    m_state.SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    m_state.SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
    m_state.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    m_state.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    m_state.SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    m_state.SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    m_state.SetRenderState(D3DRS_ALPHAREF, 0u);
    m_state.SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL);
    m_state.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    m_state.SetRenderState(D3DRS_FOGENABLE, FALSE);
    m_state.SetRenderState(D3DRS_STENCILENABLE, FALSE);
    m_state.SetRenderState(D3DRS_STENCILFUNC, D3DCMP_EQUAL);
    m_state.SetRenderState(D3DRS_STENCILREF, 2u);
    m_state.SetRenderState(D3DRS_CLIPPING, TRUE);
    m_state.SetRenderState(D3DRS_LIGHTING, FALSE);
    m_state.SetRenderState(D3DRS_CLIPPLANEENABLE, 0u);
    m_state.SetRenderState(D3DRS_VERTEXBLEND, D3DVBF_DISABLE);
    m_state.SetRenderState(D3DRS_INDEXEDVERTEXBLENDENABLE, FALSE);
    m_state.SetRenderState(D3DRS_COLORWRITEENABLE, 0x0Fu);
    m_state.SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
    m_state.SetRenderState(D3DRS_SCISSORTESTENABLE, TRUE);

    m_state.SetTextureStageState(0u, D3DTSS_COLOROP, D3DTOP_MODULATE);
    m_state.SetTextureStageState(0u, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    m_state.SetTextureStageState(0u, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    m_state.SetTextureStageState(0u, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    m_state.SetTextureStageState(0u, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    m_state.SetTextureStageState(0u, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    m_state.SetTextureStageState(0u, D3DTSS_TEXCOORDINDEX, 0u);
    m_state.SetTextureStageState(0u, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
    m_state.SetTextureStageState(1u, D3DTSS_COLOROP, D3DTOP_DISABLE);
    m_state.SetTextureStageState(1u, D3DTSS_ALPHAOP, D3DTOP_DISABLE);

    m_state.SetSamplerState(0u, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    m_state.SetSamplerState(0u, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    m_state.SetSamplerState(0u, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
    m_state.SetSamplerState(0u, D3DSAMP_SRGBTEXTURE, FALSE);
    m_state.SetSamplerState(0u, D3DSAMP_MIPMAPLODBIAS, 0xBF000000u); // -0.5f
    m_state.SetSamplerState(0u, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
    m_state.SetSamplerState(0u, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
}

} // namespace aw::gfx

namespace aw {
template<> gfx::RenderThread* ModuleWithFactory<gfx::RenderThread>::CreateModule() {
    return new gfx::D3D9Thread();
}
}
