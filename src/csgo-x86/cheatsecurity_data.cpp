#include "cheatsecurity.hpp"
#include "common_modules.hpp"
#include "common_ui.hpp"
#include "localmove.hpp"
#include "serveranticheat.hpp"
#include "../aw-core-x86/angletype.hpp"
#include "../aw-core-x86/crc32.hpp"
#include "../aw-core-x86/findpattern.hpp"
#include "../aw-core-x86/errorhandler.hpp"
#include "../aw-core-x86/ldrentry.hpp"
#include "../aw-core-x86/processmodule.hpp"
#include "../aw-core-x86/rawhasher.hpp"
#include "../aw-core-x86/string.hpp"
#include "../aw-core-x86/x86rel.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../csgo-hk-x86/netmessage.hpp"
#include "../csgo-hk-x86/steamgc.hpp"
#include "../csgo-sdk-x86/gamerules.hpp"
#include "../csgo-hk-x86/csplayer.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include "../csgo-sdk-x86/sdk.hpp"
#include "../csgo-sdk-x86/memalloc.hpp"
#include "../csgo-sdk-x86/usercmd.hpp"
#include "../csgo-sdk-x86/view.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>
#include <unordered_set>

namespace aw::csgo::hk { struct ConnectionStart; struct FrameEnd; struct SendGCMsg; }

namespace aw::csgo::sdk {
class SVCMsg_GameEventList;
class SVCMsg_ServerInfo;
class NETMsg_SetConVar;
class CLCMsg_CmdKeyValues;
class CLCMsg_ListenEvents;
class CLCMsg_RespondCvarValue;

class Steam3Client {
public:
    static unsigned int __init_s_instance();
    static unsigned int __init_m_bGSSecure();
    static unsigned int s_instance, m_bGSSecure;
};

unsigned int Steam3Client::__init_s_instance() {
    const auto& engine = GetCachedModuleInfo(0x65b679de);
    const auto match = FindPattern(engine.textStart, engine.textSize,
        {0xb9, 0x00, 0x00, 0x00, 0x00, 0x50, 0xe8, 0x00, 0x00, 0x00, 0x00, 0x8b,
         0x75, 0x00, 0x8b, 0xce, 0x6a, 0x00, 0xff, 0x75, 0x00, 0xe8, 0x00, 0x00,
         0x00, 0x00, 0x8b, 0x45, 0x00, 0x85, 0xc0, 0x74, 0x00, 0xc1, 0xe0, 0x00,
         0x8b, 0xce, 0x50, 0x8d, 0x85},
        {0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff,
         0xff, 0x00, 0xff, 0xff, 0xff, 0x00, 0xff, 0xff, 0x00, 0xff, 0x00, 0x00,
         0x00, 0x00, 0xff, 0xff, 0x00, 0xff, 0xff, 0xff, 0x00, 0xff, 0xff, 0x00,
         0xff, 0xff, 0xff, 0xff, 0xff}, true);

    // The first instruction loads the instance address as an immediate operand.
    unsigned int instance;
    std::memcpy(&instance, reinterpret_cast<const void*>(match + 1), sizeof(instance));
    return instance;
}

unsigned int Steam3Client::__init_m_bGSSecure() {
    const auto& engine = GetCachedModuleInfo(0x65b679de);
    const auto match = FindPattern(engine.textStart, engine.textSize,
        {0x88, 0x87, 0x00, 0x00, 0x00, 0x00, 0x39, 0x9f, 0x00, 0x00, 0x00, 0x00,
         0x75, 0x00, 0x39, 0xb7, 0x00, 0x00, 0x00, 0x00, 0x75, 0x00, 0x83, 0xbf,
         0x00, 0x00, 0x00, 0x00, 0x00, 0x74, 0x00, 0x8b, 0x45, 0x00, 0x8b, 0x8f,
         0x00, 0x00, 0x00, 0x00, 0x89, 0x08, 0x8d, 0x87, 0x00, 0x00, 0x00, 0x00,
         0xff, 0xb7, 0x00, 0x00, 0x00, 0x00, 0x50},
        {0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,
         0xff, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0xff, 0xff,
         0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0xff, 0xff, 0x00, 0xff, 0xff,
         0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,
         0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff}, true);

    // The first instruction addresses the flag relative to the client instance.
    unsigned int offset;
    std::memcpy(&offset, reinterpret_cast<const void*>(match + 2), sizeof(offset));
    return offset;
}

unsigned int Steam3Client::s_instance = __init_s_instance();
unsigned int Steam3Client::m_bGSSecure = __init_m_bGSSecure();

template<> class NetMessagePB<SVCMsg_GameEventList> : public NetMessage {
public:
    struct Descriptor {
        unsigned int fields0[2];
        std_string* name;
        unsigned int fields12[4];
        int eventId;
    };
    Descriptor** descriptors;
    unsigned int count;
};

template<> class NetMessagePB<SVCMsg_ServerInfo> : public NetMessage {
public:
    unsigned char fields12[13];
    unsigned char valveDedicated;
};

template<> class NetMessagePB<NETMsg_SetConVar> : public NetMessage {
public:
    struct Entry {
        unsigned int fields0[3];
        std_string* value;
    };
    struct List {
        unsigned int fields0[2];
        Entry** entries;
        unsigned int count;
    };
    List* variables;
};

template<> class NetMessagePB<CLCMsg_CmdKeyValues> : public NetMessage {
public:
    std_string* data;
};

template<> class NetMessagePB<CLCMsg_ListenEvents> : public NetMessage {
public:
    unsigned int* eventBits;
    unsigned int wordCount;
};

template<> class NetMessagePB<CLCMsg_RespondCvarValue> : public NetMessage {
public:
    int result;
    std_string* name;
    std_string* value;
};

unsigned int __init_g_NetMsgGetCVarUsingDictionary();
unsigned int g_NetMsgGetCVarUsingDictionary = __init_g_NetMsgGetCVarUsingDictionary();

unsigned int __init_g_NetMsgGetCVarUsingDictionary() {
    constexpr unsigned char pattern[] = {
        0xf6, 0x41, 0x00, 0x00, 0x74, 0x00, 0x8b, 0x41, 0x00, 0x83, 0x78, 0x00,
        0x00, 0x0f, 0x82, 0x00, 0x00, 0x00, 0x00, 0x8b, 0x00, 0xc3, 0x8b, 0x41,
        0x00, 0x83, 0xf8, 0x00, 0x0f, 0x87, 0x00, 0x00, 0x00, 0x00, 0xff, 0x24,
        0x85, 0x00, 0x00, 0x00, 0x00, 0xb8, 0x00, 0x00, 0x00, 0x00, 0xc3, 0xb8,
        0x00, 0x00, 0x00, 0x00, 0xc3
    };
    constexpr unsigned char mask[] = {
        0xff, 0xff, 0x00, 0x00, 0xff, 0x00, 0xff, 0xff, 0x00, 0xff, 0xff, 0x00,
        0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff,
        0x00, 0xff, 0xff, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff,
        0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff,
        0x00, 0x00, 0x00, 0x00, 0xff
    };
    const auto& engine = GetCachedModuleInfo(0x65b679de);
    return FindPattern(engine.textStart, engine.textSize, pattern, mask,
                       static_cast<unsigned int>(sizeof(pattern)), true);
}
}

