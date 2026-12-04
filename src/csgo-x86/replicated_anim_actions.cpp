#include "replicated_animation.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include "../csgo-sdk-x86/netvarcompress.hpp"
#include "../csgo-hk-x86/weapon_events.hpp"
#include <algorithm>
#include <cmath>

namespace aw::csgo::mod {
namespace {
void advanceActionCycle(sdk::AnimationLayer* layer, float delta) {
    if (!layer || !(std::fabs(layer->playbackRate) > 0)) return;
    const float cycle = layer->cycle + layer->playbackRate * delta;
    layer->cycle = sdk::ClampCycle(cycle >= 1 ? 0.999f : cycle);
}
}

void ReplicatedAnimState::DoAnimationEvent(sdk::PlayerAnimEvent_t event, int) {
    if (!state || !state->IsValid()) return;
    UpdateActivityModifiers();
    weapon = player ? player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get() : nullptr;
    auto* item = reinterpret_cast<sdk::WeaponCSBase*>(weapon);
    auto play = [&](sdk::animstate_layer_t layer, int activity) {
        SetLayerSequence(layer, SelectSequenceFromActMods(sdk::Activity(activity)));
    };
    switch (static_cast<int>(event)) {
    case 17:
        AddActivityModifier("underhand");
        [[fallthrough]];
    case 0: case 7:
        if (event == 0 && item && item->GetItemDefinitionIndex() == 49) {
            play(sdk::WholeBody, 978);
            planting = true;
        } else play(sdk::WeaponAction, 961);
        break;
    case 1: play(sdk::WeaponAction, 962); break;
    case 2: case 3: play(sdk::WeaponAction, 963); break;
    case 4: play(sdk::WeaponAction, item && item->GetCSWpnData()->type == 5 ? 961 : 964); break;
    case 5: play(sdk::WeaponAction, 965); break;
    case 6: play(sdk::WeaponAction, 971); break;
    case 8:
        jumping = true;
        play(sdk::JumpOrFall, 985);
        break;
    case 9:
        if (!item || item->GetCSWpnData()->type != 4 || item->GetItemDefinitionIndex() == 27)
            play(sdk::WeaponAction, 967);
        break;
    case 10: case 11: case 12: play(sdk::WeaponAction, 958 + static_cast<int>(event)); break;
    case 13: planting = false; break;
    case 14:
        if (item && GetLayerActivity(sdk::WeaponAction) == sdk::Activity(972) && GetLayerCycle(sdk::WeaponAction) < 0.15f)
            deployRateLimited = true;
        else play(sdk::WeaponAction, 972);
        break;
    case 15: play(sdk::WeaponAction, 975); break;
    case 16: play(sdk::WeaponAction, 974); break;
    case 18: play(sdk::WeaponAction, 973); break;
    }
}

void ReplicatedAnimState::SetUpWeaponAction() {
    auto* action = layers.GetOverlay(sdk::WeaponAction, false);
    bool restarted = false;
    if (weapon && deployRateLimited && GetLayerActivity(sdk::WeaponAction) == sdk::Activity(972) &&
        action && action->cycle >= 0.15f) {
        deployRateLimited = false;
        SetLayerSequence(sdk::WeaponAction, SelectSequenceFromActMods(sdk::Activity(972)));
        SetLayerWeight(sdk::WeaponAction, 0);
        restarted = true;
    }

    const float actionWeight = GetLayerWeight(sdk::WeaponAction);
    const float oldRecrouch = GetLayerWeight(sdk::WeaponActionRecrouch);
    auto ensureRecrouch = [&] {
        auto* layer = layers.GetOverlay(sdk::WeaponActionRecrouch, false);
        if (!layer || layer->sequence <= 0)
            SetLayerSequence(sdk::WeaponActionRecrouch, sdk::LookupSequence(state->model, "recrouch_generic"));
    };
    float recrouch = 0;
    if (animSetVersion < 2) {
        if (duckAmount > 0 && actionWeight > 0 && !LayerSequenceHasActMod(sdk::WeaponAction, "crouch")) {
            ensureRecrouch();
            recrouch = actionWeight * duckAmount;
        }
    } else if (actionWeight > 0) {
        ensureRecrouch();
        if (LayerSequenceHasActMod(sdk::WeaponAction, "crouch")) {
            if (duckAmount < 1) recrouch = (1 - duckAmount) * actionWeight;
        } else if (duckAmount > 0) recrouch = duckAmount * actionWeight;
    } else if (oldRecrouch > 0) {
        recrouch = sdk::Approach(0, oldRecrouch, deltaTime * 4);
    }
    SetLayerWeight(sdk::WeaponActionRecrouch, recrouch);
    if (!restarted) {
        advanceActionCycle(action, deltaTime);
        const float previous = GetLayerWeight(sdk::WeaponAction);
        SetLayerWeight(sdk::WeaponAction, GetLayerIdealWeightFromSeqCycle(sdk::WeaponAction));
        SetLayerWeightRate(sdk::WeaponAction, previous);
    }
    if (action && weapon) {
        auto* world = static_cast<sdk::BaseAnimating*>(
            weapon->Property<sdk::BaseHandle>(sdk::BaseCombatWeapon::__prop_GetWeaponWorldModel).Get());
        if (world) {
            const bool active = action->dispatchTo > 0 && action->weight > 0;
            world->Property<int>(sdk::BaseAnimating::__prop_GetSequence) = active ? action->dispatchTo : 0;
            world->Property<float>(sdk::BaseAnimating::__prop_GetCycle) = active ? action->cycle : 0;
            world->Property<float>(world->__offset_GetPlaybackRate()) = active ? action->playbackRate : 0;
        }
    }
}

void ReplicatedAnimState::SetUpWholeBodyAction() {
    constexpr auto index = sdk::WholeBody;
    auto* layer = layers.GetOverlay(index, false);
    const float previous = GetLayerWeight(index);
    auto fade = [&](float speed) {
        if (previous > 0) {
            SetLayerWeight(index, sdk::Approach(0, previous, deltaTime * speed));
            SetLayerWeightRate(index, previous);
        }
    };
    if (state->team == 3 && state->defusing) {
        if (!defusing) {
            SetLayerSequence(index, SelectSequenceFromActMods(sdk::Activity(state->hasDefuser ? 959 : 958)));
            defusing = true;
        } else {
            advanceActionCycle(layer, deltaTime);
            SetLayerWeight(index, GetLayerIdealWeightFromSeqCycle(index));
            SetLayerWeightRate(index, previous);
        }
        return;
    }
    const auto activity = GetLayerActivity(index);
    if (activity == sdk::Activity(958) || activity == sdk::Activity(959)) {
        fade(8);
        defusing = false;
    } else if (activity == sdk::Activity(978)) {
        if (weapon && reinterpret_cast<sdk::EconEntity*>(weapon)->GetItemDefinitionIndex() != 49) planting = false;
        if (planting) {
            advanceActionCycle(layer, deltaTime);
            SetLayerWeight(index, sdk::Approach(GetLayerIdealWeightFromSeqCycle(index), previous, deltaTime * 1.2f));
            SetLayerWeightRate(index, previous);
            planting = !IsLayerSequenceCompleted(index);
        } else {
            fade(12);
        }
    } else {
        if (layer) layer->cycle = 0.999f;
        SetLayerWeight(index, 0);
        SetLayerWeightRate(index, 0);
    }
}

void ReplicatedAnimState::ProcessNetworkedLayers(ReplicatedAnimLayers& incoming, bool compareCompressed) {
    for (int i = 0; i < std::min(incoming.count, layers.count); ++i) {
        const auto& source = incoming.layers[i];
        auto& dest = layers.layers[i];
        auto copyInt = [&](int prop, int& current, int received) {
            if (!compareCompressed || sdk::NetVarCompressInt(g_animLayerProps.props[prop], current) != received)
                current = received;
        };
        auto copyFloat = [&](int prop, float& current, float received) {
            if (!compareCompressed || sdk::NetVarCompressFloat(g_animLayerProps.props[prop], current) != received)
                current = received;
        };
        copyInt(6, dest.order, source.order);
        copyInt(0, dest.sequence, source.sequence);
        copyFloat(3, dest.previousCycle, source.previousCycle);
        copyFloat(4, dest.weight, source.weight);
        copyFloat(5, dest.weightRate, source.weightRate);
        copyFloat(2, dest.playbackRate, source.playbackRate);
        copyFloat(1, dest.cycle, source.cycle);
    }
    if (auto* strafe = layers.GetOverlay(sdk::StrafeChange, false)) {
        strafeCycle = strafe->cycle;
        strafeWeight = strafe->weight;
    }
    if (auto* movement = layers.GetOverlay(sdk::Movement, false)) {
        primaryCycle = movement->cycle;
        moveWeight = groundBlend > 0 ? movement->weight / groundBlend : 0;
    }
}

void ReplicatedAnimState::OnAnimLayerNetworked(int index, sdk::RecvProxyData* data) {
    ReplicatedPlayerLock lock(state, player, 0, 0);
    if (!state || !state->IsValid() || data->prop->offset != offsetof(sdk::AnimationLayer, sequence)) return;
    if (index == sdk::JumpOrFall && state->model->SequenceActivity(data->intValue) == 985) jumping = true;
    if (index == sdk::WholeBody && state->model->SequenceActivity(data->intValue) == 978) planting = true;
}
} // namespace aw::csgo::mod
