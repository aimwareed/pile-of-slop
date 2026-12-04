#include "recvproxy.hpp"
#include "../csgo-sdk-x86/classhelper.hpp"
#include <new>
#include <type_traits>

namespace aw {
template<> csgo::hk::RecvProxies* ModuleWithFactory<csgo::hk::RecvProxies>::CreateModule() {
    return new (std::nothrow) csgo::hk::impl::RecvProxies();
}
}

namespace aw::csgo::hk::impl {
namespace {
// The second argument of a receive proxy is the object owning the field.
template<class Event> constexpr auto ownerMember = &Event::owner;
template<> constexpr auto ownerMember<BaseViewModelSequence> = &BaseViewModelSequence::viewModel;
template<> constexpr auto ownerMember<SmokeEffectTickBegin> = &SmokeEffectTickBegin::projectile;
template<> constexpr auto ownerMember<FlashDuration> = &FlashDuration::player;
template<> constexpr auto ownerMember<TickBase> = &TickBase::player;
template<> constexpr auto ownerMember<GroundAccelLinearFracLastTime> = &GroundAccelLinearFracLastTime::player;
template<> constexpr auto ownerMember<LowerBodyYawTarget> = &LowerBodyYawTarget::player;
}

template<class Event>
void RecvProxyHook<Event>::RunCallbacks(sdk::RecvProxyData* data, void* object, void* output) {
    Event event;
    auto& owner = event.*ownerMember<Event>;
    owner = static_cast<std::remove_reference_t<decltype(owner)>>(object);
    event.data = data;
    event.output = static_cast<decltype(event.output)>(output);
    event.callOriginal = true;
    GetModuleSystem()->RunCallbacks(event);
}

template<class Event>
void RecvProxyHook<Event>::ProxyCallback(Event& event) {
    if (event.callOriginal) OrgProxyFn(event.data, event.*ownerMember<Event>, event.output);
}

template<class Event>
void RecvProxyHook<Event>::RegisterCallback() {
    GetModuleSystem()->RegisterCallback(this, 0, CallbackFlags::None, &RecvProxyHook::ProxyCallback);
}

RecvProxies::RecvProxies() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &RecvProxies::OnHook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &RecvProxies::OnUnhook);
    flashDuration.RegisterCallback();
    smokeEffectTick.RegisterCallback();
    viewModelSequence.RegisterCallback();
    tickBase.RegisterCallback();
    lowerBodyYaw.RegisterCallback();
    groundAccel.RegisterCallback();
    sequence.RegisterCallback();
    cycle.RegisterCallback();
    playbackRate.RegisterCallback();
    prevCycle.RegisterCallback();
    weight.RegisterCallback();
    weightDeltaRate.RegisterCallback();
    order.RegisterCallback();
}

template<class Event>
void RecvProxies::OnAnimLayerChanged(Event& event) {
    AnimLayerVar change;
    change.callOriginal = true;
    change.data = event.data;
    change.ownerLayer = event.owner;
    change.layer = static_cast<sdk::AnimationLayer*>(event.output);
    static_cast<ModuleSystem*>(mgr)->RunCallbacks(change);
}

void RecvProxies::OnHook(CommonHook&) {
    auto bind = [](auto& proxy, sdk::RecvTable* table, unsigned int hash) {
        proxy.Hook(sdk::GetRecvProp(table, hash), proxy.RunCallbacks);
    };
    auto* player = sdk::GetRecvTableInternal(0x8b5a9bc0);
    bind(flashDuration, player, 0x694f2335);
    bind(lowerBodyYaw, player, 0xf64ce26c);
    bind(groundAccel, player, 0x0ccd73d2);
    bind(smokeEffectTick, sdk::GetRecvTableInternal(0xb1cd6390), 0xb32e9abb);
    bind(viewModelSequence, sdk::GetRecvTableInternal(0x8c9587c4), 0xe2ab8734);
    auto* local = sdk::GetRecvProp(sdk::GetRecvTable(0xa20a9c95), 0xfc16e8bd);
    bind(tickBase, local->dataTable, 0xc27bacc1);

    auto* overlay = sdk::GetRecvProp(sdk::GetRecvTable(0x6d937fd4), 0x31b01ad2);
    auto* layers = sdk::GetRecvTable(overlay->dataTable, 0x91d07df1);
    auto* layer = layers->props[1].dataTable;
    auto listen = [&](auto method) {
        static_cast<ModuleSystem*>(mgr)->RegisterCallback(this, 0, CallbackFlags::Default, method);
    };
    listen(&RecvProxies::OnAnimLayerChanged<LayerSequence>);
    listen(&RecvProxies::OnAnimLayerChanged<LayerCycle>);
    listen(&RecvProxies::OnAnimLayerChanged<LayerPlaybackRate>);
    listen(&RecvProxies::OnAnimLayerChanged<LayerPrevCycle>);
    listen(&RecvProxies::OnAnimLayerChanged<LayerWeight>);
    listen(&RecvProxies::OnAnimLayerChanged<LayerWeightDeltaRate>);
    listen(&RecvProxies::OnAnimLayerChanged<LayerOrder>);
    bind(sequence, layer, 0xe2ab8734);
    bind(cycle, layer, 0xe7162c43);
    bind(playbackRate, layer, 0x6370d409);
    bind(prevCycle, layer, 0x5449d2d5);
    bind(weight, layer, 0x81491768);
    bind(weightDeltaRate, layer, 0x4eab7c83);
    bind(order, layer, 0x3b65d6f6);
}

void RecvProxies::OnUnhook(CommonUnhook&) {
    tickBase.Unhook();
    viewModelSequence.Unhook();
    flashDuration.Unhook();
    smokeEffectTick.Unhook();
    lowerBodyYaw.Unhook();
    groundAccel.Unhook();
    sequence.Unhook();
    cycle.Unhook();
    playbackRate.Unhook();
    prevCycle.Unhook();
    weight.Unhook();
    weightDeltaRate.Unhook();
    order.Unhook();
}

template class RecvProxyHook<BaseViewModelSequence>;
template class RecvProxyHook<FlashDuration>;
template class RecvProxyHook<GroundAccelLinearFracLastTime>;
template class RecvProxyHook<LowerBodyYawTarget>;
template class RecvProxyHook<SmokeEffectTickBegin>;
template class RecvProxyHook<TickBase>;
template class RecvProxyHook<LayerCycle>;
template class RecvProxyHook<LayerOrder>;
template class RecvProxyHook<LayerPlaybackRate>;
template class RecvProxyHook<LayerPrevCycle>;
template class RecvProxyHook<LayerSequence>;
template class RecvProxyHook<LayerWeight>;
template class RecvProxyHook<LayerWeightDeltaRate>;

template void RecvProxies::OnAnimLayerChanged(LayerCycle&);
template void RecvProxies::OnAnimLayerChanged(LayerOrder&);
template void RecvProxies::OnAnimLayerChanged(LayerPlaybackRate&);
template void RecvProxies::OnAnimLayerChanged(LayerPrevCycle&);
template void RecvProxies::OnAnimLayerChanged(LayerSequence&);
template void RecvProxies::OnAnimLayerChanged(LayerWeight&);
template void RecvProxies::OnAnimLayerChanged(LayerWeightDeltaRate&);
}