namespace aw::csgo::mod {
bool CheatSecurity::IsAntiUntrustedValveDS() {
    return IsValveDS() && IsAntiUntrusted();
}
}

namespace aw::csgo::mod::impl {
struct UserExtraDataModuleList {
    std::byte fields0[640];
    int field640;
    std::byte fields644[128];
    int field772;
    int field776;
};
static_assert(sizeof(UserExtraDataModuleList) == 780);

namespace {
constexpr unsigned int detectedGameEvents[] = {
    0x57075f7eu, 0xc4c32bc3u, 0x4e5ffcb4u, 0x96548007u, 0xb0b1454du, 0x81e8dd46u, 0x1a68c52cu, 0xf59f7e11u,
    0x523962d9u, 0xc787a299u, 0x8deb4c17u, 0xcf3687f8u, 0xe9908d68u, 0x2d618858u, 0xad4a2c00u, 0x1ba62074u,
    0xd978e965u, 0x8e984b7cu, 0x9eb283f9u, 0x2a42c40du, 0x237f4f50u, 0xbed6d119u, 0xf9d6fd94u, 0x0b5d0393u,
    0x6b69580bu, 0xe176b5d7u, 0x37007effu, 0x94ce90a9u, 0x6647d985u, 0xd8a8663cu, 0x3410a913u, 0x31f82364u,
    0x42ac568bu, 0x17b7e15fu, 0x00ebb484u, 0x3f24c942u, 0x6f3d631du, 0x926cd12du, 0x5b87a51fu, 0xf63619dau,
    0x2d0fcdc9u, 0x92d2db2cu, 0x5dab291du, 0x43dc6075u, 0x8716b061u, 0xa7698994u, 0x8ff32280u, 0x0d1a19f0u,
    0x012824c8u, 0xffe13784u, 0x23d3f77cu, 0x05a90861u, 0x5f346049u, 0xd7f805cdu, 0x53548f9fu, 0x5a96c1e5u,
    0xb1e98050u, 0x689cfd1du, 0xee7968ffu, 0x9c313900u, 0xab10f4c3u, 0x3d304fd1u, 0xe96bfe17u, 0xee500cdau,
    0x80ea4dcau, 0x1192ee5au, 0x15e8daddu, 0xecd7d72fu, 0x1f3153ceu, 0x4a9d9a90u, 0xd29f9c09u, 0x9f82d119u,
    0x05a95625u, 0x1df5f30au, 0x40966b31u, 0x9da60b48u, 0x1c969056u, 0x1c4fa2f5u, 0x1f860c57u, 0xe374f72bu,
    0xe280a397u, 0xf159a9e6u, 0xf3a6cd1du, 0x61d55597u, 0x7387251au, 0x906e76d0u, 0x84d7b5b4u, 0xb463b9e7u,
    0xed98f524u, 0x55841e26u, 0x65a9e8a6u, 0xb03c6e90u, 0x4e3d3a61u, 0x2bcc98c3u, 0xfee0bdafu, 0xbe672eb8u,
    0x00000000u, 0x73536f91u, 0x34ca2eeeu, 0x73461ca8u, 0xde2eb708u, 0xd8175bbfu, 0xed23f1d2u, 0x440ab758u
};
}

class CheatSecurity : public mod::CheatSecurity {
public:
    CheatSecurity();
    ~CheatSecurity() override;
    bool IsValveDS() override;
    bool IsValveViewDeltaLimit() override;
    bool IsAntiUntrusted() override;
    bool IsAntiSMAC() override;
    bool IsServerInsecure() override;
    int GetFreezeTickCount(int tick) override;
    void AddDetectedGameEvent(unsigned int hash) override;
    void ValidateUserCmd(sdk::UserCmd*) override;
protected:
    static bool __cdecl EnumGameRootDirCallback(_LDR_DATA_TABLE_ENTRY*, std::string* root);
    static bool __cdecl EnumDisarmUserExtraDataCallback(_LDR_DATA_TABLE_ENTRY*, std::string* root);
    static UserExtraDataModuleList* __cdecl GetUserExtraDataModuleList(
        unsigned int base, unsigned int size, bool required);
    void OnInit(CommonInit&);
    void OnSendNetMsg(hk::SendNetMsg&);
    void OnSendGCMsg(hk::SendGCMsg&);
    void OnFrameEnd(hk::FrameEnd&);
    void OnPreFinishMove(LocalFinishMove&);
    void OnPostFinishMove(LocalFinishMove&);
    void OnConnectionStart(hk::ConnectionStart&);
    void OnParseNetMsg(hk::ParseNetMsg&);
    void OnSVCMsgGameEventList(sdk::NetMessagePB<sdk::SVCMsg_GameEventList>*);
    void OnSVCMsgServerInfo(sdk::NetMessagePB<sdk::SVCMsg_ServerInfo>*);
    void OnNETMsgSetConVar(sdk::NetMessagePB<sdk::NETMsg_SetConVar>*);
    bool OnCLCMsgCmdKeyValues(sdk::NetMessagePB<sdk::CLCMsg_CmdKeyValues>*);
    bool OnCLCMsgListenEvents(sdk::NetMessagePB<sdk::CLCMsg_ListenEvents>*);
    bool OnCLCMsgRespondCvarValue(sdk::NetMessagePB<sdk::CLCMsg_RespondCvarValue>*);
    void DisarmReturnAddressChecks();
    void RestoreCSPlayerVTable();
private:
    void RegisterCallbacks();
    // Inline blocks in ValidateUserCmd, in their original execution order.
    void ClampCommandViewForServer(sdk::UserCmd&);
    void ValidateCommandButtons(sdk::UserCmd&);
    static void InitCommandValidationLookup();
    using EventSet = std::unordered_set<unsigned int, RawHasher<unsigned int>>;
    unsigned int fields8[2]{};
    EventSet detectedEvents;
    ServerAntiCheat server;
};

// Registration precedes construction of the event set and the server record.
CheatSecurity::CheatSecurity() : detectedEvents((RegisterCallbacks(), EventSet{})) {}

void CheatSecurity::RegisterCallbacks() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    auto listen = [&](int priority, auto callback) {
        system->RegisterCallback(this, priority, CallbackFlags::Default, callback);
    };
    listen(std::numeric_limits<int>::min(), &CheatSecurity::OnInit);
    listen(-1, &CheatSecurity::OnSendNetMsg);
    listen(1, &CheatSecurity::OnParseNetMsg);
    listen(-1, &CheatSecurity::OnSendGCMsg);
    listen(0, &CheatSecurity::OnFrameEnd);
    listen(0, &CheatSecurity::OnConnectionStart);
    listen(std::numeric_limits<int>::min(), &CheatSecurity::OnPreFinishMove);
    listen(std::numeric_limits<int>::max(), &CheatSecurity::OnPostFinishMove);
}

