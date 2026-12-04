#include "d3d9_restorablestate.hpp"

namespace aw::gfx {

void D3D9RestorableState::AttachDevice(IDirect3DDevice9* device) {
    m_device = device;
}

void D3D9RestorableState::Begin() {
    m_vertexDecl.hr = m_device->GetVertexDeclaration(&m_vertexDecl.value);
    m_pixelShader.hr = -1;
    m_vertexShader.hr = -1;

    for (auto& [k, v] : m_renderStates) v.hr = -1;
    for (auto& [stage, map] : m_textureStageStates) {
        for (auto& [k, v] : map) v.hr = -1;
    }
    for (auto& [samp, map] : m_samplerStates) {
        for (auto& [k, v] : map) v.hr = -1;
    }
    for (auto& [k, v] : m_textures) v.hr = -1;
    for (auto& [k, v] : m_streamSources) v.hr = -1;

    m_fvf.hr = -1;
    m_scissorRect.hr = -1;
}

void D3D9RestorableState::End() {
    for (const auto& [state, entry] : m_renderStates) {
        if (SUCCEEDED(entry.hr)) {
            m_device->SetRenderState(state, entry.value);
        }
    }
    for (const auto& [stage, map] : m_textureStageStates) {
        for (const auto& [type, entry] : map) {
            if (SUCCEEDED(entry.hr)) {
                m_device->SetTextureStageState(stage, type, entry.value);
            }
        }
    }
    for (const auto& [sampler, map] : m_samplerStates) {
        for (const auto& [type, entry] : map) {
            if (SUCCEEDED(entry.hr)) {
                m_device->SetSamplerState(sampler, type, entry.value);
            }
        }
    }
    for (const auto& [stage, entry] : m_textures) {
        if (SUCCEEDED(entry.hr)) {
            m_device->SetTexture(stage, entry.value);
            if (entry.value) {
                entry.value->Release();
            }
        }
    }
    for (const auto& [stream, entry] : m_streamSources) {
        if (SUCCEEDED(entry.hr)) {
            m_device->SetStreamSource(stream, entry.value.buffer, entry.value.offsetInBytes, entry.value.stride);
            if (entry.value.buffer) {
                entry.value.buffer->Release();
            }
        }
    }

    if (SUCCEEDED(m_scissorRect.hr)) {
        m_device->SetScissorRect(&m_scissorRect.value);
    }
    if (SUCCEEDED(m_fvf.hr)) {
        m_device->SetFVF(m_fvf.value);
    }
    if (SUCCEEDED(m_pixelShader.hr)) {
        m_device->SetPixelShader(m_pixelShader.value);
        if (m_pixelShader.value) {
            m_pixelShader.value->Release();
        }
    }
    if (SUCCEEDED(m_vertexShader.hr)) {
        m_device->SetVertexShader(m_vertexShader.value);
        if (m_vertexShader.value) {
            m_vertexShader.value->Release();
        }
    }
    if (SUCCEEDED(m_vertexDecl.hr)) {
        m_device->SetVertexDeclaration(m_vertexDecl.value);
        if (m_vertexDecl.value) {
            m_vertexDecl.value->Release();
        }
    }
}

void D3D9RestorableState::SetFVF(unsigned long fvf) {
    if (m_fvf.hr == -1) {
        m_fvf.hr = m_device->GetFVF(&m_fvf.value);
    }
    if (SUCCEEDED(m_fvf.hr)) {
        m_device->SetFVF(fvf);
    }
}

void D3D9RestorableState::SetPixelShader(IDirect3DPixelShader9* shader) {
    if (m_pixelShader.hr == -1) {
        m_pixelShader.hr = m_device->GetPixelShader(&m_pixelShader.value);
    }
    if (SUCCEEDED(m_pixelShader.hr)) {
        m_device->SetPixelShader(shader);
    }
}

void D3D9RestorableState::SetRenderState(D3DRENDERSTATETYPE state, unsigned long value) {
    auto& entry = m_renderStates[state];
    if (entry.hr == -1) {
        entry.hr = m_device->GetRenderState(state, &entry.value);
    }
    if (SUCCEEDED(entry.hr)) {
        m_device->SetRenderState(state, value);
    }
}

void D3D9RestorableState::SetSamplerState(unsigned long sampler, D3DSAMPLERSTATETYPE type, unsigned long value) {
    auto& entry = m_samplerStates[sampler][type];
    if (entry.hr == -1) {
        entry.hr = m_device->GetSamplerState(sampler, type, &entry.value);
    }
    if (SUCCEEDED(entry.hr)) {
        m_device->SetSamplerState(sampler, type, value);
    }
}

void D3D9RestorableState::SetScissorRect(const RECT* rect) {
    if (m_scissorRect.hr == -1) {
        m_scissorRect.hr = m_device->GetScissorRect(&m_scissorRect.value);
    }
    if (SUCCEEDED(m_scissorRect.hr)) {
        m_device->SetScissorRect(rect);
    }
}

void D3D9RestorableState::SetStreamSource(
    unsigned int stream,
    IDirect3DVertexBuffer9* vb,
    unsigned int offsetInBytes,
    unsigned int stride) {
    auto& entry = m_streamSources[stream];
    if (entry.hr == -1) {
        entry.hr = m_device->GetStreamSource(stream, &entry.value.buffer, &entry.value.offsetInBytes, &entry.value.stride);
    }
    if (SUCCEEDED(entry.hr)) {
        m_device->SetStreamSource(stream, vb, offsetInBytes, stride);
    }
}

void D3D9RestorableState::SetTexture(unsigned long stage, IDirect3DBaseTexture9* texture) {
    auto& entry = m_textures[stage];
    if (entry.hr == -1) {
        entry.hr = m_device->GetTexture(stage, &entry.value);
    }
    if (SUCCEEDED(entry.hr)) {
        m_device->SetTexture(stage, texture);
    }
}

void D3D9RestorableState::SetTextureStageState(unsigned long stage, D3DTEXTURESTAGESTATETYPE type, unsigned long value) {
    auto& entry = m_textureStageStates[stage][type];
    if (entry.hr == -1) {
        entry.hr = m_device->GetTextureStageState(stage, type, &entry.value);
    }
    if (SUCCEEDED(entry.hr)) {
        m_device->SetTextureStageState(stage, type, value);
    }
}

void D3D9RestorableState::SetVertexShader(IDirect3DVertexShader9* shader) {
    if (m_vertexShader.hr == -1) {
        m_vertexShader.hr = m_device->GetVertexShader(&m_vertexShader.value);
    }
    if (SUCCEEDED(m_vertexShader.hr)) {
        m_device->SetVertexShader(shader);
    }
}

} // namespace aw::gfx
