#include "loaderdata.hpp"
#include "noconstruct.hpp"

namespace aw {

#if defined(_MSC_VER)
#pragma section(".ldr", read, write)
__declspec(allocate(".ldr"))
#elif defined(_WIN32)
__attribute__((section(".ldr"), aligned(alignof(LoaderDataAMWR))))
#endif
constinit volatile NoConstruct<LoaderDataAMWR> LdrData{};

LoaderDataAMWR* GetLoaderData() {
    return const_cast<LoaderDataAMWR*>(&LdrData.value);
}

uint64_t LoaderDataAMWR::GetBinfuserSeed() const {
    const volatile auto& data = *this;
    return data.binfuserSeed;
}

std::wstring LoaderDataAMWR::GetRootDirectory() const {
    const volatile auto& data = *this;
    if (data.magic != 1095587666u) {
        return {};
    }
    const uint32_t key = data.xorKeySeed - 1846563621u;
    std::wstring out;
    for (unsigned int i = 0; i < 256; ++i) {
        const auto word = static_cast<uint16_t>(key >> (16 * (i & 1u)));
        const wchar_t ch = static_cast<wchar_t>(data.encryptedRootDir[i] ^ (i + word));
        if (ch == L'\0') break;
        out.push_back(ch);
    }
    return out;
}

unsigned int LoaderDataAMWR::GetUserId() const {
    const volatile auto& data = *this;
    return (data.encryptedUserId ^ (data.xorKeySeed - 1885469743u)) + 1885469743u;
}

std::string LoaderDataAMWR::GetUsername() const {
    const volatile auto& data = *this;
    const uint32_t key = data.xorKeySeed + 283053701u;
    const auto* keyBytes = reinterpret_cast<const unsigned char*>(&key);
    std::string out;
    for (unsigned int i = 0; i < 128; ++i) {
        const char ch = static_cast<char>(data.encryptedUsername[i] ^ (i + keyBytes[i & 3u]));
        if (ch == '\0') break;
        out.push_back(ch);
    }
    return out;
}

} // namespace aw