CheatSecurity::~CheatSecurity() = default;

void CheatSecurity::OnInit(CommonInit&) {
    // DisarmReturnAddressChecks();
    // detectedEvents = EventSet(std::begin(detectedGameEvents), std::end(detectedGameEvents));
}

void CheatSecurity::DisarmReturnAddressChecks() {
    ProcessModuleInfo modules[4];
    modules[0].Init(0xc9f4e76b, true, true);
    modules[1].Init(0x65b679de, true, true);
    modules[2].Init(0x47e07ea8, true, true);
    modules[3].Init(0x56ea65e9, true, true);
    for (auto& module : modules)
        GetUserExtraDataModuleList(module.textStart, module.textSize, true);

    constexpr unsigned char markerPattern[] = {
        0xba, 0x00, 0x00, 0x00, 0x00, 0x8b, 0xce, 0xff, 0x75, 0x00, 0xe8, 0x00,
        0x00, 0x00, 0x00, 0x83, 0xc4, 0x00, 0x84, 0xc0, 0x75, 0x00, 0xff, 0x75,
        0x00, 0xff, 0x75, 0x00, 0x56, 0xff, 0x15, 0x00, 0x00, 0x00, 0x00, 0x83,
        0xc4, 0x00, 0x5e, 0x5d, 0xc3
    };
    constexpr unsigned char markerMask[] = {
        0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0x00, 0xff, 0x00,
        0x00, 0x00, 0x00, 0xff, 0xff, 0x00, 0xff, 0xff, 0xff, 0x00, 0xff, 0xff,
        0x00, 0xff, 0xff, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff,
        0xff, 0x00, 0xff, 0xff, 0xff
    };
    const auto marker = FindPattern(modules[1].textStart, modules[1].textSize,
                                    markerPattern, markerMask,
                                    static_cast<unsigned int>(sizeof(markerPattern)), true);
    unsigned int identity;
    std::memcpy(&identity, reinterpret_cast<const void*>(marker + 1), sizeof(identity));
    if (std::strcmp(reinterpret_cast<const char*>(identity), "UserExtraData") != 0)
        ErrorHandler("Generic");

    std::string gameRoot;
    EnumPebModuleEntries(reinterpret_cast<bool (*)(_LDR_DATA_TABLE_ENTRY*, void*)>(
                             &CheatSecurity::EnumGameRootDirCallback), &gameRoot);
    EnumPebModuleEntries(reinterpret_cast<bool (*)(_LDR_DATA_TABLE_ENTRY*, void*)>(
                             &CheatSecurity::EnumDisarmUserExtraDataCallback), &gameRoot);
}

