#include "fakelatency.hpp"
#include "common_modules.hpp"
#include "common_ui.hpp"
#include "../aw-hk-x86/inputbase.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/keybox.hpp"
#include "../aw-ui-x86/slider.hpp"
#include "../csgo-hk-x86/netmessage.hpp"
#include "../csgo-hk-x86/spatial.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <algorithm>
#include <new>

namespace aw {
template<> csgo::mod::FakeLatency* ModuleWithFactory<csgo::mod::FakeLatency>::CreateModule() {
    return new (std::nothrow) csgo::mod::impl::FakeLatency();
}
}

namespace aw::csgo::mod::impl {
FakeLatency::FakeLatency() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, -1, CallbackFlags::Default, &FakeLatency::OnSendDatagram);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &FakeLatency::OnNetUpdateEnd);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &FakeLatency::OnNetChannelCreated);
}

void FakeLatency::OnNetChannelCreated(hk::NetChannelCreated&) {
    lastSequence = 0;
    samples.fill({});
}

void FakeLatency::OnNetUpdateEnd(hk::SuppressLists_NetUpdateEnd&) {
    const auto* channel = sdk::GetNetChan();
    if (!channel || channel->outgoingSequence <= lastSequence) return;
    lastSequence = channel->outgoingSequence;
    std::move_backward(samples.begin(), samples.end() - 1, samples.end());
    samples.front() = {sdk::GlobalVars::Client().realtime, lastSequence, channel->reliableState};
}

void FakeLatency::OnSendDatagram(hk::SendDatagram& event) {
    if (!g_menuMisc->IsMasterEnabled() || !g_menuMiscEnhancement->latencyEnabled->GetValue()) return;
    const auto key = g_menuMiscEnhancement->latencyKey->GetValue();
    if (key != aw::hk::Button::None && !g_input->IsButtonDownFiltered(key)) return;

    auto* engine = sdk::EngineClient::Get();
    auto* channel = engine->vtable->getNetChannelInfo(engine);
    const float targetDelay = g_menuMiscEnhancement->latencyAmount->GetValue() * 0.001f;
    const float currentDelay = channel->vtable->getLatency(channel, 0);
    const float desiredDelay = targetDelay - currentDelay;
    const float realtime = sdk::GlobalVars::Client().realtime;

    for (const auto& sample : samples) {
        if (sample.realtime == 0.0f) continue;
        const float age = realtime - sample.realtime;
        if (age < desiredDelay || age >= 1.5f) continue;
        event.channel->outgoingSequence = sample.sequence;
        event.channel->reliableState = sample.reliableState;
        return;
    }
}
}
