#pragma once

#include <windows.h>
#include <winternl.h>

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace devldr {

struct DriverProcessInfo {
    std::uint32_t pid = 0;
    std::uintptr_t base = 0;
    std::uintptr_t imageBase = 0;
};

// Raw transport behind 0x404D70-0x404FD0. Requests are sent to the pseudo
// device named \??\Nul with IOCTL 0x222004; the first two words are the command
// discriminator and total request size.
class DriverChannel {
public:
    DriverChannel();
    ~DriverChannel();
    DriverChannel(const DriverChannel&) = delete;
    DriverChannel& operator=(const DriverChannel&) = delete;

    bool Available() const { return file != INVALID_HANDLE_VALUE; }
    NTSTATUS QueryProcess(std::uint32_t processId,
                          DriverProcessInfo& information);
    std::optional<std::uintptr_t> Allocate(std::uint32_t processId,
                                           std::uint32_t size,
                                           std::uint32_t protection,
                                           std::uint64_t preferred);
    NTSTATUS Free(std::uint32_t processId, std::uintptr_t address,
                  std::uint32_t size);
    NTSTATUS Read(std::uint32_t processId, std::uintptr_t address,
                  std::span<std::byte> buffer);
    NTSTATUS Write(std::uint32_t processId, std::uintptr_t address,
                   std::span<const std::byte> buffer);

private:
    NTSTATUS Submit(std::span<std::byte> request,
                    std::span<std::byte> output = {});

    HANDLE file = INVALID_HANDLE_VALUE;
};

} // namespace devldr
