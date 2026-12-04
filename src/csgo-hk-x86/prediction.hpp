#pragma once
#include "effect_events.hpp"
#include "prediction_events.hpp"
#include "replication_events.hpp"
#include "../aw-hk-x86/vtable.hpp"

namespace aw::csgo::hk {
struct PreEntityPacketReceived : TypedObject<PreEntityPacketReceived, CallbackVars> {
    int commandsAcknowledged, worldUpdatePacket, serverTicksElapsed;
};
struct PostEntityPacketReceived : TypedObject<PostEntityPacketReceived, CallbackVars> {};

class Prediction : public Module<Prediction> {
public:
    Prediction();
protected:
    static void __fastcall HkUpdate(sdk::Prediction*, int, int, bool, int, int);
    static void __fastcall HkPreEntityPacketReceived(sdk::Prediction*, int, int, int, int);
    static void __fastcall HkPostEntityPacketReceived(sdk::Prediction*);
    static void __fastcall HkPostNetworkDataReceived(sdk::Prediction*, int, int);
    static void __fastcall HkRunCommand(sdk::Prediction*, int, sdk::BasePlayer*, sdk::UserCmd*, sdk::MoveHelper*);
    static bool __fastcall HkInPrediction(sdk::Prediction*, int, sdk::BasePlayer*, EulerAngles*);
    static void HkInPredictionGate();

    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
    void OnUpdate(RunPrediction&);
    void OnPreEntityPacketReceived(PreEntityPacketReceived&);
    void OnPostEntityPacketReceived(PostEntityPacketReceived&);
    void OnPostNetworkDataReceived(PostNetworkDataReceived&);
    void OnRunCommand(RunCommand&);
private:
    aw::hk::VTable table;
    decltype(&HkUpdate) update = nullptr;
    decltype(&HkRunCommand) runCommand = nullptr;
    decltype(&HkPreEntityPacketReceived) preEntity = nullptr;
    decltype(&HkPostEntityPacketReceived) postEntity = nullptr;
    decltype(&HkPostNetworkDataReceived) postNetwork = nullptr;
    void* inPrediction = nullptr;
};
#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(Prediction) == 44);
#endif
}
