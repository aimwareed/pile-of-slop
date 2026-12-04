#pragma once
#include "materialsystem.hpp"
#include "../aw-core-x86/matrix4.hpp"
#include "../aw-core-x86/matrix3x4.hpp"
#include <cstddef>
#include <memory>

namespace aw::csgo::sdk {
class ClientRenderable;
struct RenderableInfo {
    ClientRenderable* renderable;
    std::byte fields4[18];
    unsigned short flags;
};
struct StudioHdr;
struct MaterialLightingState {
    Vector3 ambient[6];
    Vector3 origin;
    int lightCount = 0;
    LightDesc lights[4]{};
};
struct StudioDrawInfo {
    StudioHdr* header;
    void* hardware;
    int decals, skin, body, hitboxSet;
    ClientRenderable* clientEntity;
    int lod;
    void* colorMeshes;
    bool staticLighting;
    MaterialLightingState lighting;
};
struct StudioMaterialOverride {
    Material* materials[4];
    int overrideType;
    int materialIndices[4];
    int count;
};
class StudioRender {
public:
    struct VTable {
        void* slots0to26[27];
        void (__thiscall *setColorModulation)(StudioRender*, const float*);
        void (__thiscall *setAlphaModulation)(StudioRender*, float);
        void (__thiscall *drawModel)(StudioRender*, void*, const StudioDrawInfo&, Matrix3x4*,
                                    float*, float*, const Vector3&, int);
    };
    const VTable* vtable;
    char fields4[588];
    StudioMaterialOverride materialOverride;
    static StudioRender* GetDynamic();
    static StudioRender* Get();
    static StudioRender* s_ptr;
};
class MatRenderContext {
public:
    struct VTable {
        void* slots0to1[2];
        void (__thiscall *beginRender)(MatRenderContext*);
        void (__thiscall *endRender)(MatRenderContext*);
        void (__thiscall *flush)(MatRenderContext*, bool);
        void (__thiscall *bindLocalCubemap)(MatRenderContext*, Texture*);
        void* slots6to11[6];
        void (__thiscall *clearBuffers)(MatRenderContext*, bool, bool, bool);
        void* slots13to15[3];
        void (__thiscall *setLightingState)(MatRenderContext*, const MaterialLightingState&);
        void* slots17to21[5];
        void (__thiscall *matrixMode)(MatRenderContext*, int);
        void (__thiscall *pushMatrix)(MatRenderContext*);
        void (__thiscall *popMatrix)(MatRenderContext*);
        void* slot25;
        void (__thiscall *loadMatrix)(MatRenderContext*, const Matrix4&);
        void* slots27to32[6];
        void (__thiscall *loadIdentity)(MatRenderContext*);
        void* slots34to48[15];
        void (__thiscall *fogMode)(MatRenderContext*, int);
        void* slots50to78[29];
        void (__thiscall *clearColor)(MatRenderContext*, unsigned char, unsigned char, unsigned char, unsigned char);
        void* slots80to116[37];
        void (__thiscall *pushRenderTarget)(MatRenderContext*, Texture*, int, int, int, int);
        void* slots118to119[2];
        void (__thiscall *popRenderTarget)(MatRenderContext*);
        void* slots121to125[5];
        void (__thiscall *setIntParameter)(MatRenderContext*, int, int);
    };
    const VTable* vtable;
};

class MDLCache {
public:
    struct VTable {
        void* slots0to9[10];
        int (__thiscall *findMDL)(MDLCache*, const char*);
        void* slot11;
        int (__thiscall *release)(MDLCache*, int);
        void* slot13;
        StudioHdr* (__thiscall *getStudioHdr)(MDLCache*, int);
        void* (__thiscall *getHardwareData)(MDLCache*, int);
        void* slots16to32[17];
        void (__thiscall *beginLock)(MDLCache*);
        void (__thiscall *endLock)(MDLCache*);
        void* slots35to47[13];
        StudioHdr* (__thiscall *lockStudioHdr)(MDLCache*, int);
        void (__thiscall *unlockStudioHdr)(MDLCache*, int);
    };
    const VTable* vtable;
    static MDLCache* GetDynamic();
    static MDLCache* Get();
    static MDLCache* s_ptr;
};
class MDL {
public:
    void SetUpBones(const Matrix3x4& transform, int count, Matrix3x4* bones, const float* pose, void* layers, int layerCount);
    char fields[1744];
};
class MergedMDL {
public:
    struct VTable {
        void (__thiscall *draw)(MergedMDL*, const Matrix3x4&);
        void* slots1to2[2];
        void (__thiscall *destroy)(MergedMDL*, int);
        void* slot4;
        void (__thiscall *setMDL)(MergedMDL*, int, CustomMaterialOwner*, void*);
    };
    struct Child {
        struct VTable { void (__thiscall *destroy)(Child*, int); };
        const VTable* vtable;
        char fields4[1740];
    };
    const VTable* vtable;
    MDL root;
    Child* children;
    int allocationCount, growSize, count;
    void ClearChildren();
    void SetMergedMDL(int handle, CustomMaterialOwner* owner, void* proxy, bool requestBoneMerge);
};
class EconItemMergedMDL : public MergedMDL {
public:
    using Owned = std::unique_ptr<EconItemMergedMDL, void (*)(EconItemMergedMDL*)>;
    static Owned Instantiate();
};
void EconItemMergedMDLDeleter(EconItemMergedMDL* model);
}
