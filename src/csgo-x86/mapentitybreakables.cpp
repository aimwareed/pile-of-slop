#include "mapentitybreakables.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/mapentities.hpp"
#include <cstdlib>
#include <cstring>

namespace aw::csgo::mod { MapEntityBreakables* g_mapEntityBreakables; }
namespace aw {
template<> csgo::mod::MapEntityBreakables* ModuleWithFactory<csgo::mod::MapEntityBreakables>::CreateModule() {
    return new csgo::mod::impl::MapEntityBreakables();
}
}
namespace aw::csgo::mod::impl {
MapEntityBreakables::MapEntityBreakables() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, -1000, CallbackFlags::Default, &MapEntityBreakables::OnHook);
    system->RegisterCallback(this, 1, CallbackFlags::Default, &MapEntityBreakables::OnLevelInit);
}
void MapEntityBreakables::OnHook(CommonHook&) { ParseMapEntities(); }
void MapEntityBreakables::OnLevelInit(hk::LevelInit&) { ParseMapEntities(); }

void MapEntityBreakables::ParseMapEntities() {
    models.clear();
    auto* engine = sdk::EngineClient::Get();
    const char* text = engine->vtable->getMapEntitiesString(engine);
    char token[sdk::MapEntityTokenSize];
    while (text && (text = sdk::MapEntity_ParseToken(text, token))) {
        if (token[0] == '{') text = ParseEntity(text);
        text = sdk::MapEntity_SkipToNextEntity(text, token);
    }
}
const char* MapEntityBreakables::ParseEntity(const char* text) {
    sdk::CEntityMapData entity(text);
    char key[sdk::MapEntityTokenSize], value[sdk::MapEntityTokenSize];
    int health = 0, spawnFlags = 0;
    std::string model;
    for (bool found = entity.GetFirstKey(key, value); found; found = entity.GetNextKey(key, value)) {
        if (std::strcmp(key, "health") == 0) health = std::atoi(value);
        else if (std::strcmp(key, "spawnflags") == 0) spawnFlags = std::atoi(value);
        else if (std::strcmp(key, "model") == 0) model = value;
    }
    if (health && !(spawnFlags & 1) && !model.empty()) models.insert(model);
    return entity.CurrentBufferPosition();
}
bool MapEntityBreakables::IsBreakable(sdk::BaseEntity* entity) {
    if (!entity) return false;
    auto* model = static_cast<const char*>(entity->renderable.vtable->getModel(&entity->renderable));
    const bool listed = model && models.contains(model + 4);
    // The engine predicate encodes the damage-field displacement in its instruction at +0x26.
    int offset;
    std::memcpy(&offset, reinterpret_cast<const char*>(sdk::IsBreakableEntity) + 0x26, sizeof(offset));
    int& takeDamage = entity->Property<int>(offset);
    const int saved = takeDamage;
    if (listed) takeDamage = 2;
    const bool result = sdk::IsBreakableEntity(entity);
    takeDamage = saved != 0;
    return result;
}
}
