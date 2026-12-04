#pragma once
#include "../aw-lua-x86/library.hpp"
#include "../csgo-sdk-x86/materialsystem.hpp"

namespace aw::csgo::lua {
class LibMaterials : public aw::lua::Library<LibMaterials> {
public:
    void Init(aw::lua::Context* owner) override;
protected:
    void Find(aw::lua::State& state);
    void Enumerate(aw::lua::State& state);
    void Create(aw::lua::State& state);
private:
    sdk::MaterialSystem* system = nullptr;
};
} // namespace aw::csgo::lua
