#include "studiorender.hpp"
#include "memalloc.hpp"
#include "interface.hpp"

namespace aw::csgo::sdk {
StudioRender* StudioRender::s_ptr = GetDynamic();
StudioRender* StudioRender::GetDynamic() {
    return static_cast<StudioRender*>(GetModuleInterface(0x47e07ea8, 0x228223b4));
}
StudioRender* StudioRender::Get() { return s_ptr; }
MDLCache* MDLCache::s_ptr = GetDynamic();
MDLCache* MDLCache::GetDynamic() {
    return static_cast<MDLCache*>(GetModuleInterface(0xf6ec140d, 0x59c020d6));
}
MDLCache* MDLCache::Get() { return s_ptr; }

void MergedMDL::ClearChildren() {
    for (int i = 0; i < count; ++i)
        children[i].vtable->destroy(&children[i], 0);
    count = 0;
}
void EconItemMergedMDLDeleter(EconItemMergedMDL* model) {
    model->vtable->destroy(model, 0);
    auto* allocator = GetMemAlloc();
    allocator->vtable->free(allocator, model);
}
}
