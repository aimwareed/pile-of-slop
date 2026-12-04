#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-core-x86/vector3.hpp"

namespace aw::csgo::sdk { struct RenderableInfo; }
namespace aw::csgo::hk {
class SpatialQuery : public Module<SpatialQuery> {};
class SpatialPartition : public Module<SpatialPartition> {};

struct ListLeavesInBox : TypedObject<ListLeavesInBox, CallbackVars> {
    const void* const* callerStack;
    Vector3 mins, maxs;
    unsigned short* leaves;
    int capacity;
    sdk::RenderableInfo* info;
    bool callOriginal;
    int count;
};
struct SuppressLists : TypedObject<SuppressLists, CallbackVars> {
    int lists;
    bool suppress;
};
struct SuppressLists_NetUpdateEnd : TypedObject<SuppressLists_NetUpdateEnd, CallbackVars> {};
}
namespace aw {
template<> csgo::hk::SpatialQuery* ModuleWithFactory<csgo::hk::SpatialQuery>::CreateModule();
template<> csgo::hk::SpatialPartition* ModuleWithFactory<csgo::hk::SpatialPartition>::CreateModule();
}
