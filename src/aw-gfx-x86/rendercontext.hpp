#pragma once

#include "renderlist.hpp"
#include "../aw-core-x86/modulesystem.hpp"

struct HWND__;
using HWND = HWND__*;

namespace aw::gfx {

class RenderResources;

class RenderContext : public aw::Module<RenderContext> {
public:
    RenderContext();
    ~RenderContext() override = default;

    void FinishDrawing();
    int GetScreenHeight();
    int GetScreenWidth();
    bool IsDrawing() const;
    void OnInit(aw::CommonInit& ev);
    bool StartDrawing();

    RenderList& GetRenderList() { return m_renderList; }
    const RenderList& GetRenderList() const { return m_renderList; }
    void SetWindow(HWND hwnd) { m_hwnd = hwnd; }

private:
    RenderList m_renderList;
    int m_drawThreadId = -1;
    HWND m_hwnd = nullptr;
    int m_width = 1920;
    int m_height = 1080;
    RenderResources* m_resources = nullptr;
};

} // namespace aw::gfx
