#pragma once

namespace aw::csgo::sdk {
class ModelInfo {
public:
    struct VTable {
        void* slots0to1[2];
        int (__thiscall *getModelIndex)(ModelInfo*, const char*);
        const char* (__thiscall *getModelName)(ModelInfo*, const void* model);
        void* slots4to43[40];
        int (__thiscall *getCacheHandle)(ModelInfo*, const void* model);
    };
    const VTable* vtable;
    static ModelInfo* Get();
    static ModelInfo* GetDynamic();
    static ModelInfo* s_ptr;
};
}
