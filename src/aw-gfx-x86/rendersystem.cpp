#include "rendersystem.hpp"
#include "rendercontext.hpp"
#include "renderresources.hpp"
#include "renderthread.hpp"
#include "texture.hpp"
#include "../aw-core-x86/modulesystem.hpp"

#include <climits>

namespace aw::gfx {

RenderSystem::RenderSystem() {
    auto* modSys = aw::GetModuleSystem();
    mgr = modSys;
    modSys->RegisterModuleInternal(TypedObject<RenderSystem, ModuleBase>::StaticId(), this);
    modSys->RegisterCallback<CommonInit>(this, INT_MAX, CallbackFlags::Default, &RenderSystem::OnInit);
    auto* modMgr = aw::GetModuleMgr();
    m_context = modMgr->FindOrCreateModule<RenderContext>();
    m_resources = modMgr->FindOrCreateModule<RenderResources>();
    m_thread = modMgr->FindOrCreateModule<RenderThread>();
}

void RenderSystem::Free() {
    if (!m_initialized) {
        return;
    }

    m_mutex.Lock(0x7FFFFFFF);
    m_resources->ForEachResource([](ResourceBase* res) {
        if (res->GetType() == Texture::kType) {
            static_cast<Texture*>(res)->Free();
        }
    });
    m_thread->FreeResources();
    m_mutex.Unlock();
}

void RenderSystem::OnInit(CommonInit& /*ev*/) {
    m_initialized = true;
}

void RenderSystem::Present() {
    if (!m_initialized) {
        return;
    }

    m_mutex.Lock(0x7FFFFFFF);
    auto* cbMgr = static_cast<CallbackMgrBase*>(static_cast<ModuleSystem*>(mgr));
    RenderPresent presentVars(m_thread);
    cbMgr->RunCallbacks(presentVars);

    CommandBuffer* buf = m_context->GetRenderList().GetRenderCommandBuffer();
    if (buf) {
        m_thread->ProcessCommandBuffer(buf);
        m_context->GetRenderList().SetRenderCompletedBuffer(buf);
    }
    m_mutex.Unlock();
}

void RenderSystem::Render() {
    if (m_context->StartDrawing()) {
        auto* cbMgr = static_cast<CallbackMgrBase*>(static_cast<ModuleSystem*>(mgr));

        RenderStart startVars(m_context);
        cbMgr->RunCallbacks(startVars);

        RenderFrame frameVars(m_context);
        cbMgr->RunCallbacks(frameVars);

        RenderFinish finishVars(m_context);
        cbMgr->RunCallbacks(finishVars);

        m_context->FinishDrawing();
    }
}

} // namespace aw::gfx
