#include "prediction.hpp"
#include "../csgo-sdk-x86/prediction.hpp"
#ifdef _MSC_VER
#include <intrin.h>
#endif

namespace aw::csgo::hk {
Prediction::Prediction() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    const auto flags = CallbackFlags::Default;
    system->RegisterCallback(this, 0, flags, &Prediction::OnHook);
    system->RegisterCallback(this, 0, flags, &Prediction::OnUnhook);
    system->RegisterCallback(this, 0, flags, &Prediction::OnUpdate);
    system->RegisterCallback(this, 0, flags, &Prediction::OnPreEntityPacketReceived);
    system->RegisterCallback(this, 0, flags, &Prediction::OnPostEntityPacketReceived);
    system->RegisterCallback(this, 0, flags, &Prediction::OnPostNetworkDataReceived);
    system->RegisterCallback(this, 0, flags, &Prediction::OnRunCommand);
}

void __fastcall Prediction::HkUpdate(sdk::Prediction*, int, int startFrame, bool valid,
                                     int incoming, int outgoing) {
    RunPrediction event;
    event.startFrame = startFrame;
    event.validFrame = valid;
    event.incomingAcknowledged = incoming;
    event.outgoingCommand = outgoing;
    GetModuleSystem()->RunCallbacks(event);
}

void __fastcall Prediction::HkPreEntityPacketReceived(sdk::Prediction*, int, int acknowledged,
                                                       int worldUpdate, int elapsed) {
    PreEntityPacketReceived event;
    event.commandsAcknowledged = acknowledged;
    event.worldUpdatePacket = worldUpdate;
    event.serverTicksElapsed = elapsed;
    GetModuleSystem()->RunCallbacks(event);
}

void __fastcall Prediction::HkPostEntityPacketReceived(sdk::Prediction*) {
    PostEntityPacketReceived event;
    GetModuleSystem()->RunCallbacks(event);
}

void __fastcall Prediction::HkPostNetworkDataReceived(sdk::Prediction*, int, int acknowledged) {
    PostNetworkDataReceived event;
    event.commandsAcknowledged = acknowledged;
    GetModuleSystem()->RunCallbacks(event);
}

void __fastcall Prediction::HkRunCommand(sdk::Prediction*, int, sdk::BasePlayer* player,
                                         sdk::UserCmd* command, sdk::MoveHelper* helper) {
    RunCommand event;
    event.command = command;
    event.player = player;
    event.helper = helper;
    event.callOriginal = true;
    event.repeatOriginal = false;
    GetModuleSystem()->RunCallbacks(event);
}

bool __fastcall Prediction::HkInPrediction(sdk::Prediction* prediction, int, sdk::BasePlayer* player,
                                           EulerAngles* angles) {
    InPrediction event;
    event.result = prediction->inPrediction;
    event.prediction = prediction;
    event.player = player;
    event.angles = angles;
#ifdef _MSC_VER
    event.callerStack = static_cast<const void* const*>(_AddressOfReturnAddress());
#else
    event.callerStack = static_cast<const void* const*>(__builtin_frame_address(0)) + 1;
#endif
    GetModuleSystem()->RunCallbacks(event);
    return event.result;
}

#if defined(_MSC_VER) && defined(_M_IX86)
#ifdef __clang__
__attribute__((naked))
#else
__declspec(naked)
#endif
void Prediction::HkInPredictionGate() {
    __asm {
        push ebx
        push esi
        call HkInPrediction
        ret
    }
}
#elif defined(__i386__)
__attribute__((naked)) void Prediction::HkInPredictionGate() {
    __asm__ volatile("pushl %%ebx\n\tpushl %%esi\n\tcall %c0\n\tret" : : "i" (&HkInPrediction));
}
#endif

void Prediction::OnHook(CommonHook&) {
    table.Hook(sdk::Prediction::Get());
    auto hook = [&](int slot, auto entry, auto& original) {
        table.HookMethod(slot, reinterpret_cast<void*>(entry), reinterpret_cast<void**>(&original));
    };
    hook(3, &HkUpdate, update);
    // Both packet registrations use slot 5 in the image.
    hook(5, &HkPreEntityPacketReceived, preEntity);
    hook(5, &HkPostEntityPacketReceived, postEntity);
    hook(6, &HkPostNetworkDataReceived, postNetwork);
    hook(19, &HkRunCommand, runCommand);
    hook(14, &HkInPredictionGate, inPrediction);
}

void Prediction::OnUnhook(CommonUnhook&) {
    table.Unhook();
}

void Prediction::OnUpdate(RunPrediction& event) {
    update(static_cast<sdk::Prediction*>(table.GetInstance()), 0, event.startFrame, event.validFrame,
           event.incomingAcknowledged, event.outgoingCommand);
}

void Prediction::OnPreEntityPacketReceived(PreEntityPacketReceived& event) {
    preEntity(static_cast<sdk::Prediction*>(table.GetInstance()), 0, event.commandsAcknowledged,
              event.worldUpdatePacket, event.serverTicksElapsed);
}

void Prediction::OnPostEntityPacketReceived(PostEntityPacketReceived&) {
    postEntity(static_cast<sdk::Prediction*>(table.GetInstance()));
}

void Prediction::OnPostNetworkDataReceived(PostNetworkDataReceived& event) {
    postNetwork(static_cast<sdk::Prediction*>(table.GetInstance()), 0, event.commandsAcknowledged);
}

void Prediction::OnRunCommand(RunCommand& event) {
    auto forward = [&] {
        runCommand(static_cast<sdk::Prediction*>(table.GetInstance()), 0, event.player, event.command, event.helper);
    };
    if (event.callOriginal) forward();
    if (event.repeatOriginal) forward();
}
}
