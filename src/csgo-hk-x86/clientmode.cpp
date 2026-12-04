#include "clientmode.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include <new>

namespace aw {
template<> csgo::hk::ClientMode* ModuleWithFactory<csgo::hk::ClientMode>::CreateModule() {
    return new (std::nothrow) csgo::hk::impl::ClientMode();
}
}

namespace aw::csgo::hk::impl {
ClientMode::ClientMode() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &ClientMode::OnHook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &ClientMode::OnUnhook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &ClientMode::OnShouldDrawFog);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &ClientMode::OnOverrideView);
    system->RegisterCallback(this, -100, CallbackFlags::Default, &ClientMode::OnCreateMove);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &ClientMode::OnLevelInit);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &ClientMode::OnLevelShutdown);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &ClientMode::OnPostRender);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &ClientMode::OnDoPostScreenSpaceEffects);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &ClientMode::OnGetViewModelFOV);
}

bool __cdecl ClientMode::HkCreateMove(sdk::ClientMode*, float sampleTime, sdk::UserCmd* command,
                                      bool* sendPacket, int* sequence, unsigned* field28, unsigned* field24) {
    CreateMove event;
    event.sampleTime = sampleTime;
    event.command = command;
    event.sendPacket = sendPacket;
    event.sequence = sequence;
    event.field28 = field28;
    event.field24 = field24;
    GetModuleSystem()->RunCallbacks(event);
    return event.result;
}

#if defined(_M_IX86) || defined(__i386__)
#if defined(_MSC_VER)
__declspec(naked)
#else
__attribute__((naked))
#endif
void __cdecl ClientMode::HkCreateMoveNaked() {
#ifdef _MSC_VER
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 24h
        mov [esp + 1Ch], edx
        mov [esp + 20h], ebx
        mov edx, ebp
        mov [esp], ecx
        mov eax, [edx + 8]
        mov [esp + 4], eax
        mov eax, [edx + 0Ch]
        mov [esp + 8], eax
        lea eax, [esp + 20h]
        mov [esp + 0Ch], eax
        mov edx, [edx]
        lea eax, [edx + 8]
        mov [esp + 10h], eax
        mov edx, [edx]
        lea eax, [edx + 4]
        mov [esp + 14h], eax
        mov edx, [edx]
        lea eax, [edx + 4]
        mov [esp + 18h], eax
        call HkCreateMove
        mov edx, [esp + 1Ch]
        mov ebx, [esp + 20h]
        mov esp, ebp
        pop ebp
        ret 8
    }
#else
    __asm__ volatile(
        "pushl %%ebp\n\t"
        "movl %%esp, %%ebp\n\t"
        "subl $0x24, %%esp\n\t"
        "movl %%edx, 0x1c(%%esp)\n\t"
        "movl %%ebx, 0x20(%%esp)\n\t"
        "movl %%ebp, %%edx\n\t"
        "movl %%ecx, 0(%%esp)\n\t"
        "movl 8(%%edx), %%eax\n\t"
        "movl %%eax, 4(%%esp)\n\t"
        "movl 12(%%edx), %%eax\n\t"
        "movl %%eax, 8(%%esp)\n\t"
        "leal 0x20(%%esp), %%eax\n\t"
        "movl %%eax, 12(%%esp)\n\t"
        "movl 0(%%edx), %%edx\n\t"
        "leal 8(%%edx), %%eax\n\t"
        "movl %%eax, 16(%%esp)\n\t"
        "movl 0(%%edx), %%edx\n\t"
        "leal 4(%%edx), %%eax\n\t"
        "movl %%eax, 20(%%esp)\n\t"
        "movl 0(%%edx), %%edx\n\t"
        "leal 4(%%edx), %%eax\n\t"
        "movl %%eax, 24(%%esp)\n\t"
        "call %c0\n\t"
        "movl 0x1c(%%esp), %%edx\n\t"
        "movl 0x20(%%esp), %%ebx\n\t"
        "movl %%ebp, %%esp\n\t"
        "popl %%ebp\n\t"
        "ret $8"
        : : "i" (&HkCreateMove) : "eax", "memory");
