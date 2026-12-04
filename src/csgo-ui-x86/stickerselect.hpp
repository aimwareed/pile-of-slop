#pragma once
#include "../aw-ui-x86/button.hpp"
#include "../aw-ui-x86/editbox.hpp"
#include "../aw-ui-x86/listbox.hpp"
#include <memory>

namespace aw::csgo::ui {
class StickerSelect : public aw::ui::Object<StickerSelect> {
public:
    static constexpr unsigned int typeId = 631695103;
    explicit StickerSelect(aw::ui::ObjectBase* parent);
    void Update(aw::ui::ObjectUpdate& update) override;
    void SetOptions(std::vector<std::string>& values);
    void SetStickerId(int id);
    int GetStickerId();
    bool IsStickerSet();
protected:
    void OnBtnCallback(bool set);
    static void SetBtnCallback(void* self);
    static void ResetBtnCallback(void* self);
private:
    std::vector<std::string> options;
    std::unique_ptr<aw::ui::Editbox> search;
    std::unique_ptr<aw::ui::Listbox> list;
    std::unique_ptr<aw::ui::Button> setButton, resetButton;
    std::string lastSearch;
    bool hasSticker = false;
    int stickerId = -1;
    bool open = false;
};
} // namespace aw::csgo::ui
