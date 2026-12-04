#include "inputbase.hpp"
#include "../aw-core-x86/modulemgrbase.hpp"

#include <cstring>

namespace aw::hk {

const char* InputBase::s_buttonName[256] = {
    "None", "Mouse1", "Mouse2", "Cancel", "Mouse3", "Mouse4", "Mouse5", "[7]",
    "Backspace", "Tab", "[10]", "[11]", "[12]", "Enter", "[14]", "[15]",
    "Shift", "Ctrl", "Alt", "[19]", "Capslock", "[21]", "[22]", "[23]",
    "[24]", "[25]", "[26]", "Escape", "[28]", "[29]", "[30]", "[31]",
    "Space", "Page Up", "Page Down", "End", "Home", "Left", "Up", "Right",
    "Down", "[41]", "[42]", "[43]", "[44]", "Insert", "Delete", "[47]",
    "0", "1", "2", "3", "4", "5", "6", "7",
    "8", "9", "[58]", "[59]", "[60]", "[61]", "[62]", "[63]",
    "[64]", "A", "B", "C", "D", "E", "F", "G",
    "H", "I", "J", "K", "L", "M", "N", "O",
    "P", "Q", "R", "S", "T", "U", "V", "W",
    "X", "Y", "Z", "Left Windows Key", "Right Windows Key", "Application Key", "[94]", "[95]",
    "Numpad 0", "Numpad 1", "Numpad 2", "Numpad 3", "Numpad 4", "Numpad 5", "Numpad 6", "Numpad 7",
    "Numpad 8", "Numpad 9", "Numpad Multiply", "Numpad Plus", "[108]", "Numpad Minus", "Numpad Decimal", "Numpad Divide",
    "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8",
    "F9", "F10", "F11", "F12", "[124]", "[125]", "[126]", "[127]",
    "[128]", "[129]", "[130]", "[131]", "[132]", "[133]", "[134]", "[135]",
    "[136]", "[137]", "[138]", "[139]", "[140]", "[141]", "[142]", "[143]",
    "Numlock", "Break", "[146]", "[147]", "[148]", "[149]", "[150]", "[151]",
    "[152]", "[153]", "[154]", "[155]", "[156]", "[157]", "[158]", "[159]",
    "[160]", "[161]", "Ctrl", "Ctrl", "Alt", "Alt", "[166]", "[167]",
    "[168]", "[169]", "[170]", "[171]", "M", "D", "C", "B",
    "P", "Q", "J", "G", "[180]", "[181]", "[182]", "F",
    "[184]", "[185]", ";", "=", ",", "-", ".", "/",
    "Grave", "[193]", "[194]", "[195]", "[196]", "[197]", "[198]", "[199]",
    "[200]", "[201]", "[202]", "[203]", "[204]", "[205]", "[206]", "[207]",
    "[208]", "[209]", "[210]", "[211]", "[212]", "[213]", "[214]", "[215]",
    "[216]", "[217]", "[218]", "[", "\\", "]", "[222]", "[223]",
    "[224]", "[225]", "\\", "[227]", "[228]", "[229]", "[230]", "[231]",
    "[232]", "[233]", "Right Windows Key", "[235]", "[236]", "[237]", "[238]", "[239]",
    "[240]", "Left Windows Key", "[242]", "[243]", "[244]", "[245]", "[246]", "[247]",
    "[248]", "Application Key", "[250]", "[251]", "[252]", "[253]", "Mouse Wheel Up", "Mouse Wheel Down"
};

Button InputBase::GetButton(const char* name) {
    for (uint16_t i = 1; i < 256; ++i) {
        if (_stricmp(s_buttonName[i], name) == 0) {
            return static_cast<Button>(i);
        }
    }
    return Button::None;
}

const char* InputBase::GetButtonName(Button button) {
    return s_buttonName[static_cast<uint16_t>(button)];
}

Button InputBase::GetLastButtonPressed() { return m_lastButtonPressed; }

void InputBase::GetMousePos(int* outX, int* outY) {
    *outX = m_mouseX;
    *outY = m_mouseY;
}

void InputBase::HandleButtonPressed(Button button, bool doubleClick) {
    const uint16_t idx = static_cast<uint16_t>(button);
    uint8_t state = static_cast<uint8_t>((m_buttonStates[idx] & 0xE8u) | FlagDown | FlagPressed);
    if (doubleClick) {
        state |= FlagDoubleClick;
    }
    m_buttonStates[idx] = state;
    m_lastButtonPressed = button;
}

void InputBase::HandleButtonReleased(Button button) {
    const uint16_t idx = static_cast<uint16_t>(button);
    m_buttonStates[idx] = static_cast<uint8_t>((m_buttonStates[idx] & 0xF4u) | FlagReleased | 0x01u);
}

void InputBase::HandleCharInput(char32_t codepoint) {
    m_charBuffer[m_charCount & 0x3FFu] = codepoint;
    ++m_charCount;
}

bool InputBase::IsButtonDoubleClicked(Button button) {
    return (m_buttonStates[static_cast<uint16_t>(button)] & FlagDoubleClick) != 0;
}

bool InputBase::IsButtonDown(Button button) {
    return (m_buttonStates[static_cast<uint16_t>(button)] & FlagDown) != 0;
}

bool InputBase::IsButtonDownFiltered(Button button) {
    return !IsFiltered() && IsButtonDown(button);
}

bool InputBase::IsButtonPressed(Button button) {
    return (m_buttonStates[static_cast<uint16_t>(button)] & FlagPressed) != 0;
}

bool InputBase::IsButtonPressedFiltered(Button button) {
    return !IsFiltered() && IsButtonPressed(button);
}

bool InputBase::IsButtonReleased(Button button) {
    return (m_buttonStates[static_cast<uint16_t>(button)] & FlagReleased) != 0;
}

bool InputBase::IsFiltered() {
    return false;
}

void InputBase::OnBeginFrame(gfx::RenderStart&) {
    UpdateMousePos();
}

void InputBase::OnEndFrame(gfx::RenderFinish&) {
    for (int i = 0; i < 256; ++i) {
        m_buttonStates[i] &= static_cast<uint8_t>(~(FlagPressed | FlagReleased | FlagDoubleClick));
    }
    m_scrollDelta = 0.0f;
    if (!m_keepCharBuffer) {
        m_charCount = 0;
    }
}

void InputBase::OnInit(CommonInit&) {
    if (ModuleMgr* modMgr = GetModuleMgr()) {
        m_uiContext = modMgr->FindModule<ui::Context>();
    }
}

void InputBase::OnRenderStart(gfx::RenderStart& frame) {
    OnBeginFrame(frame);
}

void InputBase::OnRenderFinish(gfx::RenderFinish& frame) {
    OnEndFrame(frame);
}

bool InputBase::ShouldBlockInput() {
    return m_uiContext && m_uiContext->IsActive();
}

void InputBase::UpdateMousePos() {}

} // namespace aw::hk
