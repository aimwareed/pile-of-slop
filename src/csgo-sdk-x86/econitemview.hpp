#pragma once
#include "materialsystem.hpp"
#include <cstddef>
#include <cstdint>
#include <memory>

namespace aw::csgo::sdk {
class EconItemDefinition;
class EconItemInterface {
public:
    void** vtable;
    EconItemDefinition* GetStaticData() {
        using Getter = EconItemDefinition* (__thiscall *)(EconItemInterface*);
        return reinterpret_cast<Getter>(vtable[12])(this);
    }
};
class EconItemView {
public:
    using Owned = std::unique_ptr<EconItemView, void (*)(EconItemView*)>;
    static Owned Instantiate();
    void SetOrAddAttributeValueByName(const char* name, float value);
    void UpdateGeneratedMaterials();
    void GenerateStickerMaterials();

    struct VTable { void (__thiscall *destroy)(EconItemView*, int); };
    struct StickerMaterial { Material* material; void* field4; int slot; };
    const VTable* vtable;
    std::byte fields4[8];
    EconItemInterface itemInterface;
    CustomMaterialOwner materials;
    std::byte fields36[432];
    StickerMaterial* stickerMaterials;
    int allocationCount, growSize, stickerMaterialCount;
    std::byte fields484[6];
    std::uint16_t definitionIndex;
};
void EconItemViewDeleter(EconItemView*);
}
