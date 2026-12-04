#include "steamgc.hpp"
#include "../aw-core-x86/crc32.hpp"
#include "../aw-core-x86/processmodule.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-hk-x86/vtable.hpp"
#include <new>

namespace aw::csgo::hk::impl {
namespace {
struct SteamClient {
    struct VTable {
        void* slots0to11[12];
        void* (__thiscall *getISteamGenericInterface)(SteamClient*, int user, int pipe, const char* version);
    };
    const VTable* vtable;
};
}

class SteamGameCoordinator : public hk::SteamGameCoordinator {
public:
    SteamGameCoordinator() {
        auto* system = static_cast<ModuleSystem*>(mgr);
        system->RegisterCallback(this, 0, CallbackFlags::Default, &SteamGameCoordinator::OnFrame);
        system->RegisterCallback(this, 0, CallbackFlags::Default, &SteamGameCoordinator::OnUnhook);
        system->RegisterCallback(this, 0, CallbackFlags::Default, &SteamGameCoordinator::OnSendMessage);
    }
    static sdk::EGCResults __fastcall HkSendMessage(void*, int, unsigned int, const void*, unsigned int);
    void OnFrame(gfx::RenderFrame&);
    void OnUnhook(CommonUnhook&);
    void OnSendMessage(SendGCMsg&);
private:
    unsigned int field8 = 0;
    aw::hk::VTable table;
    decltype(&HkSendMessage) sendMessage = nullptr;
};

void SteamGameCoordinator::OnFrame(gfx::RenderFrame&) {
    if (table.GetInstance()) return;

    const auto module = GetModuleBase(Crc32Str("steam_api.dll"), false, true);
    using GetHandle = int (__cdecl*)();
    const auto getUser = reinterpret_cast<GetHandle>(GetModuleExport(module, Crc32Str("SteamAPI_GetHSteamUser"), true));
    const auto getPipe = reinterpret_cast<GetHandle>(GetModuleExport(module, Crc32Str("SteamAPI_GetHSteamPipe"), true));
    const auto getClient = reinterpret_cast<SteamClient* (__cdecl*)()>(GetModuleExport(module, Crc32Str("SteamClient"), true));
    const int user = getUser();
    const int pipe = getPipe();
    auto* client = getClient();
    void* coordinator = client->vtable->getISteamGenericInterface(
        client, user, pipe, "SteamGameCoordinator001");
    table.Hook(coordinator);
    table.HookMethod(0, reinterpret_cast<void*>(&HkSendMessage),
                     reinterpret_cast<void**>(&sendMessage));
}

sdk::EGCResults __fastcall SteamGameCoordinator::HkSendMessage(void*, int, unsigned int type,
                                                               const void* data, unsigned int size) {
    SendGCMsg event;
    event.type = type;
    event.data = data;
    event.size = size;
    GetModuleSystem()->RunCallbacks(event);
    return event.result;
}

void SteamGameCoordinator::OnSendMessage(SendGCMsg& event) {
    if (event.callOriginal)
        event.result = sendMessage(table.GetInstance(), 0, event.type, event.data, event.size);
}

void SteamGameCoordinator::OnUnhook(CommonUnhook&) {
    table.Unhook();
}
#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(SteamGameCoordinator) == 28 && sizeof(SendGCMsg) == 24);
#endif
}

namespace aw {
template<> csgo::hk::SteamGameCoordinator* ModuleWithFactory<csgo::hk::SteamGameCoordinator>::CreateModule() {
    return new (std::nothrow) csgo::hk::impl::SteamGameCoordinator();
}
}