bool __cdecl CheatSecurity::EnumDisarmUserExtraDataCallback(
    _LDR_DATA_TABLE_ENTRY* entry, std::string* root) {
    const auto* full = reinterpret_cast<const LdrEntryFull*>(entry);
    const auto path = UTF16ToUTF8(&full->FullDllName);
    if (path.size() < root->size() || path.compare(0, root->size(), *root) != 0) return true;

    unsigned int text = 0, size = 0;
    if (!GetModuleSection(static_cast<unsigned int>(reinterpret_cast<std::uintptr_t>(entry->DllBase)),
                          0xa21c1ea3, &text, &size, false))
        return true;
    auto* list = GetUserExtraDataModuleList(text, size, false);
    if (list) {
        if (list->field640 == 0) list->field640 = 2;
        *reinterpret_cast<unsigned int*>(list->fields0) = 0;
        *reinterpret_cast<unsigned int*>(list->fields0 + 4) = 0xffffffffu;
    }
    return true;
}

UserExtraDataModuleList* __cdecl CheatSecurity::GetUserExtraDataModuleList(
    unsigned int base, unsigned int size, bool required) {
    constexpr unsigned char firstPattern[] = {
        0x56, 0x8b, 0x71, 0x00, 0xb8, 0x00, 0x00, 0x00, 0x00, 0x03, 0xf1, 0x66,
        0x39, 0x46, 0x00, 0x75, 0x00, 0x53, 0x8b, 0x5e, 0x00, 0x57, 0x8b, 0x7e,
        0x00, 0x03, 0xf9, 0x03, 0xdf, 0xe8, 0x00, 0x00, 0x00, 0x00, 0x33, 0xc9,
        0x8b, 0x90, 0x00, 0x00, 0x00, 0x00, 0x85, 0xd2, 0x7e, 0x00, 0x66, 0x90
    };
    constexpr unsigned char firstMask[] = {
        0xff, 0xff, 0xff, 0x00, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff,
        0xff, 0xff, 0x00, 0xff, 0x00, 0xff, 0xff, 0xff, 0x00, 0xff, 0xff, 0xff,
        0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff,
        0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0xff, 0xff
    };
    constexpr unsigned char secondPattern[] = {
        0x53, 0x56, 0x8b, 0x35, 0x00, 0x00, 0x00, 0x00, 0x8b, 0xda, 0x57, 0x8b,
        0xf9, 0x85, 0xf6, 0x75, 0x00, 0xa1, 0x00, 0x00, 0x00, 0x00, 0x68, 0x00,
        0x00, 0x00, 0x00, 0x8b, 0x08, 0x8b, 0x01, 0xff, 0x50, 0x00, 0x8b, 0xf0,
        0x85, 0xf6, 0x74, 0x00, 0xc7, 0x86, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0xc7, 0x86, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0xc7, 0x86, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xeb, 0x00,
        0x33, 0xf6, 0x89, 0x35, 0x00, 0x00, 0x00, 0x00, 0x8b, 0x8e, 0x00, 0x00,
        0x00, 0x00, 0x33, 0xc0, 0x85, 0xc9
    };
    constexpr unsigned char secondMask[] = {
        0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff,
        0xff, 0xff, 0xff, 0xff, 0x00, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00,
        0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0xff, 0xff,
        0xff, 0xff, 0xff, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00,
        0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0x00, 0x00,
        0x00, 0x00, 0xff, 0xff, 0xff, 0xff
    };

    UserExtraDataModuleList** slot = nullptr;
    const auto first = FindPattern(base, size, firstPattern, firstMask,
                                   static_cast<unsigned int>(sizeof(firstPattern)), false);
    if (first) {
        const auto call = GetCallAddress(first + 29);
        if (*reinterpret_cast<const int*>(call + 15) == 780 &&
            *reinterpret_cast<const int*>(call + 32) == 640 &&
            *reinterpret_cast<const int*>(call + 42) == 772 &&
            *reinterpret_cast<const int*>(call + 52) == 776) {
            std::memcpy(&slot, reinterpret_cast<const void*>(call + 1), sizeof(slot));
        }
    }
    if (!slot) {
        const auto second = FindPattern(base, size, secondPattern, secondMask,
                                        static_cast<unsigned int>(sizeof(secondPattern)), false);
        if (second &&
            *reinterpret_cast<const int*>(second + 23) == 780 &&
            *reinterpret_cast<const int*>(second + 42) == 640 &&
            *reinterpret_cast<const int*>(second + 52) == 772 &&
            *reinterpret_cast<const int*>(second + 62) == 776) {
            std::memcpy(&slot, reinterpret_cast<const void*>(second + 4), sizeof(slot));
        }
    }
    if (!slot) {
        if (required) ErrorHandler("Generic");
        return nullptr;
    }
    if (*slot) return *slot;

    auto* allocator = sdk::GetMemAlloc();
    auto* result = static_cast<UserExtraDataModuleList*>(allocator->vtable->allocate(allocator, 780));
    result->field640 = 0;
    result->field772 = 0;
    result->field776 = 0;
    *slot = result;
    return result;
}

