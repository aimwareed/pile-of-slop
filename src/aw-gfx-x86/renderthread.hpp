#pragma once

#include "../aw-core-x86/typedobject.hpp"

namespace aw::gfx {

class CommandBuffer;
class RenderResources;

class RenderThread
    : public aw::ModuleBaseImpl<RenderThread, aw::TypedObject<RenderThread, aw::ModuleBase>> {
public:
    RenderThread();
    ~RenderThread() override = default;

    virtual void ProcessCommandBuffer(CommandBuffer* buffer);
    virtual void FreeResources();

protected:
    virtual void BeginFrame();
    virtual void EndFrame();

    RenderResources* m_resources = nullptr;
};

} // namespace aw::gfx

namespace aw {
template<> gfx::RenderThread* ModuleWithFactory<gfx::RenderThread>::CreateModule();
}
