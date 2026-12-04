#pragma once
#include "object.hpp"

namespace aw::ui {
class Keybox : public Object<Keybox> {
public:
    static constexpr unsigned int typeId = static_cast<unsigned int>(-1936082101);
    explicit Keybox(ObjectBase* parent);
    bool AllowVarHelper() override;
    std::string Save() override;
    void Load(std::string_view text) override;
    void Reset() override;
    void SetDefault() override;
    hk::Button GetValue() const { return value; }
    void SetValue(hk::Button key) { value = key; }
    void Update(ObjectUpdate& update) override;
private:
    friend class ActiveBinds;
    friend class AdvancedTab;
    bool capturing = false;
    float animation = 0;
    hk::Button value{}, defaultValue{};
};
} // namespace aw::ui
