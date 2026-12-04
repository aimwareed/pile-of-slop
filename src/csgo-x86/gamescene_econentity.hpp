#pragma once
#include "gamescene_entity.hpp"
#include "../aw-hk-x86/vtable.hpp"
#include "../csgo-sdk-x86/econitemview.hpp"
#include <array>
#include <unordered_map>

namespace aw::csgo::mod {
enum class StickerSlot : int {};
class GameSceneEconEntity : public GameSceneEntity {
public:
    GameSceneEconEntity();
    ~GameSceneEconEntity() override;
    bool Prepare() override;
    void PreDrawModel(hk::DrawModel& event) override;
    void PostDrawModel(hk::DrawModel& event) override;
    void SetItemDefinitionIndex(int index);
    void SetPaintKit(int id);
    void SetPaintKitSeed(int seed);
    void SetPaintKitWear(float wear);
    void SetStattrak(const std::string& text);
    void SetCustomName(const std::string& text);
    void SetSticker(StickerSlot slot, int id);
protected:
    static std::unordered_map<sdk::EconItemInterface*, GameSceneEconEntity*> s_econEnts;
    void PrecacheModel() override;
    static unsigned __fastcall HkGetStickerAttributeBySlotIndexInt(void* self, int, int slot, int attribute, unsigned fallback);
private:
    void ApplyStickerMaterial(hk::DrawModel& event, bool enable);
    void FrameModel();
    sdk::EconItemView::Owned item{nullptr, nullptr};
    aw::hk::VTable stickerInterface;
    void* originalStickerMethod = nullptr;
    int definitionIndex = 0, paintKit = 0, paintSeed = 0;
    float paintWear = 0;
    std::string statTrak, customName;
    std::array<int, 5> stickerIds;
    std::array<int, 5> mergedStickerModels{-1};
    sdk::StudioHdr* framedHeader = nullptr;
};
}
