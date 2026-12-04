#include "preservekillfeed.hpp"
#include "common_ui.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../csgo-hk-x86/gameevent.hpp"
#include "../csgo-sdk-x86/hud.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include <cstdint>

namespace aw {
template<> csgo::mod::PreserveKillfeed* ModuleWithFactory<csgo::mod::PreserveKillfeed>::CreateModule() {
    return new csgo::mod::impl::PreserveKillfeed();
}
}
namespace aw::csgo::mod::impl {
namespace {
struct DeathNotice { char fields0[80]; float lifetime; };
}
PreserveKillfeed::PreserveKillfeed() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &PreserveKillfeed::OnRender);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &PreserveKillfeed::OnGameEvent);
}
void* PreserveKillfeed::GetHudDeathNotice() {
    auto* element = sdk::findDeathNoticeElement(sdk::deathNoticeHud, "CCSGO_HudDeathNotice");
    return reinterpret_cast<std::uintptr_t>(element) == 20 ? nullptr : element;
}
void PreserveKillfeed::OnGameEvent(hk::GameEvent& event) {
    if (event.nameHash != 0x490a4176) return; // round_start
    if (auto* notice = static_cast<DeathNotice*>(GetHudDeathNotice())) {
        if (sdk::clearDeathNotices) sdk::clearDeathNotices(reinterpret_cast<char*>(notice) - 20);
        notice->lifetime = g_menuVisualsOther->preserveKillfeed->GetValue() ? 1337.0f : 1.5f;
    }
}
void PreserveKillfeed::OnRender(gfx::RenderFrame&) {
    const bool value = g_menuVisualsOther->preserveKillfeed->GetValue();
    if (value == enabled) return;
    enabled = value;
    if (auto* notice = static_cast<DeathNotice*>(GetHudDeathNotice()))
        notice->lifetime = value ? 1337.0f : 1.5f;
}
}
