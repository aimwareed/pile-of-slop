#include "sdk_cvars.hpp"
#include "sdk.hpp"
#include "../aw-core-x86/simplerandom.hpp"
#include <cstring>

namespace aw::csgo::sdk {
ConCommandBaseRef* ConCommandBaseRef::s_refs;

// Original CRT initializer order.
ConVarRef cl_interp{0x3f8a4693};
ConVarRef cl_updaterate{0xdc39cbaf};
ConVarRef cl_interp_ratio{0x97ca6915};
ConVarRef cl_lagcompensation{0x6689c095};
ConVarRef cl_forwardspeed{0x53a8a512};
ConVarRef cl_sidespeed{0xde861ad9};
ConVarRef cl_clock_correction{0xe8d6dbeb};
ConCommandRef cl_fullupdate{0xfe2b0d6a};
ConVarRef cl_drawhud_force_radar{0x6408b1b1};
ConVarRef sv_max_usercmd_future_ticks{0xf823efa4};
ConVarRef sv_maxusrcmdprocessticks{0x5c79057b};
ConVarRef sv_max_dropped_packets_to_process{0xfcb1e151};
ConVarRef sv_clockcorrection_msecs{0x507f9f70};
ConVarRef sv_maxunlag{0xdf93f027};
ConVarRef sv_gravity{0x363af701};
ConVarRef sv_accelerate{0x24169a32};
ConVarRef sv_airaccelerate{0x839142f7};
ConVarRef sv_stopspeed{0x28658842};
ConVarRef sv_friction{0x2dd53904};
ConVarRef sv_stepsize{0x176c197d};
ConVarRef sv_client_min_interp_ratio{0x722a39f1};
ConVarRef sv_client_max_interp_ratio{0x23d382ac};
ConVarRef sv_minupdaterate{0x17c05fda};
ConVarRef sv_maxupdaterate{0x578f27ac};
ConVarRef sv_noclipspeed{0xfa76e37};
ConVarRef sv_specspeed{0x8d1da9c3};
ConVarRef sv_air_max_wishspeed{0x7a520bda};
ConVarRef sv_cheats{0x701591dd};
ConVarRef sv_staminamax{0x863e863f};
ConVarRef sv_staminarecoveryrate{0xdf90be5b};
ConVarRef sv_jump_impulse{0x9e795657};
ConVarRef sv_skyname{0xc55d1b53};
ConVarRef sv_clip_penetration_traces_to_players{0xd91e1b5d};
ConVarRef view_recoil_tracking{0x3ff35e51};
ConVarRef viewmodel_fov{0xce5aa469};
ConVarRef weapon_recoil_scale{0xbb10facf};
ConVarRef weapon_molotov_maxdetonateslope{0x931e97f5};
ConVarRef weapon_recoil_decay2_exp{0xf55928a};
ConVarRef weapon_recoil_decay2_lin{0xa952b776};
ConVarRef weapon_recoil_vel_decay{0xe0bf3f92};
ConVarRef molotov_throw_detonate_time{0xa1379a46};
ConVarRef inferno_flame_lifetime{0x939233a2};
ConVarRef knife_damage_scale{0xecaf6c50};
ConVarRef ff_damage_reduction_bullets{0x2178399b};
ConVarRef ff_damage_bullet_penetration{0xefa57c67};
ConVarRef mp_tagging_scale{0x8411142d};
ConVarRef mp_teammates_are_enemies{0x49a86782};
ConVarRef mp_c4timer{0x3271ffcd};
ConVarRef mp_damage_scale_ct_head{0x818d37dc};
ConVarRef mp_damage_scale_ct_body{0xfdd6caf2};
ConVarRef mp_damage_scale_t_head{0xe5ab2f60};
ConVarRef mp_damage_scale_t_body{0x99f0d24e};
ConVarRef mp_damage_headshot_only{0xfef10596};
ConVarRef mp_heavybot_damage_reduction_scale{0xbbac3f73};
ConVarRef game_type{0x67cb3b05};
ConVarRef game_mode{0x7cdf2b87};
ConVarRef m_pitch{0x6b6801bd};
ConVarRef m_yaw{0xdd49b6b3};
ConVarRef sensitivity{0xfc90af37};
ConVarRef r_DrawSpecificStaticProp{0x533a9d10};
ConVarRef r_drawskybox{0xe9beb632};
ConVarRef r_3dsky{0xb0e1aba1};
ConVarRef r_jiggle_bones{0xa6efc579};
ConVarRef gl_clear{0x2d51ec63};
ConVarRef fog_enable{0xf1780b59};
ConVarRef fog_enableskybox{0x75951f14};
ConVarRef mat_postprocess_enable{0x964dacfb};
ConVarRef crosshair{0x9e1b585b};
ConVarRef name{0x5e237e06};
ConVarRef bot_mimic{0x7faff28b};
ConVarRef bot_mimic_yaw_offset{0x5451e961};

void SDKInitializer::InitConVars() {
    // The initializer overwrites each consumed x86 link and hash, one word at a time.
    auto overwrite = [](void* field) {
        // auto* bytes = static_cast<std::byte*>(field);
        // for (unsigned offset : {0u, 2u}) {
        //     auto seed = static_cast<int>(reinterpret_cast<std::uintptr_t>(bytes + offset));
        //     auto value = static_cast<std::uint16_t>(SimpleRandomInt(seed));
        //     std::memcpy(bytes + offset, &value, sizeof(value));
        // }
    };
    auto* ref = ConCommandBaseRef::s_refs;
    overwrite(&ConCommandBaseRef::s_refs);
    while (ref) {
        auto* next = ref->next;
        overwrite(&ref->next);
        ref->command = GetConVar(ref->hash);
        overwrite(&ref->hash);
        ref = next;
    }
}
}
