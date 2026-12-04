#include "localplayer.hpp"
#include "cheatsecurity.hpp"
#include "replicated_gamestate.hpp"
#include "../aw-core-x86/perftimer.hpp"
#include "../csgo-hk-x86/createmove.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/sdk.hpp"
#include <new>

namespace aw {
template<> csgo::mod::LocalPlayer* ModuleWithFactory<csgo::mod::LocalPlayer>::CreateModule() {
    return new (std::nothrow) csgo::mod::impl::LocalPlayer();
}
}

namespace aw::csgo::mod::impl {
LocalPlayer::LocalPlayer() {
    static_cast<ModuleSystem*>(mgr)->RegisterCallback(this, 0, CallbackFlags::Default, &LocalPlayer::OnCreateMove);
}

float LocalPlayer::GetFrameTime() { return frameTime; }

void LocalPlayer::OnCreateMove(hk::CreateMove& event) {
    auto* engine = sdk::EngineClient::Get();
    if (engine->vtable->isPlayingDemo(engine) ||
        sdk::GetClientState()->CommandField(sdk::BaseClientState::m_nDeltaTick) <= 0 ||
        !event.command->commandNumber) return;
    auto* player = sdk::GetLocalPlayer();
    if (!player || !player->GetStudioHdr() || !g_replicatedState->GetLocalPlayer()) return;

    static_assert(sizeof(sdk::GlobalVars) == 64);
    const auto saved = sdk::GlobalVars::Client();
    PerfTimer timer;
    RunMoveCallbacks(event, player);
    frameTime = static_cast<float>(timer.GetElapsedSeconds());
    sdk::GlobalVars::Client() = saved;
    event.result = false;
}

void LocalPlayer::RunMoveCallbacks(hk::CreateMove& event, sdk::CSPlayer* player) {
    auto* system = static_cast<ModuleSystem*>(mgr);
    auto& cmd = *event.command;
    sdk::UserCmd input(cmd);
    cmd.randomSeed = sdk::MD5_PseudoRandom(cmd.commandNumber) & 0x7fffffff;

    LocalPreMove pre{};
    pre.player = player;
    pre.command = &cmd;
    pre.commandNumber = cmd.commandNumber;
    pre.input = &input;
    pre.inputAngles = pre.moveAngles = input.viewAngles;
    pre.sendPacket = *event.sendPacket;
    system->RunCallbacks(pre);

    LocalPostMove post{};
    static_cast<LocalMoveBase&>(post) = pre;
    system->RunCallbacks(post);

    LocalFinishMove finish{};
    static_cast<LocalMoveBase&>(finish) = post;
    finish.isFiring = post.IsFiring();
    finish.canAttack = post.canAttack;
    finish.primaryReady = post.primaryReady;
    finish.secondaryReady = post.secondaryReady;
    finish.fired = post.fired;
    finish.nextAttackTime = post.nextAttackTime;
    finish.eyePosition = post.eyePosition;
    system->RunCallbacks(finish);
    FinalizeMove(finish, event);
}

void LocalPlayer::FinalizeMove(LocalFinishMove& finish, hk::CreateMove& event) {
    *event.sendPacket = finish.sendPacket;
    if (finish.burstMove) *event.field24 -= 5;
    if (finish.restorePreMove)
        event.command->tickCount = g_cheatSecurity->GetFreezeTickCount(event.command->tickCount);
}
}
