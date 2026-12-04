#include "gamescene_econentity.hpp"
#include "gamescene.hpp"
#include "../aw-core-x86/string.hpp"
#include "../csgo-hk-x86/drawmodel.hpp"
#include "../csgo-sdk-x86/bonesetup.hpp"
#include "../csgo-sdk-x86/itemsystem.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdlib>
#include <limits>

namespace aw::csgo::mod {
std::unordered_map<sdk::EconItemInterface*, GameSceneEconEntity*> GameSceneEconEntity::s_econEnts;

namespace {
template<class T>
void updateDesign(T& field, const T& value, bool& reload) {
    if (field != value) {
        field = value;
        reload = true;
    }
}
}

GameSceneEconEntity::GameSceneEconEntity() { stickerIds.fill(-1); }
GameSceneEconEntity::~GameSceneEconEntity() {
    stickerInterface.Unhook();
    s_econEnts.erase(item ? &item->itemInterface : nullptr);
}
void GameSceneEconEntity::SetItemDefinitionIndex(int index) { updateDesign(definitionIndex, index, reload); }
void GameSceneEconEntity::SetPaintKit(int id) { updateDesign(paintKit, id, reload); }
void GameSceneEconEntity::SetPaintKitSeed(int seed) { updateDesign(paintSeed, seed, reload); }
void GameSceneEconEntity::SetPaintKitWear(float wear) { updateDesign(paintWear, wear, reload); }
void GameSceneEconEntity::SetStattrak(const std::string& text) { updateDesign(statTrak, text, reload); }
void GameSceneEconEntity::SetCustomName(const std::string& text) { updateDesign(customName, text, reload); }
void GameSceneEconEntity::SetSticker(StickerSlot slot, int id) {
    updateDesign(stickerIds[static_cast<int>(slot)], id, reload);
}

bool GameSceneEconEntity::Prepare() {
    if (!item) {
        item = sdk::EconItemView::Instantiate();
        auto* interface = &item->itemInterface;
        s_econEnts[interface] = this;
        stickerInterface.Hook(interface);
        stickerInterface.HookMethod(5, reinterpret_cast<void*>(&HkGetStickerAttributeBySlotIndexInt), &originalStickerMethod);
    }
    return GameSceneEntity::Prepare();
}

unsigned __fastcall GameSceneEconEntity::HkGetStickerAttributeBySlotIndexInt(void* self, int, int slot, int, unsigned) {
    auto* interface = static_cast<sdk::EconItemInterface*>(self);
    auto found = s_econEnts.find(interface);
    if (found == s_econEnts.end() || static_cast<unsigned>(slot) >= 5) return 0;
    auto* preview = found->second;
    if (!preview->item || interface != &preview->item->itemInterface) return 0;
    return preview->stickerIds[slot];
}

void GameSceneEconEntity::ApplyStickerMaterial(hk::DrawModel& event, bool enable) {
    if (!item || event.info->header == base.header) return;
    auto& override = sdk::StudioRender::Get()->materialOverride;
    for (int slot = 0; slot < 5; ++slot) {
        const auto index = static_cast<unsigned>(mergedStickerModels[slot]);
        if (index >= merged.size() || event.info->header != merged[index].header) continue;
        for (int i = 0; i < item->stickerMaterialCount; ++i) {
            const auto& sticker = item->stickerMaterials[i];
            if (sticker.slot != slot) continue;
            override.materials[0] = enable ? sticker.material : nullptr;
            override.materialIndices[0] = enable ? 0 : -1;
            override.count = enable ? 1 : 0;
            override.overrideType = 0;
        }
    }
}
void GameSceneEconEntity::PreDrawModel(hk::DrawModel& event) { ApplyStickerMaterial(event, true); }
void GameSceneEconEntity::PostDrawModel(hk::DrawModel& event) { ApplyStickerMaterial(event, false); }

void GameSceneEconEntity::PrecacheModel() {
    if (base.handle == -1) {
        ClearMergedModels();
        auto* definition = sdk::GetItemSystem()->GetItemDefinitionByIndex(definitionIndex);
        if (definition) {
            SetBaseModel(definition->vtable->displayModel(definition));
            if (item) {
                item->materials.ClearCustomMaterials();
                item->definitionIndex = static_cast<std::uint16_t>(definitionIndex);
                item->SetOrAddAttributeValueByName("set item texture prefab", static_cast<float>(paintKit));
                item->SetOrAddAttributeValueByName("set item texture seed", static_cast<float>(paintSeed));
                item->SetOrAddAttributeValueByName("set item texture wear", paintWear);
                if (!statTrak.empty()) {
                    int count = std::atoi(statTrak.c_str());
                    item->SetOrAddAttributeValueByName("kill eater", std::bit_cast<float>(count));
                    item->SetOrAddAttributeValueByName("kill eater score type", 0);
                }
                item->UpdateGeneratedMaterials();
                item->GenerateStickerMaterials();
                materials = &item->materials;
            }
        }
    }
    if (merged.empty()) {
        auto* definition = sdk::GetItemSystem()->GetItemDefinitionByIndex(definitionIndex);
        if (definition) {
            if (!customName.empty()) {
                if (auto* path = definition->vtable->nameTagModel(definition)) AddMergedModel(path);
            }
            if (!statTrak.empty()) {
                if (auto* path = definition->vtable->statTrakModel(definition, 0)) AddMergedModel(path);
            }
            int count = definition->vtable->stickerSlots(definition);
            for (int i = 0; i < 5; ++i) {
                if (i >= count || stickerIds[i] == -1) {
                    mergedStickerModels[i] = -1;
                    continue;
                }
                mergedStickerModels[i] = static_cast<int>(merged.size());
                AddMergedModel(definition->vtable->stickerModel(definition, i));
            }
        }
    }
    GameSceneEntity::PrecacheModel();
    if (base.header && base.header != framedHeader && model) {
        framedHeader = base.header;
        FrameModel();
    }
}

void GameSceneEconEntity::FrameModel() {
    Vector3 mins{-4, -4, -4}, maxs{4, 4, 4};
    bool found = false;
    auto* hdr = base.header;
    auto* set = reinterpret_cast<const sdk::StudioHitboxSet*>(reinterpret_cast<const char*>(hdr) + hdr->hitboxSetOffset);
    if (definitionIndex <= 600 && hdr->hitboxSetCount > 0 && hdr->boneCount > 0 && set->count > 0) {
        Matrix3x4 transforms[256];
        model->root.SetUpBones(Matrix3x4(EulerAngles{}, Vector3{}), 256, transforms, nullptr, nullptr, 0);
        constexpr float limit = std::numeric_limits<float>::max();
        mins = {limit, limit, limit};
        maxs = {-limit, -limit, -limit};
        auto* boxes = reinterpret_cast<const sdk::StudioHitbox*>(reinterpret_cast<const char*>(set) + set->hitboxOffset);
        for (int i = 0; i < set->count; ++i) {
            const auto& box = boxes[i];
            const auto& bone = hdr->Bones()[box.bone];
            if (!AnsiLowerAnsi(reinterpret_cast<const char*>(&bone) + bone.nameOffset, "_parent")) continue;
            Vector3 corners[8];
            int count = 8;
            if (box.radius > 0) {
                const auto axis = Vector3(box.maxs.x - box.mins.x, box.maxs.y - box.mins.y, box.maxs.z - box.mins.z).Normalized();
                corners[0] = {box.mins.x - axis.x * box.radius, box.mins.y - axis.y * box.radius, box.mins.z - axis.z * box.radius};
                corners[1] = {box.maxs.x + axis.x * box.radius, box.maxs.y + axis.y * box.radius, box.maxs.z + axis.z * box.radius};
                count = 2;
            } else {
                CalcAABBCorners(box.mins, box.maxs, corners);
            }
            for (int j = 0; j < count; ++j) {
                const auto p = corners[j].Transform(transforms[box.bone]);
                mins = {std::fmin(mins.x, p.x), std::fmin(mins.y, p.y), std::fmin(mins.z, p.z)};
                maxs = {std::fmax(maxs.x, p.x), std::fmax(maxs.y, p.y), std::fmax(maxs.z, p.z)};
            }
            found = true;
        }
    }
    if (!found && Vector3(hdr->hullMax.x - hdr->hullMin.x, hdr->hullMax.y - hdr->hullMin.y,
                          hdr->hullMax.z - hdr->hullMin.z).LengthSqr() > 1) {
        mins = hdr->hullMin;
        maxs = hdr->hullMax;
    }
    const Vector3 span{maxs.x - mins.x, maxs.y - mins.y, maxs.z - mins.z};
    scene->distance = scene->baseDistance = std::fmax((std::fabs(span.z) + span.Length2D()) * 0.5f, 8.0f);
    origin = {(maxs.x + mins.x) * -0.5f, (maxs.y + mins.y) * -0.5f, (maxs.z + mins.z) * -0.5f};
    angles.Clear();
    if ((definitionIndex >= 500 && definitionIndex <= 600) || definitionIndex == 41 ||
        definitionIndex == 42 || definitionIndex == 59) {
        angles.pitch = 180;
        origin.z = -origin.z;
    }
}
} // namespace aw::csgo::mod
