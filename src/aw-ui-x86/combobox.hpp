#pragma once
namespace aw::csgo::ui { class VisualsSkins; }
#include "object.hpp"
#include "scroll.hpp"

namespace aw::ui {
template<class T, void (T::*method)()>
void ComboboxThunk(void* owner) {
    (static_cast<T*>(owner)->*method)();
}

class Combobox : public Object<Combobox> {
public:
    static constexpr unsigned int typeId = static_cast<unsigned>(-887306229);
    explicit Combobox(ObjectBase* parent);
    void Update(ObjectUpdate& update) override;
    std::string Save() override;
    void Load(std::string_view text) override;
    void SetDefault() override;
    void Reset() override;
    int GetValue();
    bool IsOpen() const { return open; }
    const std::string& GetSelectedOption() const { return options[value]; }
    void SetValue(int index);
    void SetDefaultValue(int index);
    void SetOptions(const std::vector<std::string>& values);
    int GetOptionsCount() { return options.size(); }
private:
    friend class aw::csgo::ui::VisualsSkins;
    friend class ActiveBinds;
    friend class AdvancedTab;
    friend class component::WindowSearch;
    bool open = false;
    float openAmount = 0, hover = 0;
    int defaultValue = 0, value = 0;
    std::vector<std::string> options;
    std::vector<float> optionAnimation;
    void (*onChange)(void*) = nullptr;
    void* callbackArgument;
    component::Scroll scroll;
};
#if defined(_MSC_VER) && defined(_M_IX86) && _ITERATOR_DEBUG_LEVEL == 0
static_assert(sizeof(Combobox) == 264);
#endif
} // namespace aw::ui
