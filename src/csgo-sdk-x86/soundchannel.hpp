#pragma once
#include "../aw-core-x86/vector3.hpp"
#include <cstddef>

namespace aw::csgo::sdk {
enum class SoundFXType { Other, Footsteps, Weapons, Damage };
class SoundFX {
public:
    struct VTable { const char* (__thiscall *getName)(SoundFX*, char*, int); };
    const VTable* vtable;
    SoundFXType GetSoundType();
};
struct SoundChannel {
    int id;
    std::byte fields4[80];
    SoundFX* sound;
    std::byte fields88[156];
    int entityIndex;
    std::byte fields248[56];
    Vector3 position;
    std::byte fields316[92];
};
SoundChannel* GetSoundChannels();
}
