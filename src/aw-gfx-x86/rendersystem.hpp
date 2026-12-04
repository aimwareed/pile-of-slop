#pragma once

#include "../aw-core-x86/mutex.hpp"
#include "../aw-core-x86/typedobject.hpp"

namespace aw::gfx {

class RenderContext;
class RenderResources;
class RenderThread;

struct RenderStart : public aw::TypedObject<RenderStart, aw::CallbackVars> {
    RenderContext* context = nullptr;
    explicit RenderStart(RenderContext* ctx = nullptr) : context(ctx) {}
};

struct RenderFrame : public aw::TypedObject<RenderFrame, aw::CallbackVars> {
    RenderContext* context = nullptr;
    explicit RenderFrame(RenderContext* ctx = nullptr) : context(ctx) {}
};

struct RenderFinish : public aw::TypedObject<RenderFinish, aw::CallbackVars> {
    RenderContext* context = nullptr;
    explicit RenderFinish(RenderContext* ctx = nullptr) : context(ctx) {}
};

struct RenderPresent : public aw::TypedObject<RenderPresent, aw::CallbackVars> {
    RenderThread* thread = nullptr;
    explicit RenderPresent(RenderThread* thread_ = nullptr) : thread(thread_) {}
};

class RenderSystem
    : public aw::ModuleBaseImpl<RenderSystem, aw::TypedObject<RenderSystem, aw::ModuleBase>> {
public:
    RenderSystem();
    ~RenderSystem() override = default;

    void Free();
    void OnInit(aw::CommonInit& ev);
    void Present();
    void Render();

    RenderContext* GetContext() const { return m_context; }
    RenderResources* GetResources() const { return m_resources; }
    RenderThread* GetThread() const { return m_thread; }

private:
    int m_reserved = 0;
    RenderContext* m_context = nullptr;
    RenderResources* m_resources = nullptr;
    RenderThread* m_thread = nullptr;
    bool m_initialized = false;
    int m_unused = -1;
    aw::Mutex m_mutex;
};

} // namespace aw::gfx
