#include "soundchannel.hpp"
#include "sdk.hpp"
#include "../aw-core-x86/findpattern.hpp"
#include <cstring>

namespace aw::csgo::sdk {
SoundChannel* GetSoundChannels() {
    static SoundChannel* channels = [] {
        const auto match = FindPattern(enginedll.textStart, enginedll.textSize, 0x86afafd8, 0x8661edc3, true);
        SoundChannel* array;
        std::memcpy(&array, reinterpret_cast<const void*>(match + 2), sizeof(array));
        return array;
    }();
    return channels;
}
SoundFXType SoundFX::GetSoundType() {
    char buffer[256];
    const char* name = vtable->getName(this, buffer, sizeof(buffer));
    if (std::strstr(name, "footsteps")) return SoundFXType::Footsteps;
    if (std::strstr(name, "weapons")) return SoundFXType::Weapons;
    if (std::strstr(name, "damage")) return SoundFXType::Damage;
    return SoundFXType::Other;
}
}
