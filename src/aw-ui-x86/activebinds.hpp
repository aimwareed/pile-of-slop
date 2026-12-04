#pragma once
#include "window.hpp"
#include "bind.hpp"

namespace aw::ui {
class ActiveBinds : public Object<ActiveBinds> {
public:
    static constexpr unsigned int typeId = static_cast<unsigned int>(-365197003);
    explicit ActiveBinds(ObjectBase* parent);
    void SetNamingStyle(int style);
    void Update(ObjectUpdate& update) override;
private:
    struct BindItem { std::string name, key; };
    template<class T> void CollectBinds(std::vector<BindItem>& items, std::array<T, 256>& keys);
    std::string BuildName(ObjectBase* object);
    std::string ValueText(ObjectBase* object);
    BindSystem* bindings;
    hk::InputBase* input;
    Context* ui;
    int namingStyle = 0;
};

class ActiveBindsWindow : public Window {
public:
    explicit ActiveBindsWindow(Context* context);
private:
    std::unique_ptr<ActiveBinds> list;
};
} // namespace aw::ui
