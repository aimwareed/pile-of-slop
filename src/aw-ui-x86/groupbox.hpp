#pragma once
#include "object.hpp"

namespace aw::ui {
class Groupbox : public Object<Groupbox> {
public:
    static constexpr unsigned int typeId = static_cast<unsigned int>(-1241882518);
    explicit Groupbox(ObjectBase* parent);
    void SetFixedHeight(bool fixed) { fixedHeight = fixed; }
    bool AllowVarHelper() override;
    void Update(ObjectUpdate& update) override;
protected:
    void Draw(ObjectUpdate& update, Rect& box);
    bool fixedHeight = false, drawTitleLine = true;
};
} // namespace aw::ui
