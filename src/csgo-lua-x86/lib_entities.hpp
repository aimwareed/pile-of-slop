#pragma once
#include "../aw-lua-x86/library.hpp"

namespace aw::csgo::sdk { class ClientEntityList; }
namespace aw::csgo::lua {
class EntityCache;
class LibEntities : public aw::lua::Library<LibEntities> {
public:
    void Init(aw::lua::Context* owner) override;
protected:
    void FindByClass(aw::lua::State& state);
    void GetLocalPlayer(aw::lua::State& state);
    void GetPlayerResources(aw::lua::State& state);
    void GetGameRules(aw::lua::State& state);
    void GetByIndex(aw::lua::State& state);
    void GetByUserID(aw::lua::State& state);
private:
    sdk::ClientEntityList* entities;
    EntityCache* cache;
};
}
