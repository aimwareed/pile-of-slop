#include "customgamestate.hpp"
#include "common_ui.hpp"
#include "localmove.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../csgo-hk-x86/netmessage.hpp"
#include "../csgo-hk-x86/replication_events.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/sdk.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <new>

namespace aw::csgo::mod::impl {
class CustomGameState : public mod::CustomGameState {
public:
    CustomGameState();
private:
    void OnRenderFrame(gfx::RenderFrame&);
    void OnProcessPacket(hk::ProcessPacket&);
    void OnSendNetMsg(hk::SendNetMsg&);
    void OnPreMove(LocalPreMove&);
    int field8 = 0;
};

CustomGameState::CustomGameState() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &CustomGameState::OnRenderFrame);
    system->RegisterCallback(this, 1, CallbackFlags::Default, &CustomGameState::OnProcessPacket);
    system->RegisterCallback(this, -1, CallbackFlags::Default, &CustomGameState::OnSendNetMsg);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &CustomGameState::OnPreMove);
}

void CustomGameState::OnRenderFrame(gfx::RenderFrame&) {
    if (!g_menuMisc->IsMasterEnabled() || !g_menuMiscGeneral->autoAccept->GetValue()) return;
    auto* engine = sdk::EngineClient::Get();
    if (engine->vtable->isInGame(engine)) return;
    auto* reservation = sdk::GetServerConfirmedReservationCheck();
    if (reservation && reservation->field132 == 0 && reservation->field140 == 1)
        sdk::IsReady("");
}

void CustomGameState::OnProcessPacket(hk::ProcessPacket&) {
    auto* state = sdk::GetClientState();
    if (!state) return;
    auto* event = state->PendingEvents();
    if (!event) return;
    for (; event; event = event->next) {
        if (event->classId) event->fireDelay = 0;
    }
    auto* engine = sdk::EngineClient::Get();
    engine->vtable->fireEvents(engine);
}

void CustomGameState::OnSendNetMsg(hk::SendNetMsg& event) {
    if (!g_menuMisc->IsMasterEnabled() || !g_menuMiscGeneral->autoAccept->GetValue()) return;
    if (event.message->vtable->getType(event.message) != 14) return;
    event.result = true;
    event.send = true;
}

void CustomGameState::OnPreMove(LocalPreMove& move) {
    if (!g_menuMisc->IsMasterEnabled() || !g_menuMiscGeneral->showRanks->GetValue()) return;
    constexpr int scoreboard = 1 << 16;
    if (!(move.command->buttons & scoreboard)) return;
    static float nextReveal;
    const float now = sdk::GlobalVars::Client().realtime;
    if (now > nextReveal) {
        nextReveal = now + 2.0f;
        int payload[3]{};
        sdk::RevealCompetitiveRanks(payload);
    }
}
}

namespace aw {
template<> csgo::mod::CustomGameState* ModuleWithFactory<csgo::mod::CustomGameState>::CreateModule() {
    return new (std::nothrow) csgo::mod::impl::CustomGameState();
}
}
