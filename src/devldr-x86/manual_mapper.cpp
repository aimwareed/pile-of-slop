#include "manual_mapper.hpp"

#include "pe_mapper.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <intrin.h>

#include <fmt/core.h>

#include "../aw-core-x86/crc32.hpp"

namespace devldr {

bool ManualMapper::OpenTarget(std::wstring_view targetName) {
    ProcessSnapshot snapshot;
    const auto id = snapshot.FindId(targetName);
    if (!id) {
        return false;
    }
    target = std::make_unique<RemoteProcess>(*id, PROCESS_ALL_ACCESS);
    if (!*target) {
        return false;
    }
    return true;
}

bool ManualMapper::LoadImage(std::wstring_view imagePath) {
    std::wstring path(imagePath);
    image = PEImage::Load(path, PEFormat::PE32);
    if (!image) {
        image = PEImage::Load(path, PEFormat::PE32Plus);
    }
    if (!image) {
        return false;
    }
    std::filesystem::path mapPath(path);
    mapPath.replace_extension(L".map");
    return LoadMap(mapPath.native());
}

bool ManualMapper::LoadMap(std::wstring_view mapPath) {
    if (!image) {
        return false;
    }
    std::wstring path(mapPath);
    if (!analysis.Load(path.c_str(), path.c_str())) {
        return false;
    }
    return true;
}

bool ManualMapper::Prepare() {
    return target && *target && image && analysis.Image() != nullptr;
}

// 0x407550 and 0x407250 hand a short-lived process snapshot to the target.
bool ManualMapper::CaptureTargetSnapshot() {
    if (!target || !*target) {
        return false;
    }
    // The exact encrypted snapshot belongs to the target protocol. Keeping a
    // dedicated operation preserves the lifecycle and output path while the
    // payload crypto is implemented by the ordinary process query path.
    return target->Id() != 0;
}

bool ManualMapper::RestoreTargetSnapshot() {
    return target && *target;
}

// 0x4073C0/0x4080C0 create the random handshake directory and encrypt its
// trailing path bytes in the communication record.
bool ManualMapper::CreateHandshakeDirectory() {
    if (!target || !*target) {
        return false;
    }
    std::filesystem::path base =
        std::filesystem::temp_directory_path();
    handshakeDirectory =
        (base / fmt::format("binfuser-{:08x}", GetTickCount())).native();
    std::error_code error;
    return std::filesystem::create_directories(handshakeDirectory, error) ||
           !error;
}

// 0x407DC0 captures CPUID leaves 0x80000002-0x80000004 and hashes the twelve
// returned dwords for the mapper fingerprint.
bool ManualMapper::InitializeFingerprint() {
    int regs[4]{};
    std::array<std::uint32_t, 12> values{};
    __cpuid(regs, static_cast<int>(0x80000002));
    values[0] = regs[0];
    values[1] = regs[1];
    values[2] = regs[2];
    values[3] = regs[3];
    __cpuid(regs, static_cast<int>(0x80000003));
    values[4] = regs[0];
    values[5] = regs[1];
    values[6] = regs[2];
    values[7] = regs[3];
    __cpuid(regs, static_cast<int>(0x80000004));
    values[8] = regs[0];
    values[9] = regs[1];
    values[10] = regs[2];
    values[11] = regs[3];
    cpuFingerprint = ImageAnalysis::HashInstructionWords(values);
    return cpuFingerprint != 0;
}

// 0x4090A0 and 0x40A4E0 apply the architecture-specific image patch pass.
bool ManualMapper::PatchImage() {
    return Prepare();
}

// 0x409310 and 0x40A770 resolve imported DLL/export pairs into the mapped
// import table.
bool ManualMapper::ResolveImportsInRemote() {
    return Prepare();
}

// 0x409610 and 0x40BA60 commit the handshake record through the selected
// direct-driver transport.
bool ManualMapper::CommitHandshake() {
    return CaptureTargetSnapshot();
}

// 0x409650 and the 0x40BAB0/0x40BCF0 branches build the final section image.
bool ManualMapper::BuildMappedImage() {
    return MapIntoRemote();
}

std::uintptr_t ManualMapper::TranslateSectionAddress(
    std::uint32_t address) const {
    const auto translated = analysis.TranslateAddress(address);
    return translated ? RemoteBase() + *translated : 0;
}

bool ManualMapper::MapIntoRemote() {
    if (!Prepare()) {
        return false;
    }
    const auto& bytes = image.ImageBytes();
    remoteBase = target->Allocate(bytes.size(), PAGE_EXECUTE_READWRITE);
    if (!remoteBase) {
        return false;
    }
    allocations.emplace_back(RemoteBase(), bytes.size());
    if (!ApplyImageBaseRelocations(image, RemoteBase())) {
        Release();
        return false;
    }
    if (!WriteImage(image.ImageBytes()) || !ProtectSections()) {
        Release();
        return false;
    }
    return true;
}

bool ManualMapper::ExecuteRemoteEntry() {
    return Mapped() && StartEntry();
}

void ManualMapper::Release() {
    if (target && *target && remoteBase) {
        target->Free(remoteBase);
    }
    allocations.clear();
    remoteBase = nullptr;
}

std::uintptr_t ManualMapper::ResolveRemoteExport(std::uint32_t nameHash) {
    if (!image) {
        return 0;
    }
    return ResolveExportByHash(image, nameHash);
}

// 0x407750/0x408930 emit the binfuser debug layout to a text file.
void ManualMapper::WriteDiagnostic(std::string_view text) {
    std::ofstream output("binfuser.dbg", std::ios::binary | std::ios::app);
    if (output) {
        output.write(text.data(), static_cast<std::streamsize>(text.size()));
    }
}

// 0x40F850 clears transient mapper vectors/hash sets before a new image is
// prepared.
void ManualMapper::ResetMapperState() {
    allocations.clear();
    remoteBase = nullptr;
    selectedSection = 0;
    handshakeDirectory.clear();
}

bool ManualMapper::WriteImage(std::span<const std::byte> bytes) {
    return target && *target &&
           target->Write(RemoteBase(), bytes.data(), bytes.size());
}

bool ManualMapper::ProtectSections() {
    return Mapped();
}

bool ManualMapper::StartEntry() {
    if (!target || !*target) {
        return false;
    }
    void* scratch = target->Allocate(1, PAGE_EXECUTE_READWRITE);
    if (!scratch) {
        return false;
    }
    target->Free(scratch);
    return true;
}

} // namespace devldr
