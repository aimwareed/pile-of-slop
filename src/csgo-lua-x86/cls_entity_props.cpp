#include "cls_entity.hpp"
#include "entitycache.hpp"
#include "../aw-lua-x86/cls_vector3.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"

namespace aw::csgo::lua {
using aw::lua::ClsVector3;
using aw::lua::State;
using sdk::BaseHandle;
using sdk::SendPropType;

namespace {
void missingProperty(State& state, const std::string& key) {
    const std::string message = "Entity prop \"" + key + "\" not found";
    state.Error(message.c_str());
}
}

void ClsEntity::GetProp(BaseHandle* handle, State& state) {
    auto* entity = handle->Get();
    if (!entity || state.GetArgCount() < 2) return;
    std::string key(state.GetString(2));
    auto& net = entity->networkable;
    auto* prop = cache->FindProp(net.vtable->getClientClass(&net), key);
    if (!prop) { missingProperty(state, key); return; }
    switch (prop->GetType()) {
    case SendPropType::Int: state.PushInteger(entity->Property<int>(prop->offset)); break;
    case SendPropType::Vector: ClsVector3::Push(state, entity->Property<Vector3>(prop->offset)); break;
    default: state.PushNumber(entity->Property<float>(prop->offset)); break;
    }
}

void ClsEntity::SetProp(BaseHandle* handle, State& state) {
    auto* entity = handle->Get();
    if (!entity || state.GetArgCount() < 3) return;
    std::string key(state.GetString(2));
    auto& net = entity->networkable;
    auto* cls = *handle == BaseHandle(0xfffffffeu)
        ? sdk::GetClientClass(0x9f366269u) : net.vtable->getClientClass(&net);
    auto* prop = cache->FindProp(cls, key);
    if (!prop) { missingProperty(state, key); return; }
    switch (prop->GetType()) {
    case SendPropType::Int: entity->Property<int>(prop->offset) = state.GetInteger(3); break;
    case SendPropType::Float: entity->Property<float>(prop->offset) = static_cast<float>(state.GetNumber(3)); break;
    case SendPropType::Vector:
        entity->Property<Vector3>(prop->offset) = *ClsVector3::GetInstance()->Get(state.L(), state.GetRetCount() + 3);
        break;
    default: break;
    }
}

void* ClsEntity::GetPropPointer(BaseHandle* handle, State& state, int firstKey) {
    auto* entity = handle->Get();
    if (!entity || state.GetArgCount() < firstKey) return nullptr;
    auto& net = entity->networkable;
    std::string path = *handle == BaseHandle(0xfffffffeu)
        ? "DT_CSGameRulesProxy" : net.vtable->getClientClass(&net)->table->name;
    for (int i = firstKey; i <= state.GetArgCount(); ++i) {
        const char* part = state.GetString(i).data();
        while (*part == '0') ++part;
        path += '>';
        path += part;
    }
    int offset = cache->GetPropOffset(path);
    if (offset == -1) { missingProperty(state, path); return nullptr; }
    return &entity->Property<std::byte>(offset);
}

void ClsEntity::GetPropFloat(BaseHandle* handle, State& state) {
    if (void* p = GetPropPointer(handle, state, 2)) state.PushNumber(*static_cast<float*>(p));
}
void ClsEntity::GetPropInt(BaseHandle* handle, State& state) {
    if (void* p = GetPropPointer(handle, state, 2)) state.PushInteger(*static_cast<int*>(p));
}
void ClsEntity::GetPropBool(BaseHandle* handle, State& state) {
    if (void* p = GetPropPointer(handle, state, 2)) state.PushBoolean(*static_cast<unsigned char*>(p) != 0);
}
void ClsEntity::GetPropString(BaseHandle* handle, State& state) {
    if (void* p = GetPropPointer(handle, state, 2)) state.PushString(static_cast<const char*>(p));
}
void ClsEntity::GetPropVector(BaseHandle* handle, State& state) {
    if (void* p = GetPropPointer(handle, state, 2)) ClsVector3::Push(state, *static_cast<Vector3*>(p));
}
void ClsEntity::GetPropEntity(BaseHandle* handle, State& state) {
    if (void* p = GetPropPointer(handle, state, 2)) Push(state, *static_cast<BaseHandle*>(p));
}
void ClsEntity::SetPropFloat(BaseHandle* handle, State& state) {
    if (void* p = GetPropPointer(handle, state, 3)) *static_cast<float*>(p) = static_cast<float>(state.GetNumber(2));
}
void ClsEntity::SetPropInt(BaseHandle* handle, State& state) {
    if (void* p = GetPropPointer(handle, state, 3)) *static_cast<int*>(p) = state.GetInteger(2);
}
void ClsEntity::SetPropBool(BaseHandle* handle, State& state) {
    if (void* p = GetPropPointer(handle, state, 3)) *static_cast<unsigned char*>(p) = state.GetBoolean(2);
}
void ClsEntity::SetPropVector(BaseHandle* handle, State& state) {
    if (void* p = GetPropPointer(handle, state, 3))
        *static_cast<Vector3*>(p) = *ClsVector3::GetInstance()->Get(state.L(), state.GetRetCount() + 2);
}
void ClsEntity::SetPropEntity(BaseHandle* handle, State& state) {
    if (void* p = GetPropPointer(handle, state, 3))
        *static_cast<BaseHandle*>(p) = *Get(state.L(), state.GetRetCount() + 2);
}
}
