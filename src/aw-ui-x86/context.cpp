#include "context.hpp"
#include "objectmgr.hpp"
#include "window.hpp"
#include "../aw-hk-x86/inputbase.hpp"

namespace aw::ui {

ObjectMgr* Context::LockObjects() {
    mutex.Lock(0);
    return objectMgr;
}
void Context::UnlockObjects() { mutex.Unlock(); }
void Context::OnDpiChanged(DpiChanged& event) { dpi.Set(event.dpi); }

Console* Context::GetConsole() {
    return console;
}

bool Context::IsActive() {
    MutexLock lock(mutex);
    for (auto* child : objectMgr->children) {
        if (child->GetType() == Window::typeId) {
            auto* window = static_cast<Window*>(child);
            if (window->open && window->toggleButton != hk::Button::None) return true;
        }
    }
    return false;
}

} // namespace aw::ui
