#pragma once

#include "../aw-core-x86/typedobject.hpp"
#include "hk_fwd.hpp"

#include <cstdint>

namespace aw::ui::component { class TextEdit; }
namespace aw::hk {

enum class Button : uint16_t {
    None = 0,
    Mouse1 = 1,
    Mouse2 = 2,
    Cancel = 3,
    Mouse3 = 4,
    Mouse4 = 5,
    Mouse5 = 6,
    MouseWheelUp = 254,
    MouseWheelDown = 255
};

class InputBase : public ModuleBaseImpl<InputBase, TypedObject<InputBase, ModuleBase>> {
public:
    virtual ~InputBase() = default;
    virtual void OnBeginFrame(gfx::RenderStart& frame);
    virtual void OnEndFrame(gfx::RenderFinish& frame);
    virtual bool IsFiltered();
    virtual void UpdateMousePos();

    Button GetButton(const char* name);
    const char* GetButtonName(Button button);
    Button GetLastButtonPressed();
    float GetScrollDelta() const { return m_scrollDelta; }
    void ClearCharacterBuffer() { m_charCount = 0; }
    void GetMousePos(int* outX, int* outY);
    void SetLastButtonPressed(Button button) { m_lastButtonPressed = button; }

    bool IsButtonDoubleClicked(Button button);
    bool IsButtonDown(Button button);
    bool IsButtonDownFiltered(Button button);
    bool IsButtonPressed(Button button);
    bool IsButtonPressedFiltered(Button button);
    bool IsButtonReleased(Button button);

    void OnInit(CommonInit& init);
    void OnRenderStart(gfx::RenderStart& frame);
    void OnRenderFinish(gfx::RenderFinish& frame);
    bool ShouldBlockInput();

protected:
    void HandleButtonPressed(Button button, bool doubleClick);
    void HandleButtonReleased(Button button);
    void HandleCharInput(char32_t codepoint);

    enum : uint8_t {
        FlagDown = 0x02,
        FlagPressed = 0x04,
        FlagReleased = 0x08,
        FlagDoubleClick = 0x10
    };

    uint8_t m_pad[3]{};                  // +0x08..+0x0A
    uint8_t m_buttonStates[256]{};       // +0x0B..+0x10A
    Button m_lastButtonPressed = Button::None; // +0x10C (268)
    uint16_t m_pad2 = 0;                 // +0x10E
    char32_t m_charBuffer[1024]{};       // +0x110 (272)
    uint32_t m_charCount = 0;            // +0x1110 (1092*4)
    ui::Context* m_uiContext = nullptr;  // +0x1114 (1093*4)
    float m_scrollDelta = 0.0f;          // +0x1118 (1094*4)
    int m_mouseX = 0;                    // +0x111C (1095*4)
    int m_mouseY = 0;                    // +0x1120 (1096*4)
    bool m_keepCharBuffer = false;       // +0x1124 (4388)
private:
    friend class aw::ui::component::TextEdit;
    friend class aw::ui::Context;
    static const char* s_buttonName[256];
};

} // namespace aw::hk

namespace aw {
template<> hk::InputBase* ModuleWithFactory<hk::InputBase>::CreateModule();
}
