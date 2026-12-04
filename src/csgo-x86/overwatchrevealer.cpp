#include "overwatchrevealer.hpp"
#include "common_ui.hpp"
#include "../aw-core-x86/findpattern.hpp"
#include "../csgo-hk-x86/demoplayer.hpp"
#include "../csgo-sdk-x86/sdk.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <new>

namespace {
constexpr unsigned char playbackPattern1[] = {
    0x85, 0xc0, 0x74, 0x00, 0x80, 0x78, 0x10, 0x00, 0x75, 0x00, 0x81, 0x64,
    0x24, 0x00, 0xff, 0xff, 0x0f, 0xff,
};
constexpr unsigned char playbackMask1[] = {
    0xff, 0xff, 0xff, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0xff, 0xff,
    0xff, 0x00, 0xff, 0xff, 0xff, 0xff,
};
constexpr unsigned char playbackPattern2[] = {
    0x85, 0xc0, 0x0f, 0x84, 0x00, 0x00, 0x00, 0x00, 0x80, 0x78, 0x10, 0x00,
    0x0f, 0x84,
};
constexpr unsigned char playbackMask2[] = {
    0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff,
};
constexpr unsigned char playbackPattern3[] = {
    0x85, 0xc0, 0x74, 0x06, 0x80, 0x78, 0x10, 0x00, 0x75, 0x0d, 0x8b, 0x84,
    0xbe, 0xbc, 0x37, 0x00, 0x00,
};
constexpr unsigned char playbackMask3[] = {
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff,
};
constexpr unsigned char playbackPattern4[] = {
    0x85, 0xc0, 0x74, 0x00, 0x80, 0x78, 0x10, 0x00, 0x74, 0x00, 0x0f, 0x57,
    0xc0,
};
constexpr unsigned char playbackMask4[] = {
    0xff, 0xff, 0xff, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0xff, 0xff,
    0xff,
};
constexpr unsigned char playbackPattern5[] = {
    0x85, 0xc0, 0x74, 0x00, 0x8a, 0x40, 0x10, 0x88, 0x44, 0x24, 0x0f,
};
constexpr unsigned char playbackMask5[] = {
    0xff, 0xff, 0xff, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
};

static_assert(sizeof(playbackPattern1) == sizeof(playbackMask1));
static_assert(sizeof(playbackPattern2) == sizeof(playbackMask2));
static_assert(sizeof(playbackPattern3) == sizeof(playbackMask3));
static_assert(sizeof(playbackPattern4) == sizeof(playbackMask4));
static_assert(sizeof(playbackPattern5) == sizeof(playbackMask5));
}

namespace aw::csgo::mod::impl {
class OverwatchRevealer : public mod::OverwatchRevealer {
public:
    OverwatchRevealer() {
        auto* system = static_cast<ModuleSystem*>(mgr);
        system->RegisterCallback(this, 0, CallbackFlags::Default, &OverwatchRevealer::OnInit);
        system->RegisterCallback(this, -1, CallbackFlags::Default, &OverwatchRevealer::OnReadPacket);
        system->RegisterCallback(this, 1, CallbackFlags::Default, &OverwatchRevealer::OnGetDemoPlaybackParameters);
    }
protected:
    void OnInit(CommonInit&);
    void OnReadPacket(hk::ReadPacket&);
    void OnGetDemoPlaybackParameters(hk::GetDemoPlaybackParameters&);
private:
    unsigned int field8 = 0;
    const void* playbackCallers[5]{};
    unsigned int field32 = 0;
};
#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(OverwatchRevealer) == 36);
#endif

void OverwatchRevealer::OnReadPacket(hk::ReadPacket& event) {
    if (!g_menuMisc->IsMasterEnabled() || !g_menuMiscGeneral->revealPlayers->GetValue()) return;
    auto* parameters = event.player->vtable->getDemoPlaybackParameters(event.player);
    if (parameters) parameters->anonymousPlayerIdentity = true;
}

void OverwatchRevealer::OnInit(CommonInit&) {
    playbackCallers[0] = reinterpret_cast<const void*>(FindPattern(
        sdk::clientdll.textStart, sdk::clientdll.textSize,
        playbackPattern1, playbackMask1,
        static_cast<unsigned int>(sizeof(playbackPattern1)), true));
    playbackCallers[1] = reinterpret_cast<const void*>(FindPattern(
        sdk::clientdll.textStart, sdk::clientdll.textSize,
        playbackPattern2, playbackMask2,
        static_cast<unsigned int>(sizeof(playbackPattern2)), true));
    playbackCallers[2] = reinterpret_cast<const void*>(FindPattern(
        sdk::clientdll.textStart, sdk::clientdll.textSize,
        playbackPattern3, playbackMask3,
        static_cast<unsigned int>(sizeof(playbackPattern3)), true));
    playbackCallers[3] = reinterpret_cast<const void*>(FindPattern(
        sdk::clientdll.textStart, sdk::clientdll.textSize,
        playbackPattern4, playbackMask4,
        static_cast<unsigned int>(sizeof(playbackPattern4)), true));
    playbackCallers[4] = reinterpret_cast<const void*>(FindPattern(
        sdk::clientdll.textStart, sdk::clientdll.textSize,
        playbackPattern5, playbackMask5,
        static_cast<unsigned int>(sizeof(playbackPattern5)), true));
}

void OverwatchRevealer::OnGetDemoPlaybackParameters(hk::GetDemoPlaybackParameters& event) {
    if (!g_menuMisc->IsMasterEnabled() || !g_menuMiscGeneral->revealPlayers->GetValue()) return;
    auto* parameters = event.parameters;
    if (!parameters) return;
    parameters->anonymousPlayerIdentity =
        event.caller != playbackCallers[0] &&
        event.caller != playbackCallers[1] &&
        event.caller != playbackCallers[2] &&
        event.caller != playbackCallers[3] &&
        event.caller != playbackCallers[4];
}
}

namespace aw {
template<> csgo::mod::OverwatchRevealer* ModuleWithFactory<csgo::mod::OverwatchRevealer>::CreateModule() {
    return new (std::nothrow) csgo::mod::impl::OverwatchRevealer();
}
}