bool __cdecl CheatSecurity::EnumGameRootDirCallback(_LDR_DATA_TABLE_ENTRY* entry, std::string* root) {
    const auto* names = reinterpret_cast<const LdrEntryFull*>(entry);
    if (!AnsiLowerCompare(UTF16ToUTF8(&names->BaseDllName), "engine.dll")) return true;

    *root = UTF16ToUTF8(&names->FullDllName);
    for (int i = 0; i < 2; ++i) {
        const auto separator = root->find_last_of("/\\");
        if (separator == std::string::npos) break;
        root->erase(separator);
    }
    return false;
}

void CheatSecurity::OnPreFinishMove(LocalFinishMove& event) {
    ValidateUserCmd(event.command);
}

void CheatSecurity::OnFrameEnd(hk::FrameEnd&) {
    RestoreCSPlayerVTable();
}

void CheatSecurity::OnSendGCMsg(hk::SendGCMsg& event) {
    if (static_cast<unsigned short>(event.type) == 9144) event.callOriginal = false;
}

void CheatSecurity::OnSendNetMsg(hk::SendNetMsg& event) {
    bool accepted = true;
    switch (event.message->vtable->getType(event.message)) {
    case 12:
        accepted = OnCLCMsgListenEvents(
            reinterpret_cast<sdk::NetMessagePB<sdk::CLCMsg_ListenEvents>*>(event.message));
        break;
    case 13:
        accepted = OnCLCMsgRespondCvarValue(
            reinterpret_cast<sdk::NetMessagePB<sdk::CLCMsg_RespondCvarValue>*>(event.message));
        break;
    case 18:
        accepted = OnCLCMsgCmdKeyValues(
            reinterpret_cast<sdk::NetMessagePB<sdk::CLCMsg_CmdKeyValues>*>(event.message));
        break;
    default:
        return;
    }
    if (!accepted) event.send = false;
}

