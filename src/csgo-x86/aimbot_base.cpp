#include "aimbot_base.hpp"
#include "common_ui.hpp"
#include "esp_extender.hpp"
#include "replicated_gamestate.hpp"
#include "replicated_player.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-ui-x86/wnd_playerlist.hpp"

namespace aw::csgo::mod {
bool AimbotBase::IsValidTarget(sdk::CSPlayer* player, bool requireActive) {
    if (!player || player == sdk::GetLocalPlayer() || !player->IsAlive()) return false;
    if (requireActive) {
        if (player->networkable.vtable->isDormant(&player->networkable)) return false;
    } else if (g_entityExtender->GetDormantTime(player) > 2.0f) {
        return false;
    }
    if (player->Property<bool>(sdk::CSPlayer::__prop_HasGunGameImmunity) ||
        player->Property<unsigned char>(sdk::BaseEntity::__prop_GetMoveType) == 8) return false;

    auto* replica = g_replicatedState->GetPlayer(player);
    if (replica && g_replicatedState->GetServerTime() - replica->lastDeadServerTime < 10.0f) {
        if (player->Property<std::uint32_t>(sdk::BaseEntity::__prop_GetRenderColor) != 0xffffffffu ||
            player->Property<unsigned char>(sdk::BaseEntity::__prop_GetRenderFX)) return false;
        const auto mode = player->Property<unsigned char>(sdk::BaseEntity::__prop_GetRenderMode);
        if (mode != 0 && mode != 10) return false;
    }
    if (!g_menuPlayerList->IsForceTarget(player)) {
        auto* local = sdk::GetLocalPlayer();
        if (local && !local->IsEnemyTo(player)) return false;
    }
    return !g_menuPlayerList->IsFriendIgnoreTarget(player);
}
}
