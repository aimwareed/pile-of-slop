#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace aw {

struct LoaderDataAMWR {
    uint64_t GetBinfuserSeed() const;
    std::wstring GetRootDirectory() const;
    unsigned int GetUserId() const;
    std::string GetUsername() const;

    uint32_t magic = 0; // 'AMWR'
    uint32_t xorKeySeed = 0;
    uint32_t encryptedUserId = 0;
    char encryptedUsername[128]{};
    wchar_t encryptedRootDir[256]{};
    uint64_t binfuserSeed = 0;
    std::byte reserved298[0x200]{};
};

#if defined(_WIN32)
static_assert(offsetof(LoaderDataAMWR, binfuserSeed) == 0x290);
static_assert(sizeof(LoaderDataAMWR) == 0x498);
#endif

LoaderDataAMWR* GetLoaderData();

} // namespace aw
