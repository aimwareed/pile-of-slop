#pragma once
#include "../aw-core-x86/vector3.hpp"
#include <cstddef>

namespace aw::csgo::sdk {
unsigned int GetCachedCreateInterfaceFn(unsigned int module);
void* GetModuleInterface(unsigned int module, unsigned int name);
class BaseEntity;
struct GlowObject {
    int nextFreeSlot;
    BaseEntity* entity;
    Vector3 color;
    float alpha;
    std::byte fields24[16];
    bool renderWhenOccluded, renderWhenUnoccluded;
    std::byte fields42[6];
    int style, splitScreenSlot;
};
struct GlowObjectManager {
    GlowObject* entries;
    int allocationCount, growSize, count;
};
#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(GlowObject) == 56 && offsetof(GlowObject, style) == 48);
#endif
GlowObjectManager* GetGlowObjectManager();
class ModelRender {
public:
    static ModelRender* s_ptr;
    static ModelRender* GetDynamic();
};
class RenderToRTHelper {
public:
    static RenderToRTHelper* s_ptr;
    static RenderToRTHelper* GetDynamic();
};
class RenderView {
public:
    static RenderView* s_ptr;
    static RenderView* GetDynamic();
};
class Panel {
public:
    struct VTable {
        void* slots0to35[36];
        const char* (__thiscall *getName)(Panel*, unsigned int panelId);
    };
    const VTable* vtable;
    static Panel* s_ptr;
    static Panel* Get();
    static Panel* GetDynamic();
};
class VGuiSurface {
public:
    struct VTable {
        void* slots0to65[66];
        void (__thiscall *unlockCursor)(VGuiSurface*);
    };
    const VTable* vtable;
    static VGuiSurface* s_ptr;
    static VGuiSurface* Get();
    static VGuiSurface* GetDynamic();
};
class SpatialPartition {
public:
    static SpatialPartition* s_ptr;
    static SpatialPartition* Get();
    static SpatialPartition* GetDynamic();
};
class CSPlayer;
class BasePlayer;
struct MovementData {
    std::byte fields0[64];
    Vector3 velocity;
    std::byte fields76[108];
};
static_assert(sizeof(MovementData) == 184);
class GameMovement {
public:
    struct VTable {
        void* slot0;
        void (__thiscall *processMovement)(GameMovement*, BasePlayer*, MovementData*);
    };
    const VTable* vtable;
    CSPlayer* player;
    MovementData* move;
    static GameMovement* s_ptr;
    static GameMovement* Get();
    static GameMovement* GetDynamic();
};
class GameEventListener2;
class GameEventManager {
public:
    struct VTable {
        void* slots0to2[3];
        bool (__thiscall *addListener)(GameEventManager*, GameEventListener2*, const char*, bool serverSide);
        void* slot4;
        void (__thiscall *removeListener)(GameEventManager*, GameEventListener2*);
    };
    const VTable* vtable;
    static GameEventManager* s_ptr;
    static GameEventManager* Get();
    static GameEventManager* GetDynamic();
};
class NetworkStringTableContainer {
public:
    static NetworkStringTableContainer* s_ptr;
    static NetworkStringTableContainer* GetDynamic();
};
class GameConsole {
public:
    struct VTable {
        void* slots0to4[5];
        bool (__thiscall *isVisible)(GameConsole*);
    };
    const VTable* vtable;
    static GameConsole* Get();
    static GameConsole* GetDynamic();
    static GameConsole* s_ptr;
};
class IFileSystem {
public:
    struct Files {
        struct VTable {
            int (__thiscall *read)(Files*, void*, int, void*);
            void* slot1;
            void* (__thiscall *open)(Files*, const char*, const char*, const char*);
            void (__thiscall *close)(Files*, void*);
            void* slots4to6[3];
            unsigned int (__thiscall *size)(Files*, void*);
        };
        const VTable* vtable;
    };
    void* primaryVtable;
    Files files;
    static IFileSystem* Get();
    static IFileSystem* GetDynamic();
    static IFileSystem* s_ptr;
};
}
