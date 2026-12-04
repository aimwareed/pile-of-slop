#include "enginetrace.hpp"
#include "interface.hpp"

#include "sdk.hpp"
#include "../aw-core-x86/findpattern.hpp"

#if defined(__GNUC__) && defined(__i386__) && !defined(__clang__)
#pragma GCC target("sse2")
#endif

namespace aw::csgo::sdk {
EngineTrace* EngineTrace::s_ptr = GetDynamic();
EngineTrace* EngineTrace::GetDynamic() {
    return static_cast<EngineTrace*>(GetModuleInterface(0x65b679de, 0x4197feb1));
}
bool Trace::DidHit() const { return fraction < 1.0f || allSolid || startSolid; }
bool Trace::DidHitNonWorldEntity() const { return entity && entity->GetRefEHandle().GetEntryIndex() != 0; }
bool Trace::DidHitWorld() const { return entity && entity->GetRefEHandle().GetEntryIndex() == 0; }

int ClipRayToHitbox(const Ray& ray, StudioHitbox* hitbox, Matrix3x4& transform, Trace& trace) {
    static const auto address = FindPattern(clientdll.textStart, clientdll.textSize,
        {0x55, 0x8b, 0xec, 0x83, 0xe4, 0x00, 0xf3, 0x0f, 0x10, 0x42, 0x00, 0x81,
         0xec, 0x00, 0x00, 0x00, 0x00, 0x0f, 0x57, 0xc9, 0x0f, 0x2f, 0xc1, 0x56,
         0x57, 0x8b, 0xf9, 0x76, 0x00, 0xff, 0x75, 0x00, 0xff, 0x75, 0x00, 0xe8,
         0x00, 0x00, 0x00, 0x00, 0x83, 0xc4, 0x00, 0x5f, 0x5e, 0x8b, 0xe5, 0x5d,
         0xc3},
        {0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0xff, 0xff, 0xff, 0xff, 0x00, 0xff,
         0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
         0xff, 0xff, 0xff, 0xff, 0x00, 0xff, 0xff, 0x00, 0xff, 0xff, 0x00, 0xff,
         0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff,
         0xff}, true);
    // The engine takes ray and hitbox in ECX and EDX; the caller pops the other two arguments.
    auto* rayArg = &ray;
    auto* transformArg = &transform;
    auto* traceArg = &trace;
#if defined(_MSC_VER)
    int result;
    __asm {
        mov ecx, rayArg
        mov edx, hitbox
        push traceArg
        push transformArg
        call dword ptr [address]
        add esp, 8
        mov result, eax
    }
    return result;
#else
    unsigned int result = address;
    asm volatile("pushl %[trace]\n\tpushl %[transform]\n\tcall *%%eax\n\taddl $8, %%esp"
                 : "+a"(result), "+c"(rayArg), "+d"(hitbox)
                 : [trace] "r"(traceArg), [transform] "r"(transformArg)
                 : "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "memory", "cc");
    return static_cast<int>(result);
#endif
}
} // namespace aw::csgo::sdk
