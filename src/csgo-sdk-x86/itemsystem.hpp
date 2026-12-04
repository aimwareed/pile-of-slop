#pragma once
#include <cstddef>

namespace aw::csgo::sdk {
class IVGuiLocalize {
public:
    struct VTable {
        void* slots0to10[11];
        const wchar_t* (__thiscall *find)(IVGuiLocalize*, const char*);
    };
    const VTable* vtable;
    static IVGuiLocalize* Get();
    static IVGuiLocalize* GetDynamic();
    static IVGuiLocalize* s_ptr;
};
class KeyValues;
class EconItemDefinition {
public:
    const wchar_t* GetLocalizedName();
    struct VTable {
        void* slots0to9[10];
        KeyValues* (__thiscall *keyValues)(EconItemDefinition*);
        void* slots11to38[28];
        const char* (__thiscall *displayModel)(EconItemDefinition*);
        void* slots40to41[2];
        const char* (__thiscall *nameTagModel)(EconItemDefinition*);
        const char* (__thiscall *statTrakModel)(EconItemDefinition*, int);
        int (__thiscall *stickerSlots)(EconItemDefinition*);
        const char* (__thiscall *stickerModel)(EconItemDefinition*, int);
    };
    const VTable* vtable;
    int field4;
    short index;
    short field10;
    std::byte fields12[64];
    const char* localizationToken;
    std::byte fields80[28];
    const char* hudIcon;
    std::byte fields112[36];
    const char* playerModel;
    int field152;
    const char* worldModel;
    std::byte fields160[316];
    const char* name;
};
struct AlternateIconData { const char* path; std::byte fields4[92]; };
class PaintKit {
public:
    int id;
    const char* name;
    std::byte fields8[28];
    const char* localizationToken;
    std::byte fields40[80];
    int rarity;
};
class StickerKit {
public:
    int id, field4;
    const char* name;
    std::byte fields12[28];
    const char* localizationToken;
};
class EconItemSchema {
public:
    static void Init();
    int ItemCount() const { return items.count; }
    int AlternateIconCount() const { return icons.count; }
    int PaintKitCount() const { return paintKits.count; }
    int StickerKitCount() const { return stickers.count; }
    bool CatalogReady() const { return catalogState != 0; }
    AlternateIconData* GetAlternateIconData(int slot);
    EconItemDefinition* GetItemDefinition(int slot);
    EconItemDefinition* GetItemDefinitionByIndex(int index);
    EconItemDefinition* GetItemDefinitionByName(const char* name);
    PaintKit* GetPaintKitDefinition(int slot);
    StickerKit* GetStickerKitDefinition(int slot);
private:
    // Nodes include tree links and the key before the value.
    template<class T> struct Entry { std::byte fields0[20]; T* value; };
    struct IconEntry { std::byte fields0[24]; AlternateIconData value; };
    template<class Node> struct Table {
        Node* nodes;
        std::byte fields4[20];
        int count;
    };
    std::byte fields0[252];
    Table<Entry<EconItemDefinition>> items;
    std::byte fields280[60];
    int catalogState;
    std::byte fields344[204];
    Table<IconEntry> icons;
    std::byte fields576[80];
    Table<Entry<PaintKit>> paintKits;
    std::byte fields684[8];
    Table<Entry<StickerKit>> stickers;
};
extern EconItemSchema* s_itemSystem;
EconItemSchema* GetItemSystem();
}
