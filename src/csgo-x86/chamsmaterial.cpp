#include "chamsmaterial.hpp"
#include "../aw-core-x86/crc32.hpp"
#include "../csgo-sdk-x86/keyvalues.hpp"
#include <fmt/format.h>

namespace aw::csgo::mod {
ChamsMaterial::~ChamsMaterial() {
    if (material) material->vtable->release(material);
}
bool ChamsMaterial::Init(const char* script, const char* shader) {
    const auto name = fmt::format("_{:x}", Crc32Str(script));
    auto* keys = new sdk::KeyValues(shader);
    if (!keys->LoadFromBuffer(name.c_str(), script)) return false;
    auto* system = sdk::MaterialSystem::Get();
    material = system->vtable->createMaterial(system, name.c_str(), keys);
    if (!material) return false;
    material->vtable->refresh(material);
    bool found = false;
    auto* var = material->vtable->findVar(material, "$envmaptint", &found, false);
    envmapTint = found ? var : nullptr;
    return true;
}
void ChamsMaterial::SetColor(gfx::Color color) {
    auto value = color.ToColorF() * (1.0f / 255);
    SetColor(value.r, value.g, value.b, value.a);
}
void ChamsMaterial::SetColor(float r, float g, float b, float a) {
    material->vtable->colorModulate(material, r, g, b);
    material->vtable->alphaModulate(material, a);
    if (envmapTint) {
        const float rgb[]{r, g, b};
        envmapTint->vtable->setVector(envmapTint, rgb, 3);
    }
}
void ChamsMaterial::SetIgnoreZ(bool ignore) {
    material->vtable->setMaterialVarFlag(material, 0x8000, ignore);
    material->vtable->setMaterialVarFlag(material, 0x400, !ignore);
}
}
