#include "appearance.hpp"
#include "clientservernetinfo.hpp"
#include "common_modules.hpp"
#include "../aw-core-x86/perftimer.hpp"
#include "../aw-core-x86/simplerandom.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/keybox.hpp"
#include "../csgo-hk-x86/createmove.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/playerinfo.hpp"
#include "../csgo-sdk-x86/sdk.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <new>
#include <cstring>
#include <string>
#include <vector>

namespace aw {
template<> csgo::mod::Appearance* ModuleWithFactory<csgo::mod::Appearance>::CreateModule() {
    return new (std::nothrow) csgo::mod::impl::Appearance();
}
}

namespace aw::csgo::mod::impl {
Appearance::Appearance() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Appearance::OnFrame);
    system->RegisterCallback(this, 1, CallbackFlags::Default, &Appearance::OnConnectionStart);
    system->RegisterCallback(this, 100, CallbackFlags::Default, &Appearance::OnCreateMove);
}

void Appearance::OnConnectionStart(hk::ConnectionStart&) {
    invisibleName = nameInitialized = false;
}

void Appearance::SetDisplayName(const char* value) {
    // InitPointers supplies this flag in the original; its lookup is still open.
    if (sdk::g_bPreventRent) *sdk::g_bPreventRent = true;
    sdk::name->SetValue(value);
}

void Appearance::OnFrame(gfx::RenderFrame&) {
    if (!g_menuMisc->IsMasterEnabled()) return;
    auto* player = sdk::GetLocalPlayer();
    if (!player) return;

    const double now = GetGlobalTimer().GetElapsedSeconds();
    if (!g_menuMiscEnhancement->chatSpam->GetValue()) {
        nextChatTime = now;
    } else if (now >= nextChatTime) {
        nextChatTime = now + 10.0;
        auto* engine = sdk::EngineClient::Get();
        engine->vtable->clientCmd(engine, "say www.AIMWARE.pl | Free CS:GO Cheat");
    }

    if (g_input->IsButtonPressedFiltered(g_menuMiscEnhancement->stealName->GetValue())) {
        if (nameInitialized) {
            auto& networkable = player->networkable;
            SelectPlayerName(networkable.vtable->entityIndex(&networkable));
        } else {
            SetDisplayName("\n\xad\xad\xad");
            nameInitialized = true;
        }
    }
    if (g_menuMiscEnhancement->invisibleName->GetValue()) {
        if (!invisibleName) {
            SetDisplayName("\n");
            invisibleName = true;
        }
    } else {
        invisibleName = false;
    }
}

void Appearance::SelectPlayerName(int localIndex) {
    std::vector<int> candidates;
    sdk::PlayerInfo info{};
    auto* engine = sdk::EngineClient::Get();
    for (int index = 1; index <= sdk::GlobalVars::Client().maxClients; ++index) {
        if (index == localIndex || index == lastNameIndex) continue;
        if (!engine->vtable->getPlayerInfo(engine, index, &info) || info.ishltv) continue;
        if (!sdk::IsHostingLan() && info.fakeplayer) continue;
        if (std::strlen(info.name) <= 124) candidates.push_back(index);
    }
    if (candidates.empty()) return;
    SimpleRandomBase32 random;
    lastNameIndex = candidates[random.Rand15() % candidates.size()];
    engine->vtable->getPlayerInfo(engine, lastNameIndex, &info);
    std::string name(info.name);
    name.push_back(' ');
    SetDisplayName(name.c_str());
}

void Appearance::OnCreateMove(hk::CreateMove&) {
    const bool enabled = g_menuMisc->IsMasterEnabled() && g_menuMiscEnhancement->clanTag->GetValue();
    if (clanTagEnabled != enabled) {
        clanTagEnabled = enabled;
        if (!enabled) sdk::SendClanTag("", "");
    }
    if (!enabled) return;
    constexpr char tag[] = "AIMWARE.pl     ";
    constexpr int length = sizeof(tag) - 1;
    const int ticksPerSecond = static_cast<int>(1.0f / sdk::GlobalVars::Client().interval_per_tick);
    const int tick = sdk::GetClientState()->clientTick + g_networkInfo->GetLatencyTicks(LatencyType::Measured);
    const int frame = (tick / (ticksPerSecond / 2)) % length;
    if (frame == clanTagFrame) return;
    clanTagFrame = frame;
    char rotated[sizeof(tag)]{};
    for (int i = 0; i < length; ++i) rotated[i] = tag[(i + frame + length) % length];
    sdk::SendClanTag(rotated, rotated);
}
}
