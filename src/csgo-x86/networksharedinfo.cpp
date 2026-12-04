#include "networksharedinfo.hpp"
#include "esp_extender.hpp"
#include "../aw-core-x86/crc32.hpp"
#include "../aw-core-x86/simplerandom.hpp"
#include "../aw-net-x86/staticbufferbase.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include <algorithm>
#include <cstring>

namespace aw::msg {
template<> net::Buffer& operator>>(net::Buffer& buffer, Vector<NetworkSharedPlayer, 64>& players) {
    players.values.clear();
    unsigned count = 0;
    buffer.ReadData(&count, sizeof(count));
    if (buffer.IsOverflowed() || !count) return buffer;
    if (count > 64) {
        buffer.SetOverflowed();
        return buffer;
    }
    players.values.resize(count);
    for (auto& player : players.values) {
        buffer.ReadData(&player.index, sizeof(player.index));
        buffer.ReadData(&player.x, sizeof(player.x));
        buffer.ReadData(&player.y, sizeof(player.y));
        buffer.ReadData(&player.z, sizeof(player.z));
    }
    return buffer;
}
}

namespace aw::csgo::mod::impl {
namespace {
constexpr unsigned playerListID = 0x2af4b18d;
struct MessageHeader { unsigned type, key, checksum; };
static_assert(sizeof(MessageHeader) == 12);
}

void NetworkSharedInfo::DecryptData(unsigned key, unsigned char* bytes, unsigned size) {
    for (unsigned i = 0; i < size; ++i) {
        bytes[i] ^= static_cast<unsigned char>(key >> (8 * (i & 3)));
        bytes[i] -= SimpleRandomByte(i);
    }
}

void NetworkSharedInfo::EncryptData(unsigned key, unsigned char* bytes, unsigned size) {
    for (unsigned i = 0; i < size; ++i) {
        bytes[i] += SimpleRandomByte(i);
        bytes[i] ^= static_cast<unsigned char>(key >> (8 * (i & 3)));
    }
}

void NetworkSharedInfo::ProcessMessageData(unsigned char* bytes, unsigned size) {
    if (size <= sizeof(MessageHeader)) return;
    net::StaticBufferBase buffer(bytes, size);
    MessageHeader header{};
    buffer.ReadData(&header, sizeof(header));
    auto* payload = buffer.GetPosPtr();
    const unsigned length = buffer.GetRemaining();
    DecryptData(header.key, payload, length);
    if (Crc32(payload, length) != header.checksum || header.type != playerListID) return;
    msg::NetworkSharedPlayerList list{};
    buffer.ReadData(&list.serverTick, sizeof(list.serverTick));
    buffer >> list.players;
    ProcessPlayerInfo(list);
}

void NetworkSharedInfo::ProcessPlayerInfo(msg::NetworkSharedPlayerList& list) {
    const int tolerance = static_cast<int>(0.125f / sdk::GlobalVars::Client().interval_per_tick + 0.5f);
    if (list.serverTick > sdk::GetClientState()->serverTick + tolerance) return;
    for (const auto& player : list.players.values) {
        auto* track = g_entityExtender->GetEntityTrack(player.index);
        if (!track || track->sharedServerTick >= list.serverTick) continue;
        track->sharedServerTick = list.serverTick;
        track->lastUpdate = g_entityExtender->GetCurrentTime();
        track->origin = {static_cast<float>(player.x), static_cast<float>(player.y), static_cast<float>(player.z)};
    }
}

template<> void NetworkSharedInfo::SendMessage(NetworkSharedFilter& filter, msg::NetworkSharedPlayerList& list) {
    net::StaticBufferStack<1500> buffer;
    MessageHeader header{playerListID, static_cast<unsigned>(SimpleRandomBase32{}.Rand32()), 0};
    buffer.WriteData(&header, sizeof(header));
    buffer.WriteData(&list.serverTick, sizeof(list.serverTick));
    const unsigned count = static_cast<unsigned>(std::min<std::size_t>(list.players.values.size(), 64));
    buffer.WriteData(&count, sizeof(count));
    for (unsigned i = 0; i < count; ++i) {
        const auto& player = list.players.values[i];
        buffer.WriteData(&player.index, sizeof(player.index));
        buffer.WriteData(&player.x, sizeof(player.x));
        buffer.WriteData(&player.y, sizeof(player.y));
        buffer.WriteData(&player.z, sizeof(player.z));
    }
    auto* payload = buffer.GetOffsetPtr(sizeof(header));
    const unsigned length = buffer.GetPos() - sizeof(header);
    header.checksum = Crc32(payload, length);
    std::memcpy(buffer.GetOffsetPtr(offsetof(MessageHeader, checksum)), &header.checksum, sizeof(header.checksum));
    EncryptData(header.key, payload, length);
    SendMessageData(filter, buffer.GetRawPtr(), buffer.GetPos());
}
}
