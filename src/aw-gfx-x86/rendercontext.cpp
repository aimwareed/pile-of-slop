#include "rendercontext.hpp"
#include "renderresources.hpp"
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-core-x86/thread.hpp"
#include "../aw-core-x86/window.hpp"

namespace aw::gfx {

RenderContext::RenderContext() {
    auto* modSys = static_cast<ModuleSystem*>(mgr);
    m_resources = aw::GetModuleMgr()->FindOrCreateModule<RenderResources>();
    modSys->RegisterCallback<CommonInit>(this, -2147483647, CallbackFlags::Default, &RenderContext::OnInit);
}

void RenderContext::FinishDrawing() {
    m_renderList.FinishDrawing();
    m_drawThreadId = -1;
}

int RenderContext::GetScreenHeight() {
    return m_height;
}

int RenderContext::GetScreenWidth() {
    return m_width;
}

bool RenderContext::IsDrawing() const {
    return m_drawThreadId == aw::ThreadCurrentId();
}

void RenderContext::OnInit(CommonInit& /*ev*/) {
    m_renderList.SetCanvasResources(&m_resources->GetCanvasResources());
}

bool RenderContext::StartDrawing() {
    if (!m_renderList.StartDrawing(&m_renderList)) {
        return false;
    }

    m_drawThreadId = aw::ThreadCurrentId();
    m_renderList.ResetState();
    aw::nt::GetWindowScreenSize(m_hwnd, m_width, m_height);

    Scissor screenScissor(0, 0, m_width, m_height);
    m_renderList.SetInitialScissorState(screenScissor);

    struct CmdSetScissor {
        CommandBase base;
        Scissor scissor;
    };
    auto* cmd = static_cast<CmdSetScissor*>(m_renderList.GetCurrentCommandBuffer()->AddData(sizeof(CmdSetScissor)));
    cmd->base.id = CommandId::SetScissor;
    cmd->base.size = sizeof(CmdSetScissor);
    cmd->scissor = screenScissor;

    return true;
}

} // namespace aw::gfx
