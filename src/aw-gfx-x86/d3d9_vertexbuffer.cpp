#include "d3d9_vertexbuffer.hpp"
#include "../aw-core-x86/perftimer.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <d3d9.h>

namespace aw::gfx {

D3D9VertexBuffer::D3D9VertexBuffer(IDirect3DDevice9* device, unsigned long fvf, unsigned int stride)
    : m_device(device), m_fvf(fvf), m_stride(stride) {}

D3D9VertexBuffer::~D3D9VertexBuffer() {
    if (m_vb) {
        m_vb->Release();
        m_vb = nullptr;
    }
}

long D3D9VertexBuffer::EnsureSize(unsigned int vertexCount) {
    if (m_maxUsed < vertexCount) {
        m_maxUsed = vertexCount;
    }

    const unsigned int cap = (m_capacity < vertexCount) ? vertexCount : m_capacity;
    if (cap > 0x2000u && (cap >> 2) > m_maxUsed) {
        const double now = aw::GetRealTime();
        if (now > m_lastShrinkTime + 20.0) {
            Resize(cap >> 1);
            m_maxUsed = 0;
            m_lastShrinkTime = now;
        }
    }

    if (m_vb && m_capacity >= vertexCount) {
        return S_OK;
    }
    return Resize(vertexCount);
}

IDirect3DVertexBuffer9* D3D9VertexBuffer::Get() const {
    return m_vb;
}

long D3D9VertexBuffer::Lock(void** outData) {
    return m_vb->Lock(0, m_capacity * m_stride, outData, D3DLOCK_DISCARD);
}

long D3D9VertexBuffer::Resize(unsigned int minVertexCount) {
    unsigned int newCap = m_capacity;
    if (newCap < minVertexCount) {
        do {
            newCap *= 2;
        } while (newCap < minVertexCount);
        m_capacity = newCap;
    }

    if (m_vb) {
        m_vb->Release();
        m_vb = nullptr;
    }

    return m_device->CreateVertexBuffer(
        m_capacity * m_stride,
        D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY,
        m_fvf,
        D3DPOOL_DEFAULT,
        &m_vb,
        nullptr);
}

long D3D9VertexBuffer::Unlock() {
    return m_vb->Unlock();
}

} // namespace aw::gfx