void CheatSecurity::ValidateUserCmd(sdk::UserCmd* command) {
    auto& view = command->viewAngles;
    if (view.IsNan()) {
        view.Clear();
    } else {
        view.Normalize();
        ClampCommandViewForServer(*command);
    }

    // The unconditional movement checks begin at RVA 0x1b847a.
    const auto limitMovement = [](float value, float limit) {
        return std::isnan(value) ? 0.0f : std::clamp(value, -limit, limit);
    };
    command->forwardMove = limitMovement(command->forwardMove, 450.0f);
    command->sideMove = limitMovement(command->sideMove, 450.0f);
    command->upMove = limitMovement(command->upMove, 320.0f);

    ValidateCommandButtons(*command);
    std::memcpy(command->savedViewAngles, &command->viewAngles, sizeof(command->savedViewAngles));
    command->savedButtons = command->buttons;
    InitCommandValidationLookup();
}

void CheatSecurity::ClampCommandViewForServer(sdk::UserCmd& command) {
    const bool valveDS = IsValveDS();
    const bool clampView = valveDS || IsAntiUntrusted();
    if (!clampView) return;

    command.viewAngles.pitch = std::clamp(command.viewAngles.pitch, -89.0f, 89.0f);
    command.viewAngles.yaw = std::clamp(command.viewAngles.yaw, -180.0f, 180.0f);
    const bool zeroRoll = valveDS ? IsAntiUntrusted() : IsAntiSMAC();
    command.viewAngles.roll = zeroRoll ? 0.0f
                                      : std::clamp(command.viewAngles.roll, -45.0f, 45.0f);
}

void CheatSecurity::ValidateCommandButtons(sdk::UserCmd& command) {
    if ((IsValveDS() && IsAntiUntrusted()) || IsAntiSMAC())
        command.buttons &= ~0x400000;
}

void CheatSecurity::InitCommandValidationLookup() {
    constexpr unsigned char pattern[] = {
        0x8b, 0x46, 0x30, 0x89, 0x46, 0x58, 0xf3, 0x0f, 0x00, 0x00, 0x00, 0x8b,
        0x01, 0xf3, 0x0f, 0x11, 0x46, 0x4c, 0xf3, 0x0f, 0x10, 0x45, 0xec, 0xf3,
        0x0f, 0x11, 0x46, 0x50
    };
    constexpr unsigned char mask[] = {
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0xff,
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
        0xff, 0xff, 0xff, 0xff
    };
    static const auto lookup = FindPattern(
        sdk::clientdll.textStart, sdk::clientdll.textSize, pattern, mask,
        static_cast<unsigned int>(sizeof(pattern)), true);
    (void)lookup;
}

void CheatSecurity::OnConnectionStart(hk::ConnectionStart&) {
    server = ServerAntiCheat{};
}

void CheatSecurity::AddDetectedGameEvent(const unsigned int hash) {
    if (detectedEvents.find(hash) == detectedEvents.end())
        detectedEvents.emplace(hash);
}

void CheatSecurity::OnParseNetMsg(hk::ParseNetMsg& event) {
    auto* message = event.message;
    switch (message->vtable->getType(message)) {
    case 6:
        OnNETMsgSetConVar(static_cast<sdk::NetMessagePB<sdk::NETMsg_SetConVar>*>(message));
        break;
    case 8:
        OnSVCMsgServerInfo(static_cast<sdk::NetMessagePB<sdk::SVCMsg_ServerInfo>*>(message));
        break;
    case 30:
        OnSVCMsgGameEventList(static_cast<sdk::NetMessagePB<sdk::SVCMsg_GameEventList>*>(message));
        break;
    }
}

void CheatSecurity::OnSVCMsgGameEventList(sdk::NetMessagePB<sdk::SVCMsg_GameEventList>* message) {
    for (unsigned int i = 0; i < message->count; ++i) {
        const auto& descriptor = *message->descriptors[i];
        const int id = descriptor.eventId;
        if (id < 0 || id >= 2048) continue;
        const auto index = static_cast<unsigned int>(id);
        if (index >= server.eventNames.size()) {
            server.eventNames.resize(index + 1);
            server.eventNameHashes.resize(index + 1);
        }
        const auto name = descriptor.name->View();
        server.eventNames[index] = name.data();
        server.eventNameHashes[index] = Crc32(name.data(), name.size());
    }
}

