#pragma once
namespace aw::csgo::mod::impl { class CommonUI; }
#include "../aw-ui-x86/tab.hpp"
#include "../aw-ui-x86/window.hpp"

namespace aw::csgo::ui {
class MainWindow : public aw::ui::Window {
    friend class aw::csgo::mod::impl::CommonUI;
public:
    explicit MainWindow(aw::ui::Context* context);
    ~MainWindow() override;
private:
    std::vector<std::unique_ptr<aw::ui::Tab>> tabs;
};
}
