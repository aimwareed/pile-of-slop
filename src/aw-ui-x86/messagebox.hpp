#pragma once
#include "button.hpp"
#include "window.hpp"
#include <map>

namespace aw::ui {
class MessageBox : public Window {
public:
    explicit MessageBox(Context* context);
    void AddButton(std::string_view text, std::string_view command);
    static void OnButtonCallback(Button* button);
    void Show();
    void UpdateWindow(WindowUpdate& frame) override;
private:
    std::vector<std::unique_ptr<Button>> buttons;
    std::map<Button*, std::string> commands;
};
} // namespace aw::ui
