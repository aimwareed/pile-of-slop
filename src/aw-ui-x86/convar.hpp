#pragma once
#include "object.hpp"
#include <memory>

namespace aw::ui {
class ConVar : public ObjectBase {
public:
    static std::vector<std::unique_ptr<ConVar>>& GetList();
    static void LinkList(Context* context);
};
} // namespace aw::ui
