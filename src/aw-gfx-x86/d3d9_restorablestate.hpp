#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <d3d9.h>

#include <unordered_map>

namespace aw::nt {

template <typename T>
struct HResultPair {
    long hr = -1;
    T value{};
};

} // namespace aw::nt

namespace aw::gfx {

class D3D9RestorableState {
public:
    struct StreamSource {
        IDirect3DVertexBuffer9* buffer = nullptr;
        unsigned int offsetInBytes = 0;
        unsigned int stride = 0;
    };

    void AttachDevice(IDirect3DDevice9* device);
    void Begin();
    void End();

    void SetFVF(unsigned long fvf);
    void SetPixelShader(IDirect3DPixelShader9* shader);
    void SetRenderState(D3DRENDERSTATETYPE state, unsigned long value);
    void SetSamplerState(unsigned long sampler, D3DSAMPLERSTATETYPE type, unsigned long value);
    void SetScissorRect(const RECT* rect);
    void SetStreamSource(unsigned int stream, IDirect3DVertexBuffer9* vb, unsigned int offsetInBytes, unsigned int stride);
    void SetTexture(unsigned long stage, IDirect3DBaseTexture9* texture);
    void SetTextureStageState(unsigned long stage, D3DTEXTURESTAGESTATETYPE type, unsigned long value);
    void SetVertexShader(IDirect3DVertexShader9* shader);

private:
    IDirect3DDevice9* m_device = nullptr;
    aw::nt::HResultPair<IDirect3DPixelShader9*> m_pixelShader;
    aw::nt::HResultPair<IDirect3DVertexShader9*> m_vertexShader;
    std::unordered_map<unsigned long, aw::nt::HResultPair<IDirect3DBaseTexture9*>> m_textures;
    aw::nt::HResultPair<IDirect3DVertexDeclaration9*> m_vertexDecl;
    std::unordered_map<D3DRENDERSTATETYPE, aw::nt::HResultPair<unsigned long>> m_renderStates;
    std::unordered_map<unsigned long, std::unordered_map<D3DTEXTURESTAGESTATETYPE, aw::nt::HResultPair<unsigned long>>> m_textureStageStates;
    std::unordered_map<unsigned long, std::unordered_map<D3DSAMPLERSTATETYPE, aw::nt::HResultPair<unsigned long>>> m_samplerStates;
    std::unordered_map<unsigned int, aw::nt::HResultPair<StreamSource>> m_streamSources;
    aw::nt::HResultPair<unsigned long> m_fvf;
    aw::nt::HResultPair<RECT> m_scissorRect;
};

} // namespace aw::gfx
