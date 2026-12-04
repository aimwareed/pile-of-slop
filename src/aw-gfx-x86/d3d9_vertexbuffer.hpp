#pragma once

struct IDirect3DDevice9;
struct IDirect3DVertexBuffer9;

namespace aw::gfx {

class D3D9VertexBuffer {
public:
    D3D9VertexBuffer(IDirect3DDevice9* device, unsigned long fvf, unsigned int stride);
    ~D3D9VertexBuffer();

    D3D9VertexBuffer(const D3D9VertexBuffer&) = delete;
    D3D9VertexBuffer& operator=(const D3D9VertexBuffer&) = delete;

    long EnsureSize(unsigned int vertexCount);
    IDirect3DVertexBuffer9* Get() const;
    long Lock(void** outData);
    long Resize(unsigned int minVertexCount);
    long Unlock();

    unsigned long GetFVF() const { return m_fvf; }
    unsigned int GetStride() const { return m_stride; }

private:
    IDirect3DDevice9* m_device = nullptr;
    IDirect3DVertexBuffer9* m_vb = nullptr;
    unsigned int m_capacity = 32;
    unsigned long m_fvf = 0;
    unsigned int m_stride = 0;
    unsigned int m_maxUsed = 0;
    double m_lastShrinkTime = 0.0;
};

} // namespace aw::gfx
