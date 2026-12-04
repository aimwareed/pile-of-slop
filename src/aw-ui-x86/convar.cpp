#include "convar.hpp"
#include "context.hpp"
#include "objectmgr.hpp"

namespace aw::ui {
std::vector<std::unique_ptr<ConVar>>& ConVar::GetList() {
    static std::vector<std::unique_ptr<ConVar>> convars;
    return convars;
}
void ConVar::LinkList(Context* context) {
    auto* manager = context->objectMgr;
    for (auto& var : GetList()) {
        manager->children.push_back(var.get());
        manager->RegisterObject(var.get(), false);
    }
}
} // namespace aw::ui
