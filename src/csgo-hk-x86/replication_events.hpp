#pragma once
#include "weapon_events.hpp"
#include "../aw-core-x86/modulesystem.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"

namespace aw::csgo::sdk { enum class DataUpdateType : int; class NetChan; }
namespace aw::csgo::hk {
class BaseClientState : public Module<BaseClientState> {};
struct ConnectionStart : TypedObject<ConnectionStart, CallbackVars> { sdk::NetChan* channel; };
struct ProcessPacket : TypedObject<ProcessPacket, CallbackVars> {
    void* packet;
    bool hasHeader;
};
struct PacketStart : TypedObject<PacketStart, CallbackVars> {
    int incomingSequence, outgoingAcknowledged;
    bool callOriginal = true;
};
struct PacketEnd : TypedObject<PacketEnd, CallbackVars> { bool callOriginal = true; };
class BaseEntityList : public Module<BaseEntityList> {};
struct OnAddEntityCallback : TypedObject<OnAddEntityCallback, CallbackVars> {
    sdk::BaseEntity* entity;
    sdk::BaseHandle handle;
};
struct OnRemoveEntityCallback : TypedObject<OnRemoveEntityCallback, CallbackVars> {
    sdk::BaseEntity* entity;
    sdk::BaseHandle handle;
    bool callOriginal;
};
struct TickBase : TypedObject<TickBase, CallbackVars> {
    bool callOriginal;
    sdk::RecvProxyData* data;
    sdk::CSPlayer* player;
    int* output;
};
struct GroundAccelLinearFracLastTime : TypedObject<GroundAccelLinearFracLastTime, CallbackVars> {
    bool callOriginal;
    sdk::RecvProxyData* data;
    sdk::CSPlayer* player;
    float* output;
};
struct PlayerPostDataUpdate : TypedObject<PlayerPostDataUpdate, CallbackVars> {
    sdk::ClientNetworkable* networkable;
    sdk::DataUpdateType updateType;
};
struct PlayerLatchInterpVars : TypedObject<PlayerLatchInterpVars, CallbackVars> {
    sdk::CSPlayer* player;
    bool callOriginal;
    int flags;
};
struct PlayerSetupBones : TypedObject<PlayerSetupBones, CallbackVars> {
    sdk::ClientRenderable* renderable;
    Matrix3x4* output;
    int count, mask;
    float currentTime;
    bool result, callOriginal;
};
struct ReadPacketEntities : TypedObject<ReadPacketEntities, CallbackVars> {
    struct Frame { int fields0[4]; unsigned int transmitted[64]; };
    struct Update { int fields0[2]; Frame* frame; };
    Update* update;
};
struct PostNetworkDataReceived : TypedObject<PostNetworkDataReceived, CallbackVars> { int commandsAcknowledged; };
}

namespace aw {
template<> csgo::hk::BaseClientState* ModuleWithFactory<csgo::hk::BaseClientState>::CreateModule();
template<> csgo::hk::BaseEntityList* ModuleWithFactory<csgo::hk::BaseEntityList>::CreateModule();
}
