#include "loaderdata.hpp"
#include "noconstruct.hpp"
#include "simplerandom.hpp"
#include "string.hpp"

#include <windows.h>

#include <algorithm>
#include <cstring>
#include <intrin.h>
#include <string>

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

// 0x4620F0 fills the serialized loader block after writing the AMWR magic.
void LoaderDataAMWR::FillRandomPayload() {
    magic = 1095587666u;
    SimpleRandomBase32 random;
    auto* first = reinterpret_cast<unsigned char*>(
        reinterpret_cast<std::byte*>(this) + sizeof(magic));
    auto* last = reinterpret_cast<unsigned char*>(
        reinterpret_cast<std::byte*>(this) + sizeof(*this));
    random.FillBytes(first, last);
}

// 0x462310 stores two dword values in the tail of the loader record.
void LoaderDataAMWR::SetUserIndex(std::uint32_t first, std::uint32_t second) {
    std::uint32_t* tail = reinterpret_cast<std::uint32_t*>(
        reinterpret_cast<std::byte*>(this) + 0x290);
    tail[0] = first;
    tail[1] = second;
}

// 0x462330 XOR-encrypts the fixed 256-word root-directory field.
void LoaderDataAMWR::EncryptRootDirectory(std::wstring_view root) {
    const std::uint32_t key = xorKeySeed - 1846563621u;
    const std::size_t count = std::min<std::size_t>(255, root.size());
    for (std::size_t index = 0; index < count + 1; ++index) {
        const wchar_t ch = index < count ? root[index] : L'\0';
        const auto word = static_cast<std::uint16_t>(
            key >> (16 * (index & 1u)));
        encryptedRootDir[index] = static_cast<wchar_t>(
            ch ^ static_cast<wchar_t>(index + word));
    }
}

// 0x462390 initializes a randomized loader record, seed/user identity and
// root directory. When module is non-null, its directory replaces the current
// working directory, matching the original string rewrite.
void LoaderDataAMWR::Initialize(void* pmodule) {
    HMODULE module = reinterpret_cast<HMODULE>(pmodule);
    FillRandomPayload();
    xorKeySeed = static_cast<std::uint32_t>(
        1846563621u +
        static_cast<std::uint32_t>(__rdtsc()));
    encryptedUserId =
        ((GetCurrentProcessId() ^ 0x8F9E058Bu) + 1885469743u) ^
        xorKeySeed;

    constexpr char username[] = "testacc";
    std::uint32_t usernameKey = xorKeySeed + 283053701u;
    const auto* keyBytes =
        reinterpret_cast<const unsigned char*>(&usernameKey);
    for (std::size_t index = 0; index < sizeof(username); ++index) {
        encryptedUsername[index] = static_cast<char>(
            username[index] ^
            static_cast<char>(index + keyBytes[index & 3u]));
    }

    char filename[MAX_PATH]{};
    if (module) {
        GetModuleFileNameA(module, filename, static_cast<DWORD>(sizeof(filename)));
        if (char* extension = std::strrchr(filename, '.')) {
            *extension = '\\';
            extension[1] = '\0';
        }
    } else {
        GetCurrentDirectoryA(static_cast<DWORD>(sizeof(filename)), filename);
    }
    std::wstring wide = UTF8ToUTF16(filename);
    EncryptRootDirectory(wide);
    binfuserSeed = 0;
    SetUserIndex(0, 0);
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
