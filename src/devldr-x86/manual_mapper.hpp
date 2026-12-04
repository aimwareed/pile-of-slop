#pragma once

#include "image_analysis.hpp"
#include "pe_image.hpp"
#include "process_query.hpp"

#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace devldr {

// Shared object behind the 32-bit and 64-bit mapper classes at
// 0x408F90/0x40A250. The original uses twin vtables and raw section tables;
// this reconstruction keeps the same lifecycle and operations while exposing
// owned PE/map state.
class ManualMapper {
public:
    ManualMapper() = default;
    virtual ~ManualMapper() = default;
    ManualMapper(const ManualMapper&) = delete;
    ManualMapper& operator=(const ManualMapper&) = delete;

    // 0x406C10/0x406CD0/0x4070B0.
    bool OpenTarget(std::wstring_view targetName);
    bool LoadImage(std::wstring_view imagePath);
    bool LoadMap(std::wstring_view mapPath);
    bool Prepare();
    bool CaptureTargetSnapshot();
    bool RestoreTargetSnapshot();
    bool CreateHandshakeDirectory();
    bool InitializeFingerprint();
    bool PatchImage();
    bool ResolveImportsInRemote();
    bool CommitHandshake();
    bool BuildMappedImage();
    std::uintptr_t TranslateSectionAddress(std::uint32_t address) const;

    // 0x4086F0/0x4088B0/0x4090A0/0x409650.
    bool MapIntoRemote();
    bool ExecuteRemoteEntry();
    void Release();
    std::uintptr_t ResolveRemoteExport(std::uint32_t nameHash);
    void WriteDiagnostic(std::string_view text);
    void ResetMapperState();

    std::uintptr_t RemoteBase() const {
        return reinterpret_cast<std::uintptr_t>(remoteBase);
    }
    std::uintptr_t EntryPoint() const {
        return RemoteBase() + image.EntryPoint();
    }
    bool Mapped() const { return remoteBase != nullptr; }
    const ImageAnalysis& Analysis() const { return analysis; }

protected:
    virtual bool WriteImage(std::span<const std::byte> bytes);
    virtual bool ProtectSections();
    virtual bool StartEntry();

private:
    std::unique_ptr<RemoteProcess> target;
    PEImage image;
    ImageAnalysis analysis;
    void* remoteBase = nullptr;
    std::uint32_t selectedSection = 0;
    std::wstring handshakeDirectory;
    std::vector<std::pair<std::uintptr_t, std::size_t>> allocations;
    std::uint32_t cpuFingerprint = 0;
};

} // namespace devldr
