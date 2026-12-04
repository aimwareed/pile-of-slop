#pragma once
#include "esp_overlay.hpp"
#include "../aw-core-x86/modulesystem.hpp"
namespace aw::csgo::hk { struct OnAddEntityCallback; struct OnRemoveEntityCallback; }
namespace aw::csgo::mod {
class EspDrawHelper : public Module<EspDrawHelper> {};
namespace impl {
class EspDrawHelper : public mod::EspDrawHelper {
public:
    EspDrawHelper();
    ~EspDrawHelper() override;
private:
    void ValidateAndAddEntity(sdk::BaseEntity*);
    void OnInit(CommonInit&);
    void OnRender(gfx::RenderFrame&);
    void OnAddEntity(hk::OnAddEntityCallback&);
    void OnRemoveEntity(hk::OnRemoveEntityCallback&);
    int field8 = 0;
    std::vector<sdk::BaseEntity*> entities;
    std::vector<sdk::CSPlayer*> players;
    std::vector<sdk::BaseEntity*> entities36;
    std::vector<sdk::BaseCSGrenadeProjectile*> projectiles;
    std::vector<sdk::Inferno*> infernos;
};
}
}
namespace aw {
template<> csgo::mod::EspDrawHelper* ModuleWithFactory<csgo::mod::EspDrawHelper>::CreateModule();
}
