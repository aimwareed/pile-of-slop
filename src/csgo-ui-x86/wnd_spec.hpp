#pragma once
#include "../aw-ui-x86/window.hpp"

namespace aw::csgo::ui {
class SpectatorWindow : public aw::ui::Window {
public:
    explicit SpectatorWindow(aw::ui::Context* context);
    ~SpectatorWindow() override;
    void Update(aw::ui::ObjectUpdate& update) override;
};
}
