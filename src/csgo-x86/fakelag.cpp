#include "fakelag.hpp"
#include "common_modules.hpp"
#include "predictionstate.hpp"
#include "serverstate.hpp"
#include "tracehitchance.hpp"
#include "../aw-core-x86/crc32.hpp"
#include "../aw-core-x86/thread.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/keybox.hpp"
#include "../aw-ui-x86/slider.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <cstddef>
#include <intrin.h>
#include <new>

namespace aw {
template<> csgo::mod::FakeLag* ModuleWithFactory<csgo::mod::FakeLag>::CreateModule() {
    return new (std::nothrow) csgo::mod::impl::FakeLag();
}
}

namespace aw::csgo::mod {
FakeLag* g_fakelag;

namespace impl {
FakeLag::FakeLag() : random((RegisterCallbacks(), SimpleRandomBase64{})) {}

void FakeLag::RegisterCallbacks() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, -1, CallbackFlags::Default, &FakeLag::OnPostMove);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &FakeLag::OnFinishMove);
    system->RegisterCallback(this, 1, CallbackFlags::Default, &FakeLag::OnServerStateRequest);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &FakeLag::OnEnemyAttackRequest);
}

bool FakeLag::IsActive() {
    if (!g_menuMisc->IsMasterEnabled()) return false;
    auto& settings = *g_menuMiscEnhancement;
    if (!settings.lagEnabled->GetValue()) return false;
    const auto key = settings.lagKey->GetValue();
    if (key != aw::hk::Button::None && !g_input->IsButtonDownFiltered(key)) return false;
    auto* player = sdk::GetLocalPlayer();
    if (!player) return false;
    auto speedSquared = [&] {
        return player->Property<Vector3>(player->__offset_GetAbsVelocity()).LengthSqr();
    };
    if (settings.standing->GetValue() && player->IsOnGround() && speedSquared() < 4.0f) return true;
    if (settings.moving->GetValue() && player->IsOnGround() && speedSquared() >= 4.0f) return true;
    return settings.inAir->GetValue() && !player->IsOnGround();
}

void FakeLag::OnEnemyAttackRequest(EnemyAttackCheckRequest& event) {
    if (IsActive() && g_menuMiscEnhancement->peek->GetValue()) event.requested = true;
}

void FakeLag::OnFinishMove(LocalFinishMove& move) {
    if (move.sendPacket) lastSentOrigin = move.player->vtable->getAbsOrigin(move.player);
}

void FakeLag::OnPostMove(LocalPostMove& move) {
    if (!sdk::IsLocalPlayerAlive() || !checkDistance) return;
    const auto& origin = move.player->vtable->getAbsOrigin(move.player);
    Vector3 delta{origin.x - lastSentOrigin.x, origin.y - lastSentOrigin.y, origin.z - lastSentOrigin.z};
    if (delta.LengthSqr() > 65.0f * 65.0f) {
        g_serverState->GetRequestData()->choke.Max(0);
        g_serverState->ProcessCreateMoveRequests(move);
    }
    checkDistance = false;
}

void FakeLag::OnServerStateRequest(ServerStateEarlyRequest& event) {
    checkDistance = false;
    if (!sdk::IsLocalPlayerAlive() || (g_ragebot->IsActive(nullptr) && g_ragebot->IsCustomFireMode()) ||
        !IsActive()) return;

    auto& requests = *g_serverState->GetRequestData();
    if (event.move.command->weaponSelect) {
        requests.choke.Max(0);
        return;
    }
    auto* engine = sdk::EngineClient::Get();
    if (engine->vtable->querySlot224(engine)) {
        requests.choke.Max(3);
        return;
    }
    auto& settings = *g_menuMiscEnhancement;
    if (requests.processingTicks.IsSet() ||
        (settings.peek->GetValue() && g_predictionState->GetPotentialEnemyAttacks().empty())) return;

    const int pattern = settings.pattern->GetValue();
    switch (pattern) {
        case 0: // Normal
        case 1: // Adaptive
            requests.choke.Min(static_cast<int>(settings.factor->GetValue()) - 1);
            checkDistance = pattern == 1;
            break;
        case 2: // Random
            if (g_serverState->GetCommandMask().GetChokedCmds() >= randomTarget - 1) {
                struct Seed {
                    std::uint64_t randomValue, time;
                    std::uint16_t processID, threadID;
                };
                const Seed seed{random.Rand64(), __rdtsc(), static_cast<std::uint16_t>(ThreadProcessId()),
                                static_cast<std::uint16_t>(ThreadCurrentId())};
                constexpr unsigned length = offsetof(Seed, threadID) + sizeof(seed.threadID);
                static_assert(length == 20);
                randomTarget = Crc32(&seed, length) % g_serverState->GetMaxUserCmdProcessTicks() + 1;
            }
            requests.choke.Min(randomTarget);
            break;
        case 3: { // Switch
            const int ticks = static_cast<int>(settings.factor->GetValue()) - 1;
            if (event.move.command->commandNumber % (ticks * 2) < ticks) requests.choke.Min(ticks);
            break;
        }
    }
}
}
}
