#pragma once
namespace aw::csgo::sdk {
namespace panorama {
class UIPanel {
public:
    struct VTable {
        void* slots0to8[9];
        const char* (__thiscall *getID)(UIPanel*);
        void* slots10to24[15];
        UIPanel* (__thiscall *getParent)(UIPanel*);
    };
    const VTable* vtable;
};
class UIEngine {
public:
    struct VTable {
        void* slots0to35[36];
        bool (__thiscall *isValidPanel)(UIEngine*, UIPanel*);
        void* slots37to55[19];
        UIPanel* (__thiscall *getLastTargetPanel)(UIEngine*);
        void* slots57to112[56];
        int (__thiscall *runScript)(UIEngine*, UIPanel*, const char*, const char*, int, int, int, int);
    };
    const VTable* vtable;
};
}
class PanoramaUIEngine {
public:
    struct VTable {
        void* slots0to10[11];
        panorama::UIEngine* (__thiscall *getUIEngine)(PanoramaUIEngine*);
    };
    const VTable* vtable;
    static PanoramaUIEngine* Get();
    static PanoramaUIEngine* GetDynamic();
    static PanoramaUIEngine* s_ptr;
};
panorama::UIPanel* GetPanoramaRootPanel(panorama::UIEngine* ui);
}
