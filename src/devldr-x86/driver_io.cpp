#include "driver_io.hpp"

#include "direct_syscall.hpp"

#include <cwchar>
#include <cstring>

extern "C" {
// __declspec(dllimport) NTSTATUS NTAPI NtCreateFile(
//     PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES, PIO_STATUS_BLOCK,
//     PLARGE_INTEGER, ULONG, ULONG, ULONG, ULONG, PVOID, ULONG);
}

namespace devldr {
namespace {

constexpr std::uint32_t abortIoctl = 0x222004;
constexpr std::uint32_t queryProcess = 0xBB9C5F98;
constexpr std::uint32_t allocateMemory = 0x36ACC7D1;
constexpr std::uint32_t freeMemory = 0x266BA289;
constexpr std::uint32_t readMemory = 0x48C58C1B;
constexpr std::uint32_t writeMemory = 0xE9C205F0;

void Put32(std::span<std::byte> bytes, std::size_t offset,
           std::uint32_t value) {
    std::memcpy(bytes.data() + offset, &value, sizeof(value));
}

void Put64(std::span<std::byte> bytes, std::size_t offset,
           std::uint64_t value) {
    std::memcpy(bytes.data() + offset, &value, sizeof(value));
}

template<typename T>
std::span<std::byte> AsBytes(T& value) {
    return {reinterpret_cast<std::byte*>(&value), sizeof(value)};
}

} // namespace

// 0x404E40 opens the pseudo device with NtCreateFile and waits synchronously
// on NtDeviceIoControlFile.
DriverChannel::DriverChannel() {
    UNICODE_STRING name;
    name.Buffer = const_cast<PWSTR>(L"\\??\\Nul");
    name.Length = static_cast<USHORT>(
        (wcslen(name.Buffer) + 1) * sizeof(WCHAR));
    name.MaximumLength = name.Length;

    OBJECT_ATTRIBUTES attributes{};
    attributes.Length = sizeof(attributes);
    attributes.ObjectName = &name;
    attributes.Attributes = OBJ_CASE_INSENSITIVE;
    IO_STATUS_BLOCK status{};
    const NTSTATUS result =
        NtCreateFile(&file, GENERIC_READ | GENERIC_WRITE, &attributes,
                     &status, nullptr, 0,
                     FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                     FILE_OPEN, FILE_SYNCHRONOUS_IO_NONALERT, nullptr, 0);
    if (result < 0) {
        file = INVALID_HANDLE_VALUE;
    }
}

DriverChannel::~DriverChannel() {
    if (Available()) {
        NtClose(file);
    }
}

NTSTATUS DriverChannel::Submit(std::span<std::byte> request,
                               std::span<std::byte> output) {
    if (!Available()) {
        return STATUS_INVALID_HANDLE;
    }
    IO_STATUS_BLOCK status{};
    return DeviceIoControl(file, nullptr, nullptr, &status, abortIoctl,
                           request.data(),
                           static_cast<ULONG>(request.size()),
                           output.empty() ? nullptr : output.data(),
                           static_cast<ULONG>(output.size()));
}

NTSTATUS DriverChannel::QueryProcess(std::uint32_t processId,
                                     DriverProcessInfo& information) {
    std::byte request[20]{};
    Put32(request, 0, queryProcess);
    Put32(request, 4, sizeof(request));
    Put32(request, 8, processId);
    const NTSTATUS status = Submit(request);
    std::memcpy(&information, request + 12, sizeof(information));
    return status;
}

std::optional<std::uintptr_t> DriverChannel::Allocate(
    std::uint32_t processId, std::uint32_t size, std::uint32_t protection,
    std::uint64_t preferred) {
    std::byte request[36]{};
    Put32(request, 0, allocateMemory);
    Put32(request, 4, sizeof(request));
    Put32(request, 8, processId);
    Put32(request, 12, size);
    Put64(request, 16, preferred);
    Put32(request, 24, protection);
    if (Submit(request) < 0) {
        return std::nullopt;
    }
    std::uint64_t result = 0;
    std::memcpy(&result, request + 28, sizeof(result));
    return static_cast<std::uintptr_t>(result);
}

NTSTATUS DriverChannel::Free(std::uint32_t processId,
                             std::uintptr_t address,
                             std::uint32_t size) {
    std::byte request[36]{};
    Put32(request, 0, freeMemory);
    Put32(request, 4, sizeof(request));
    Put32(request, 8, processId);
    Put64(request, 16, address);
    Put32(request, 24, size);
    return Submit(request);
}

NTSTATUS DriverChannel::Read(std::uint32_t processId,
                             std::uintptr_t address,
                             std::span<std::byte> output) {
    std::vector<std::byte> request(output.size() + 29);
    Put32(request, 0, readMemory);
    Put32(request, 4, static_cast<std::uint32_t>(request.size()));
    Put32(request, 8, processId);
    Put32(request, 12, static_cast<std::uint32_t>(output.size()));
    Put64(request, 16, address);
    const NTSTATUS status = Submit(request);
    if (status >= 0) {
        std::memcpy(output.data(), request.data() + 28, output.size());
    }
    SecureZeroMemory(request.data(), request.size());
    return status;
}

NTSTATUS DriverChannel::Write(std::uint32_t processId,
                              std::uintptr_t address,
                              std::span<const std::byte> input) {
    std::vector<std::byte> request(input.size() + 33);
    Put32(request, 0, writeMemory);
    Put32(request, 4, static_cast<std::uint32_t>(request.size()));
    Put32(request, 8, processId);
    Put32(request, 12, static_cast<std::uint32_t>(input.size()));
    Put64(request, 16, address);
    std::memcpy(request.data() + 32, input.data(), input.size());
    const NTSTATUS status = Submit(request);
    SecureZeroMemory(request.data(), request.size());
    return status;
}

} // namespace devldr
