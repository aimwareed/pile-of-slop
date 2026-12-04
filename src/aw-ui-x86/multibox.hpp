#pragma once
#include "object.hpp"

namespace aw::ui {
class Multibox : public Object<Multibox> {
public:
    static constexpr unsigned int typeId = 1156345171;
    explicit Multibox(ObjectBase* parent);
    bool AllowVarHelper() override;
    void Update(ObjectUpdate& update) override;
private:
    bool open = false;
    float openAmount = 0, hover = 0;
};
} // namespace aw::ui
