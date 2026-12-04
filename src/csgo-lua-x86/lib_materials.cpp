#include "lib_materials.hpp"
#include "cls_material.hpp"
#include "../csgo-sdk-x86/keyvalues.hpp"
#include <cstring>

namespace aw::csgo::lua {
using aw::lua::State;
using sdk::Material;

namespace {
template<class Fn>
void ForEachMaterial(sdk::MaterialSystem* system, Fn&& visit) {
    const auto* api = system->vtable;
    for (auto i = api->firstMaterial(system); i != api->invalidMaterial(system); i = api->nextMaterial(system, i)) {
        auto* material = api->getMaterial(system, i);
        if (material) {
            if (auto* active = material->vtable->getRealTimeVersion(material)) visit(active);
        }
    }
}
}
void LibMaterials::Init(aw::lua::Context* owner) {
    LibraryBase::Init(owner);
    system = sdk::MaterialSystem::Get();
    BeginTable("materials");
    AddCFunction("Find", BindThunk<&LibMaterials::Find>);
    AddCFunction("Enumerate", BindThunk<&LibMaterials::Enumerate>);
    AddCFunction("Create", BindThunk<&LibMaterials::Create>);
    EndTable();
}

void LibMaterials::Create(State& state) {
    if (state.GetArgCount() < 2) return;
    const std::string name(state.GetString(1));
    const std::string text(state.GetString(2));
    const std::string shader(state.GetArgCount() >= 3 ? state.GetString(3) : "VertexLitGeneric");
    auto* keys = new sdk::KeyValues(shader.c_str());
    if (keys->LoadFromBuffer(name.c_str(), text.c_str())) {
        if (auto* material = system->vtable->createMaterial(system, name.c_str(), keys)) {
            material->vtable->refresh(material);
            state.Push(material);
        }
    }
}

void LibMaterials::Find(State& state) {
    if (state.GetArgCount() < 1) return;
    const std::string name(state.GetString(1));
    ForEachMaterial(system, [&](Material* material) {
        if (_stricmp(material->vtable->getName(material), name.c_str()) == 0) {
            material->vtable->addRef(material);
            state.Push(material);
        }
    });
}

void LibMaterials::Enumerate(State& state) {
    if (state.GetArgCount() < 1) return;
    aw::lua::Reference callback(state.L(), 1);
    ForEachMaterial(system, [&](Material* material) {
        material->vtable->addRef(material);
        State call(state.L());
        callback.Push();
        call.Push(material);
        call.Call(0);
    });
}
} // namespace aw::csgo::lua