#endif
}
#endif

void __fastcall ClientMode::HkDoPostScreenSpaceEffects(sdk::ClientMode*, int, sdk::ViewSetup* view) {
    DoPostScreenSpaceEffects event;
    event.view = view;
    GetModuleSystem()->RunCallbacks(event);
}

float __fastcall ClientMode::HkGetViewModelFOV(sdk::ClientMode*, int) {
    GetViewModelFOV event;
    event.callOriginal = true;
    GetModuleSystem()->RunCallbacks(event);
    return event.fov;
}

void __fastcall ClientMode::HkLevelInit(sdk::ClientMode*, int, const char* map) {
    LevelInit event;
    event.map = map;
    GetModuleSystem()->RunCallbacks(event);
}

void __fastcall ClientMode::HkLevelShutdown(sdk::ClientMode*) {
    LevelShutdown event;
    GetModuleSystem()->RunCallbacks(event);
}

void __fastcall ClientMode::HkOverrideView(sdk::ClientMode*, int, sdk::ViewSetup* view) {
    OverrideView event;
    event.view = view;
    GetModuleSystem()->RunCallbacks(event);
}

void __fastcall ClientMode::HkPostRender(sdk::ClientMode*) {
    PostRender event;
    GetModuleSystem()->RunCallbacks(event);
}

bool __fastcall ClientMode::HkShouldDrawFog(sdk::ClientMode*, int) {
    ShouldDrawFog event;
    event.callOriginal = true;
    event.result = true;
    GetModuleSystem()->RunCallbacks(event);
    return event.result;
}

void ClientMode::OnCreateMove(CreateMove& event) {
    event.result = createMove(client, 0, event.sampleTime, event.command);
}

void ClientMode::OnDoPostScreenSpaceEffects(DoPostScreenSpaceEffects& event) {
    postEffects(client, 0, event.view);
}

void ClientMode::OnGetViewModelFOV(GetViewModelFOV& event) {
    if (event.callOriginal) event.fov = viewModelFov(client, 0);
}

void ClientMode::OnLevelInit(LevelInit& event) {
    levelInit(client, 0, event.map);
}

void ClientMode::OnLevelShutdown(LevelShutdown&) { levelShutdown(client); }

void ClientMode::OnOverrideView(OverrideView& event) {
    overrideView(client, 0, event.view);
}

void ClientMode::OnPostRender(PostRender&) { postRender(client); }

void ClientMode::OnShouldDrawFog(ShouldDrawFog& event) {
    if (event.callOriginal) event.result = shouldDrawFog(client, 0);
}

void ClientMode::OnHook(CommonHook&) {
    client = sdk::GetClientMode();
    table.Hook(client);
    table.HookMethod(17, reinterpret_cast<void*>(&HkShouldDrawFog), reinterpret_cast<void**>(&shouldDrawFog));
    table.HookMethod(18, reinterpret_cast<void*>(&HkOverrideView), reinterpret_cast<void**>(&overrideView));
    table.HookMethod(24, reinterpret_cast<void*>(&HkCreateMoveNaked), reinterpret_cast<void**>(&createMove));
    table.HookMethod(25, reinterpret_cast<void*>(&HkLevelInit), reinterpret_cast<void**>(&levelInit));
    table.HookMethod(26, reinterpret_cast<void*>(&HkLevelShutdown), reinterpret_cast<void**>(&levelShutdown));
    table.HookMethod(31, reinterpret_cast<void*>(&HkPostRender), reinterpret_cast<void**>(&postRender));
    table.HookMethod(44, reinterpret_cast<void*>(&HkDoPostScreenSpaceEffects), reinterpret_cast<void**>(&postEffects));
    table.HookMethod(35, reinterpret_cast<void*>(&HkGetViewModelFOV), reinterpret_cast<void**>(&viewModelFov));
}

void ClientMode::OnUnhook(CommonUnhook&) { table.Unhook(); }
}
