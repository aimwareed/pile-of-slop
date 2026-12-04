#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-gfx-x86/color.hpp"

namespace aw::gfx { struct RenderFrame; }
namespace aw::csgo::hk { struct DrawWorldLists; struct GameEvent; }
namespace aw::csgo::mod {
class GameVisuals : public Module<GameVisuals> {};
namespace impl {
class GameVisuals : public mod::GameVisuals {
public:
    GameVisuals();
protected:
    void ApplySkyMaterialSuppression(bool suppress);
    void HandleSvCheats();
    void HandlePostProcess();
    void HandleCensorship();
    void HandleSkyColor();
    void OnDrawWorldLists(hk::DrawWorldLists&);
    void OnGameEvent(hk::GameEvent&);
    void OnPreRender(gfx::RenderFrame&);
private:
    // Inlined lookup at the start of HandleCensorship (RVA 0x58520).
    static void** LocateChatDictionarySlot();
    int field8 = 0;
    int skySelection = 0;
    gfx::ColorF skyColor{1, 1, 1, 1};
    bool refreshSkyColor = true;
    void* savedDictionary = nullptr;
};
}
}
namespace aw {
template<> csgo::mod::GameVisuals* ModuleWithFactory<csgo::mod::GameVisuals>::CreateModule();
}
