#pragma once

#include "createmove.hpp"
#include "effect_events.hpp"
#include "../aw-hk-x86/vtable.hpp"

namespace aw::csgo::sdk { class ClientMode; }

namespace aw::csgo::hk {
struct LevelInit : TypedObject<LevelInit, CallbackVars> { const char* map; };
struct LevelShutdown : TypedObject<LevelShutdown, CallbackVars> {};
struct PostRender : TypedObject<PostRender, CallbackVars> {};
struct DoPostScreenSpaceEffects : TypedObject<DoPostScreenSpaceEffects, CallbackVars> {
    sdk::ViewSetup* view;
};

class ClientMode : public Module<ClientMode> {};

namespace impl {
class ClientMode : public hk::ClientMode {
public:
    ClientMode();
protected:
    static bool __cdecl HkCreateMove(sdk::ClientMode*, float, sdk::UserCmd*, bool*, int*, unsigned*, unsigned*);
#if defined(_M_IX86) || defined(__i386__)
    static void __cdecl HkCreateMoveNaked();
#endif
    static void __fastcall HkDoPostScreenSpaceEffects(sdk::ClientMode*, int, sdk::ViewSetup*);
    static float __fastcall HkGetViewModelFOV(sdk::ClientMode*, int);
    static void __fastcall HkLevelInit(sdk::ClientMode*, int, const char*);
    static void __fastcall HkLevelShutdown(sdk::ClientMode*);
    static void __fastcall HkOverrideView(sdk::ClientMode*, int, sdk::ViewSetup*);
    static void __fastcall HkPostRender(sdk::ClientMode*);
    static bool __fastcall HkShouldDrawFog(sdk::ClientMode*, int);

    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
    void OnCreateMove(CreateMove&);
    void OnDoPostScreenSpaceEffects(DoPostScreenSpaceEffects&);
    void OnGetViewModelFOV(GetViewModelFOV&);
    void OnLevelInit(LevelInit&);
    void OnLevelShutdown(LevelShutdown&);
    void OnOverrideView(OverrideView&);
    void OnPostRender(PostRender&);
    void OnShouldDrawFog(ShouldDrawFog&);
private:
    std::byte fields8[12]{};
    aw::hk::VTable table;
    sdk::ClientMode* client = nullptr;
    decltype(&HkShouldDrawFog) shouldDrawFog = nullptr;
    decltype(&HkOverrideView) overrideView = nullptr;
    bool (__fastcall *createMove)(sdk::ClientMode*, int, float, sdk::UserCmd*) = nullptr;
    decltype(&HkLevelInit) levelInit = nullptr;
    decltype(&HkLevelShutdown) levelShutdown = nullptr;
    decltype(&HkPostRender) postRender = nullptr;
    decltype(&HkDoPostScreenSpaceEffects) postEffects = nullptr;
    decltype(&HkGetViewModelFOV) viewModelFov = nullptr;
};
#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(ClientMode) == 0x44);
#endif
}
}

namespace aw {
template<> csgo::hk::ClientMode* ModuleWithFactory<csgo::hk::ClientMode>::CreateModule();
}
