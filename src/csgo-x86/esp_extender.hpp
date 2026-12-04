#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-core-x86/vector3.hpp"
#include <array>

namespace aw::csgo::sdk { class BaseEntity; }
namespace aw::csgo::hk { struct GameEvent; }
namespace aw::csgo::mod {
struct EntityTracker {
    float lastActive = 0, lastUpdate = 0;
    int sharedServerTick = 0;
    Vector3 origin;
    int weaponID = -1;
};
class EntityExtender : public Module<EntityExtender> {
public:
    virtual void Update(float time) = 0;
    virtual bool OnDormant(sdk::BaseEntity*) = 0;
    virtual void OnActive(sdk::BaseEntity*) = 0;
    virtual float GetDormantTime(sdk::BaseEntity*) = 0;
    virtual EntityTracker* GetEntityTrack(int index) = 0;
    virtual EntityTracker* GetEntityTrack(sdk::BaseEntity*) = 0;
    virtual float GetCurrentTime() = 0;
};
extern EntityExtender* g_entityExtender;
namespace impl {
class EntityExtender : public mod::EntityExtender {
public:
    EntityExtender();
    void Update(float time) override;
    bool OnDormant(sdk::BaseEntity*) override;
    void OnActive(sdk::BaseEntity*) override;
    float GetDormantTime(sdk::BaseEntity*) override;
    EntityTracker* GetEntityTrack(int index) override;
    EntityTracker* GetEntityTrack(sdk::BaseEntity*) override;
    float GetCurrentTime() override;
private:
    void OnGameEvent(hk::GameEvent&);
    int field8 = 0;
    float currentTime = 0;
    std::array<EntityTracker, 65> tracks{};
    std::array<float, 128> soundTimes{};
    std::array<int, 128> soundIDs{};
    struct Radar;
    Radar* radar = nullptr;
};
}
}
namespace aw {
template<> csgo::mod::EntityExtender* ModuleWithFactory<csgo::mod::EntityExtender>::CreateModule();
}
