#pragma once

#include "d3d9_restorablestate.hpp"
#include "d3d9_vertexbuffer.hpp"
#include "renderthread.hpp"

#include <map>
#include <memory>

struct IDirect3DDevice9;

namespace aw::gfx {

class D3D9Thread : public RenderThread {
public:
    void AttachDevice(IDirect3DDevice9* device);
    void FreeResources() override;
    void ProcessCommandBuffer(CommandBuffer* buffer) override;

protected:
    void BeginFrame() override;
    void EndFrame() override;

    void ProcessCommands(CommandBuffer* buffer);
    void ProcessVertexBuffers(CommandBuffer* buffer);
    void SetDesiredState();

private:
    IDirect3DDevice9* m_device = nullptr;
    D3D9RestorableState m_state;
    std::map<unsigned int, std::unique_ptr<D3D9VertexBuffer>> m_vertexBuffers;
    unsigned int m_activeFormat = 0;
};

} // namespace aw::gfx
