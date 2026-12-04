#include "renderthread.hpp"
#include "renderresources.hpp"
#include "texture.hpp"
#include "../aw-core-x86/modulesystem.hpp"

namespace aw::gfx {

RenderThread::RenderThread() {
    auto* modSys = aw::GetModuleSystem();
    mgr = modSys;
    modSys->RegisterModuleInternal(TypedObject<RenderThread, ModuleBase>::StaticId(), this);
    m_resources = aw::GetModuleMgr()->FindOrCreateModule<RenderResources>();
}

void RenderThread::BeginFrame() {
    m_resources->LockResources();
    m_resources->ForEachResource([](ResourceBase* res) {
        if (res->GetType() == Texture::kType) {
            auto* tex = static_cast<Texture*>(res);
            if (tex->IsDirty()) {
                tex->Upload();
            }
        }
    });
    m_resources->UnlockResources();
}

void RenderThread::EndFrame() {
    m_resources->DeleteDeadResources();
}

void RenderThread::FreeResources() {}

void RenderThread::ProcessCommandBuffer(CommandBuffer* /*buffer*/) {}

} // namespace aw::gfx