void CheatSecurity::OnSVCMsgServerInfo(sdk::NetMessagePB<sdk::SVCMsg_ServerInfo>* message) {
    server.valveDedicated = message->valveDedicated;
}

void CheatSecurity::OnNETMsgSetConVar(sdk::NetMessagePB<sdk::NETMsg_SetConVar>* message) {
    auto* variables = message->variables;
    if (!variables) return;

    using ResolveName = const char* (__thiscall *)(sdk::NetMessagePB<sdk::NETMsg_SetConVar>::Entry*);
    const auto resolveName = reinterpret_cast<ResolveName>(sdk::g_NetMsgGetCVarUsingDictionary);
    for (unsigned int i = 0; i < variables->count; ++i) {
        auto* entry = variables->entries[i];
        const char* name = resolveName(entry);
        auto* variable = sdk::GetConVarByString(name);
        constexpr int replicated = 0x2000;
        if (variable && (variable->SilentGetFlags() & replicated))
            server.replicatedVars[name] = entry->value->View().data();
    }
}

bool CheatSecurity::OnCLCMsgCmdKeyValues(
    sdk::NetMessagePB<sdk::CLCMsg_CmdKeyValues>* message) {
    const auto value = message->data->View();
    if (value.size() < 2) return true;
    if (value[0] != '\0') return true;
    return std::strcmp(value.data() + 1, "UserExtraData") != 0;
}

bool CheatSecurity::OnCLCMsgListenEvents(
    sdk::NetMessagePB<sdk::CLCMsg_ListenEvents>* message) {
    if (!IsAntiSMAC() && !IsValveDS()) return true;
    if (server.eventNameHashes.empty()) return false;
    for (unsigned int wordIndex = 0; wordIndex < message->wordCount; ++wordIndex) {
        const unsigned int word = message->eventBits[wordIndex];
        for (unsigned int bit = 0; bit < 32; ++bit) {
            if (!(word & (1u << bit))) continue;
            const unsigned int index = wordIndex * 32 + bit;
            if (index >= server.eventNameHashes.size()) break;
            if (detectedEvents.contains(server.eventNameHashes[index]))
                message->eventBits[wordIndex] = word & ~(1u << bit);
        }
    }
    return true;
}

bool CheatSecurity::OnCLCMsgRespondCvarValue(
    sdk::NetMessagePB<sdk::CLCMsg_RespondCvarValue>* message) {
    if (!IsAntiSMAC() && !IsValveDS()) return true;
    if (message->result != 0) return true;

    const auto name = message->name->View();
    auto* variable = sdk::GetConVarByString(name.data());
    if (!variable) {
        ErrorHandler("Generic");
        return true;
    }

    constexpr int replicated = 0x2000;
    if (variable->SilentGetFlags() & replicated) {
        const auto expected = server.replicatedVars.find(std::string(name));
        if (expected != server.replicatedVars.end() && message->value->View() != expected->second) {
            sdk::std_string_assign(message->value, expected->second.data(),
                                   static_cast<unsigned int>(expected->second.size()));
            return true;
        }
    }

    if ((variable->SilentGetFlags() & 0x80004056) != 0) {
        const char* defaultValue = variable->GetDefaultValue();
        if (message->value->View() != defaultValue) {
            sdk::std_string_assign(message->value, const_cast<char*>(defaultValue),
                                   static_cast<unsigned int>(std::strlen(defaultValue)));
        }
    }
    return true;
}

bool CheatSecurity::IsValveDS() {
    auto* rules = sdk::CSGameRules::Get();
    return !rules || rules->IsValveDS() || server.valveDedicated;
}

bool CheatSecurity::IsAntiUntrusted() {
    return g_menuMiscGeneral->antiUntrusted->GetValue();
}

bool CheatSecurity::IsAntiSMAC() {
    return g_menuMiscGeneral->antiSmac->GetValue()
        && !server.valveDedicated
        && (!IsValveDS() || !sdk::s_gameRulesPtr)
        && !IsServerInsecure();
}

int CheatSecurity::GetFreezeTickCount(int tick) {
    if (IsValveDS()) return tick + 100;
    if (IsAntiSMAC()) return tick;
    return std::numeric_limits<int>::max() - sdk::sv_max_dropped_packets_to_process->SilentGetInt();
}

