#pragma once
#include "../aw-core-x86/vector3.hpp"

namespace aw::csgo::sdk {
class KeyValues;
class Texture;
class MatRenderContext;
class MaterialVar {
public:
    struct VTable {
        void* slots0to2[3];
        void (__thiscall *setFloat)(MaterialVar*, float);
        void (__thiscall *setInt)(MaterialVar*, int);
        void (__thiscall *setString)(MaterialVar*, const char*);
        void* slots6to12[7];
        void (__thiscall *setVector)(MaterialVar*, const float*, int);
    };
    const VTable* vtable;
};
class Material {
public:
    struct VTable {
        const char* (__thiscall *getName)(Material*);
        const char* (__thiscall *getTextureGroupName)(Material*);
        void* slots2to10[9];
        MaterialVar* (__thiscall *findVar)(Material*, const char*, bool*, bool);
        void (__thiscall *addRef)(Material*);
        void (__thiscall *release)(Material*);
        void* slots14to26[13];
        void (__thiscall *alphaModulate)(Material*, float);
        void (__thiscall *colorModulate)(Material*, float, float, float);
        void (__thiscall *setMaterialVarFlag)(Material*, int, bool);
        void* slots30to36[7];
        void (__thiscall *refresh)(Material*);
        void* slots38to99[62];
        Material* (__thiscall *getRealTimeVersion)(Material*);
    };
    const VTable* vtable;
};

class MaterialSystem {
public:
    using Handle = unsigned short;
    struct VTable {
        void* slots0to82[83];
        Material* (__thiscall *createMaterial)(MaterialSystem*, const char*, KeyValues*);
        Material* (__thiscall *findMaterial)(MaterialSystem*, const char*, const char*, bool, const char*);
        void* slot85;
        Handle (__thiscall *firstMaterial)(MaterialSystem*);
        Handle (__thiscall *nextMaterial)(MaterialSystem*, Handle);
        Handle (__thiscall *invalidMaterial)(MaterialSystem*);
        Material* (__thiscall *getMaterial)(MaterialSystem*, Handle);
        void* slot90;
        Texture* (__thiscall *findTexture)(MaterialSystem*, const char*, const char*, bool, int);
        void* slots92to95[4];
        Texture* (__thiscall *createRenderTarget)(MaterialSystem*, int, int, int, int, int);
        void* slots97to114[18];
        MatRenderContext* (__thiscall *getRenderContext)(MaterialSystem*);
    };
    const VTable* vtable;
    std::byte fields4[11392];
    int renderTargetAllocationDepth;
    static MaterialSystem* Get();
    static MaterialSystem* GetDynamic();
    static MaterialSystem* s_ptr;
};
extern bool (__fastcall *R_LoadNamedSkys)(const char*);

class CustomMaterialOwner {
public:
    void ClearCustomMaterials();
    struct CustomMaterial {
        struct VTable {
            void* slots0to4[5];
            bool (__thiscall *isValid)(CustomMaterial*);
        };
        const VTable* vtable;
        volatile long references;
    };
    void* vtable;
    CustomMaterial** materials;
    int allocationCount, growSize, count;
};

class LightDesc {
public:
    void RecalculateDerivedValues();
    enum Type { Disabled, Point, Directional, Spot };
    Type type;
    Vector3 color, position, direction;
    float range, falloff;
    float attenuation0, attenuation1, attenuation2;
    float theta, phi, thetaDot, phiDot, oneOverThetaDotMinusPhiDot;
    int flags;
    float rangeSquared;
};
} // namespace aw::csgo::sdk
