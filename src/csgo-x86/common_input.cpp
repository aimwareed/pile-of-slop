#include "common_modules.hpp"
#include "../csgo-sdk-x86/gamewindow.hpp"
#include "../csgo-sdk-x86/hud.hpp"
#include "../csgo-sdk-x86/interface.hpp"

namespace aw::csgo::sdk {
GameConsole* GameConsole::s_ptr = GameConsole::GetDynamic();
GameConsole* GameConsole::Get() { return s_ptr; }
GameConsole* GameConsole::GetDynamic() {
    return static_cast<GameConsole*>(GetModuleInterface(0xc9f4e76b, 0xfb2433b6));
}
}

namespace aw::csgo::mod {
CommonInput::CommonInput() {
    GetModuleSystem()->RegisterCallback(this, 0, CallbackFlags::Default, &CommonInput::OnInit);
}
void CommonInput::OnInit(CommonInit&) {
    g_gameInput->SetWindowHandle(sdk::GetGameWindow());
}

bool GameInput::IsFiltered() {
    if (!filterCached) {
        filtered = context->ShouldPreventGameInput();
        if (auto* chat = sdk::FindHudElement("CCSGO_HudChat")) {
            struct PanelTable {
                void* slots0to1[2];
                bool (__thiscall *isOpen)(void*);
            };
            auto* panel = reinterpret_cast<PanelTable**>(reinterpret_cast<char*>(chat) + 68);
            if ((*panel)->isOpen(panel)) filtered = true;
        }
        if (auto* console = sdk::GameConsole::Get(); console && console->vtable->isVisible(console)) filtered = true;
        filterCached = true;
    }
    return filtered;
}
void GameInput::OnEndFrame(gfx::RenderFinish& frame) {
    InputBase::OnEndFrame(frame);
    filterCached = false;
}
}
