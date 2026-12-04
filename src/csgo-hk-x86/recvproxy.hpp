#pragma once
#include "effect_events.hpp"
#include "replication_events.hpp"
#include "../csgo-sdk-x86/recvproxy.hpp"

namespace aw::csgo::hk {
class RecvProxies : public Module<RecvProxies> {};
struct LowerBodyYawTarget : TypedObject<LowerBodyYawTarget, CallbackVars> {
    bool callOriginal;
    sdk::RecvProxyData* data;
    sdk::CSPlayer* player;
    float* output;
};

namespace impl {
template<class Event> struct LayerField : TypedObject<Event, CallbackVars> {
    bool callOriginal;
    sdk::RecvProxyData* data;
    sdk::AnimationLayer* owner;
    void* output;
};
struct LayerSequence : LayerField<LayerSequence> {};
struct LayerCycle : LayerField<LayerCycle> {};
struct LayerPlaybackRate : LayerField<LayerPlaybackRate> {};
struct LayerPrevCycle : LayerField<LayerPrevCycle> {};
struct LayerWeight : LayerField<LayerWeight> {};
struct LayerWeightDeltaRate : LayerField<LayerWeightDeltaRate> {};
struct LayerOrder : LayerField<LayerOrder> {};

template<class Event> class RecvProxyHook : public sdk::RecvProxy {
public:
    static void RunCallbacks(sdk::RecvProxyData* data, void* object, void* output);
    void ProxyCallback(Event& event);
    void RegisterCallback();
};

class RecvProxies : public hk::RecvProxies {
public:
    RecvProxies();
protected:
    template<class Event> void OnAnimLayerChanged(Event& event);
    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
private:
    int field8 = 0;
    RecvProxyHook<FlashDuration> flashDuration;
    RecvProxyHook<SmokeEffectTickBegin> smokeEffectTick;
    RecvProxyHook<BaseViewModelSequence> viewModelSequence;
    RecvProxyHook<TickBase> tickBase;
    RecvProxyHook<LowerBodyYawTarget> lowerBodyYaw;
    RecvProxyHook<GroundAccelLinearFracLastTime> groundAccel;
    RecvProxyHook<LayerSequence> sequence;
    RecvProxyHook<LayerCycle> cycle;
    RecvProxyHook<LayerPlaybackRate> playbackRate;
    RecvProxyHook<LayerPrevCycle> prevCycle;
    RecvProxyHook<LayerWeight> weight;
    RecvProxyHook<LayerWeightDeltaRate> weightDeltaRate;
    RecvProxyHook<LayerOrder> order;
};
#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(RecvProxies) == 116);
#endif
}
}

namespace aw {
template<> csgo::hk::RecvProxies* ModuleWithFactory<csgo::hk::RecvProxies>::CreateModule();
}
