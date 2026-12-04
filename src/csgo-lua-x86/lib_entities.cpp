#include "lib_entities.hpp"
#include "entitycache.hpp"
#include "../aw-lua-x86/class.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/playerresource.hpp"
#include <lua.hpp>

namespace aw::csgo::lua {
using aw::lua::State;
class ClsEntity;
using EntityClass = aw::lua::Class<ClsEntity, sdk::BaseHandle, true>;
namespace {
void pushEntity(State& state, sdk::BaseEntity* entity) {
    if (entity) {
        auto handle = entity->vtable->getRefEHandle(entity);
        state.Push(&handle);
    }
}
}

void LibEntities::Init(aw::lua::Context* owner) {
    LibraryBase::Init(owner);
    entities = sdk::ClientEntityList::Get();
    cache = &GetEntityCache();
    BeginTable("entities");
    AddCFunction("FindByClass", BindThunk<&LibEntities::FindByClass>);
    AddCFunction("GetLocalPlayer", BindThunk<&LibEntities::GetLocalPlayer>);
    AddCFunction("GetPlayerResources", BindThunk<&LibEntities::GetPlayerResources>);
    AddCFunction("GetGameRules", BindThunk<&LibEntities::GetGameRules>);
    AddCFunction("GetByIndex", BindThunk<&LibEntities::GetByIndex>);
    AddCFunction("GetByUserID", BindThunk<&LibEntities::GetByUserID>);
    EndTable();
}

void LibEntities::FindByClass(State& state) {
    if (state.GetArgCount() != 1) return;
    std::string name(state.GetString(1));
    std::vector<sdk::BaseEntity*> matches;
    auto* list = sdk::ClientEntityList::Get();
    for (int i = 1; i <= list->vtable->getHighestEntityIndex(list); ++i) {
        list = sdk::ClientEntityList::Get();
        if (auto* entity = list->vtable->getClientEntity(list, i)) {
            auto& networkable = entity->networkable;
            if (cache->IsClass(networkable.vtable->getClientClass(&networkable), name))
                matches.push_back(entity);
        }
        list = sdk::ClientEntityList::Get();
    }

    auto* lua = state.L();
    lua_newtable(lua);
    int index = 1;
    for (auto* entity : matches) {
        lua_pushinteger(lua, index++);
        pushEntity(state, entity);
        lua_settable(lua, -3);
    }
    state.SetRetCount(1);
}

void LibEntities::GetLocalPlayer(State& state) { pushEntity(state, sdk::GetLocalPlayer()); }
void LibEntities::GetPlayerResources(State& state) { pushEntity(state, sdk::PlayerResource::Get()); }
void LibEntities::GetGameRules(State& state) { EntityClass::Push(state, sdk::BaseHandle(0xfffffffeu)); }
void LibEntities::GetByIndex(State& state) {
    if (state.GetArgCount() == 1)
        pushEntity(state, entities->vtable->getClientEntity(entities, state.GetInteger(1)));
}
void LibEntities::GetByUserID(State& state) {
    if (state.GetArgCount() != 1) return;
    auto* engine = sdk::EngineClient::Get();
    int index = engine->vtable->getPlayerForUserID(engine, state.GetInteger(1));
    pushEntity(state, entities->vtable->getClientEntity(entities, index));
}
}
