#pragma once
#include "object.hpp"

namespace aw::ui {
class Radio : public Object<Radio> {
public:
    static constexpr unsigned int typeId = static_cast<unsigned int>(-1934535064);
    explicit Radio(ObjectBase* parent);
    int GetValue();
    void SetDefaultValue(int index);
    std::string Save() override;
    void Load(std::string_view text) override;
    void SetDefault() override;
    void Reset() override;
    void Update(ObjectUpdate& update) override;

    void SetOptions(const std::vector<std::string>& labels) { options = labels; }
    void SetDescriptions(const std::vector<std::string>& labels) { descriptions = labels; }
private:
    friend class ActiveBinds;
    void DrawOption(ObjectUpdate& update, int index, const Rect& box);
    void UpdateOptions(ObjectUpdate& update);
    int defaultValue = 0, value = 0;
    std::vector<float> hover, checkAmount;
    std::vector<std::string> options, descriptions;
};
} // namespace aw::ui
