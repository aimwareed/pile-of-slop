#include "protobuf.hpp"

#include <algorithm>
#include <cstring>
#include <span>

namespace aw::csgo::sdk {
namespace {

bool readVarint(std::span<const std::uint8_t>& bytes, std::uint32_t& result) {
    result = 0;
    for (unsigned int shift = 0; shift < 70 && !bytes.empty(); shift += 7) {
        const std::uint8_t byte = bytes.front();
        bytes = bytes.subspan(1);
        // The original x86 reader accumulates in a dword, even for ten-byte varints.
        result |= std::uint32_t(byte & 0x7f) << (shift & 31);
        if (!(byte & 0x80)) return true;
    }
    return false;
}

}

bool ProtobufReader::Read(int field, int occurrence, void* output, unsigned int capacity) {
    if (!data_ || !output || !capacity || occurrence < 0) return false;
    std::span<const std::uint8_t> bytes(data_, size_);
    while (!bytes.empty()) {
        std::uint32_t tag;
        if (!readVarint(bytes, tag)) return false;
        const bool matches = static_cast<int>(tag >> 3) == field;
        const auto wireType = tag & 7;
        if (wireType == 0) {
            std::uint32_t value;
            if (!readVarint(bytes, value)) return false;
            if (matches && capacity >= sizeof(value) && occurrence-- == 0) {
                std::memcpy(output, &value, sizeof(value));
                return true;
            }
        } else if (wireType == 1 || wireType == 5) {
            const unsigned int length = wireType == 1 ? 8 : 4;
            if (bytes.size() < length) return false;
            if (matches && capacity >= length && occurrence-- == 0) {
                std::memcpy(output, bytes.data(), length);
                return true;
            }
            bytes = bytes.subspan(length);
        } else if (wireType == 2) {
            std::uint32_t length;
            if (!readVarint(bytes, length) || bytes.size() < length) return false;
            if (matches && occurrence-- == 0) {
                const auto copied = std::min<unsigned int>(length, capacity - 1);
                std::memcpy(output, bytes.data(), copied);
                static_cast<char*>(output)[copied] = '\0';
                return true;
            }
            bytes = bytes.subspan(length);
        } else if (wireType == 3 || wireType == 4) {
            return false;
        }
    }
    return false;
}

}
