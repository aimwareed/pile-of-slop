#include "gamescene_entity.hpp"
#include <algorithm>

namespace aw::csgo::mod {
GameSceneModel::GameSceneModel(const GameSceneModel&) = default;
GameSceneEntity::GameSceneEntity() { angles.Clear(); }
GameSceneEntity::~GameSceneEntity() {
    auto* cache = sdk::MDLCache::Get();
    if (base.handle != -1) cache->vtable->unlockStudioHdr(cache, base.handle);
    for (auto& child : merged) {
        if (child.handle != -1) cache->vtable->unlockStudioHdr(cache, child.handle);
    }
}
void GameSceneEntity::AddMergedModel(std::string_view path) {
    GameSceneModel child;
    child.path = path;
    merged.emplace_back(child);
}
void GameSceneEntity::ClearMergedModels() {
    merged.clear();
    model->ClearChildren();
}
bool GameSceneEntity::IsMergedStudioHdr(sdk::StudioHdr* header) {
    return std::any_of(merged.begin(), merged.end(), [header](const auto& child) { return child.header == header; });
}
void GameSceneEntity::SetAngles(const EulerAngles& value) { angles = value; }
void GameSceneEntity::SetOrigin(const Vector3& value) { origin = value; }
void GameSceneEntity::SetBaseModel(std::string_view path) {
    base.path = path;
    base.header = nullptr;
    base.handle = -1;
}
void GameSceneEntity::PostDrawModel(hk::DrawModel&) {}
void GameSceneEntity::PreDrawModel(hk::DrawModel&) {}

void GameSceneEntity::PrecacheModel() {
    auto* cache = sdk::MDLCache::Get();
    if (base.handle == -1) {
        base.handle = cache->vtable->findMDL(cache, base.path.c_str());
        model->vtable->setMDL(model.get(), base.handle, materials, nullptr);
        cache->vtable->release(cache, base.handle);
    }
    for (auto& child : merged) {
        if (child.handle != -1) continue;
        child.handle = cache->vtable->findMDL(cache, child.path.c_str());
        model->SetMergedMDL(child.handle, nullptr, nullptr, false);
        cache->vtable->release(cache, child.handle);
    }
    if (!base.header) base.header = cache->vtable->lockStudioHdr(cache, base.handle);
    for (auto& child : merged) {
        if (!child.header) child.header = cache->vtable->lockStudioHdr(cache, child.handle);
    }
}
bool GameSceneEntity::Prepare() {
    if (!model) model = sdk::EconItemMergedMDL::Instantiate();
    if (reload) {
        reload = false;
        base.header = nullptr;
        base.handle = -1;
        for (auto& child : merged) {
            child.header = nullptr;
            child.handle = -1;
        }
        model->ClearChildren();
    }
    PrecacheModel();
    if (materials) {
        for (int i = 0; i < materials->count; ++i) {
            auto* material = materials->materials[i];
            if (material && !material->vtable->isValid(material)) return false;
        }
    }
    return base.handle != -1 && base.header;
}
void GameSceneEntity::Render() {
    if (!model) return;
    drawing = true;
    if (bones) {
        auto* cache = sdk::MDLCache::Get();
        sdk::StudioDrawInfo info{};
        info.header = base.header;
        info.hardware = cache->vtable->getHardwareData(cache, base.handle);
        for (auto& face : info.lighting.ambient) face = {0.15f, 0.15f, 0.15f};
        auto* studio = sdk::StudioRender::Get();
        studio->vtable->drawModel(studio, nullptr, info, bones, nullptr, nullptr, origin, 0);
    } else {
        const Matrix3x4 transform(angles, origin);
        model->vtable->draw(model.get(), transform);
    }
    drawing = false;
}
}
