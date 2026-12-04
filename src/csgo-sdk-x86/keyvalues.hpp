#pragma once
#include <cstddef>
#include <cstdint>

namespace aw::csgo::sdk {
class KeyValues {
public:
    explicit KeyValues(const char* name);
    static void* operator new(std::size_t size);
    const char* GetString(const char* key, const char* fallback);
    bool LoadFromBuffer(const char* resourceName, const char* buffer);
private:
    std::uint32_t nameAndFlags;
    const char* value;
    std::byte fields8[20];
    KeyValues* peer;
    KeyValues* sub;
    std::byte fields36[8];
};
#if INTPTR_MAX == INT32_MAX
static_assert(sizeof(KeyValues) == 44);
#endif
} // namespace aw::csgo::sdk