void CheatSecurity::OnPostFinishMove(LocalFinishMove& event) {
    auto* commands = *reinterpret_cast<sdk::UserCmd**>(
        reinterpret_cast<char*>(sdk::Input::s_input) + sdk::Input::m_pCommands);
    auto* previous = &commands[(event.commandNumber - 1) % 150];
    auto* command = event.command;

    if (command->viewAngles.IsNull() || previous->viewAngles.IsNull()) return;
    if (command->mouseDx != 0 || command->mouseDy != 0) return;

    const float pitchDiff = AngleDiff(command->viewAngles.pitch, previous->viewAngles.pitch);
    const float yawDiff = AngleDiff(command->viewAngles.yaw, previous->viewAngles.yaw);
    float pitchScale = sdk::m_pitch->SilentGetFloat();
    float yawScale = sdk::m_yaw->SilentGetFloat();
    float sensitivity = sdk::sensitivity->SilentGetFloat();
    if (pitchScale == 0.0f)
        pitchScale = static_cast<float>(std::atof(sdk::m_pitch->GetDefaultValue()));
    if (yawScale == 0.0f)
        yawScale = static_cast<float>(std::atof(sdk::m_yaw->GetDefaultValue()));
    if (sensitivity == 0.0f) sensitivity = 1.0f;

    const int dx = static_cast<int>(pitchDiff / (sensitivity * pitchScale));
    const int dy = static_cast<int>((-1.0f / (sensitivity * yawScale)) * yawDiff);
    command->mouseDx = static_cast<short>(dx);
    command->mouseDy = static_cast<short>(dy);
}

bool CheatSecurity::IsServerInsecure() {
    const auto instance = sdk::Steam3Client::s_instance;
    return instance && *reinterpret_cast<const unsigned char*>(instance + sdk::Steam3Client::m_bGSSecure) == 0;
}

bool CheatSecurity::IsValveViewDeltaLimit() {
    if (!IsValveDS()) return false;
    const int type = sdk::game_type->SilentGetInt();
    const int mode = sdk::game_mode->SilentGetInt();
    return (type == 0 && mode == 0) || (type == 1 && mode == 2);
}

void CheatSecurity::RestoreCSPlayerVTable() {
    constexpr unsigned char pattern[] = {
        0x09, 0x0d, 0x00, 0x00, 0x00, 0x00, 0xe8, 0x00, 0x00, 0x00, 0x00, 0x8b,
        0x40, 0x00, 0x89, 0x45, 0x00, 0x39, 0x05, 0x00, 0x00, 0x00, 0x00, 0x74,
        0x00, 0xe8, 0x00, 0x00, 0x00, 0x00, 0xff, 0x35, 0x00, 0x00, 0x00, 0x00,
        0x8d, 0x48, 0x00, 0x8b, 0x01, 0xff, 0x90, 0x00, 0x00, 0x00, 0x00, 0x8b,
        0x4d, 0x00, 0xa3, 0x00, 0x00, 0x00, 0x00, 0x89, 0x0d, 0x00, 0x00, 0x00,
        0x00, 0xeb
    };
    constexpr unsigned char mask[] = {
        0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff,
        0xff, 0x00, 0xff, 0xff, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff,
        0x00, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,
        0xff, 0xff, 0x00, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff,
        0xff, 0x00, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00,
        0x00, 0xff
    };

    static unsigned int* localPlayerVtblXor = nullptr;
    if (!localPlayerVtblXor) {
        const auto match = FindPattern(sdk::clientdll.textStart, sdk::clientdll.textSize,
                                       pattern, mask, static_cast<unsigned int>(sizeof(pattern)), true);
        unsigned int encoded;
        std::memcpy(&encoded, reinterpret_cast<const void*>(match + 2), sizeof(encoded));
        localPlayerVtblXor = reinterpret_cast<unsigned int*>(encoded);
        unsigned int marker;
        std::memcpy(&marker, reinterpret_cast<const void*>(match - 4), sizeof(marker));
        if (marker != 0x39142dd4u) *reinterpret_cast<volatile unsigned int*>(0) = 0;
    }
    if (!*localPlayerVtblXor) return;
    const auto restored = reinterpret_cast<unsigned int>(g_csplayerHook->GetOldVTable()) ^ 0x39142dd4u;
    if (*localPlayerVtblXor != restored) *localPlayerVtblXor = restored;
}

#if defined(_MSC_VER) && defined(_M_IX86) && _ITERATOR_DEBUG_LEVEL == 0
static_assert(sizeof(CheatSecurity) == 108);
#endif
}

namespace aw {
template<> csgo::mod::CheatSecurity* ModuleWithFactory<csgo::mod::CheatSecurity>::CreateModule() {
    using Security = csgo::mod::impl::CheatSecurity;
    void* storage = ::operator new(sizeof(Security), std::nothrow);
    if (!storage) return nullptr;
    std::memset(storage, 0, sizeof(Security));
    return new (storage) Security();
}
}
