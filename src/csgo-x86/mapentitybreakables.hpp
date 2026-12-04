#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include <string>
#include <unordered_set>

namespace aw::csgo::hk { struct LevelInit; }
namespace aw::csgo::sdk { class BaseEntity; extern bool (__thiscall *IsBreakableEntity)(BaseEntity*); }
namespace aw::csgo::mod {
class MapEntityBreakables : public Module<MapEntityBreakables> {
public:
    virtual bool IsBreakable(sdk::BaseEntity*) = 0;
};
extern MapEntityBreakables* g_mapEntityBreakables;
namespace impl {
class MapEntityBreakables : public mod::MapEntityBreakables {
public:
    MapEntityBreakables();
    bool IsBreakable(sdk::BaseEntity*) override;
private:
    void OnHook(CommonHook&);
    void OnLevelInit(hk::LevelInit&);
    void ParseMapEntities();
    const char* ParseEntity(const char* text);
    unsigned int field8 = 0;
    std::unordered_set<std::string> models;
};
}
}
namespace aw {
template<> csgo::mod::MapEntityBreakables* ModuleWithFactory<csgo::mod::MapEntityBreakables>::CreateModule();
}
