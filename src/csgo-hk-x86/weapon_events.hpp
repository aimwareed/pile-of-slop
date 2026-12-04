#pragma once
#include "../aw-core-x86/typedobject.hpp"
#include <cstddef>

namespace aw::csgo::sdk {
class BaseEntity;
class BasePlayer;
class UserCmd;
class MoveHelper;
class AnimationLayer;
class RecvProp;
class RecvProxyData {
public:
    RecvProp* prop;
    std::byte fields4[4];
    int intValue;
};
}
namespace aw::csgo::hk {
struct AnimLayerVar : TypedObject<AnimLayerVar, CallbackVars> {
    bool callOriginal;
    sdk::RecvProxyData* data;
    sdk::AnimationLayer* ownerLayer;
    sdk::AnimationLayer* layer;
};
struct BaseViewModelSequence : TypedObject<BaseViewModelSequence, CallbackVars> {
    bool callOriginal;
    sdk::RecvProxyData* data;
    sdk::BaseEntity* viewModel;
    void* output;
};
struct RunCommand : TypedObject<RunCommand, CallbackVars> {
    sdk::UserCmd* command;
    sdk::BasePlayer* player;
    sdk::MoveHelper* helper;
    bool callOriginal, repeatOriginal;
};
}
