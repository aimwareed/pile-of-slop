#include "bitbuf.hpp"

#include <algorithm>
#include <cstring>
#include <limits>

namespace aw::csgo::sdk {
namespace {

int bufferBits(int bytes) {
    return bytes <= std::numeric_limits<int>::max() / 8 ? bytes * 8 : std::numeric_limits<int>::max();
}

}

void bf_read::StartReading(const void* buffer, int bytes, int startBit, int bits) {
    data = static_cast<const std::uint8_t*>(buffer);
    next = data;
    dataBytes = std::max(bytes, 0);
    dataBits = bits == -1 ? bufferBits(dataBytes) : std::max(bits, 0);
    end = data ? data + dataBytes : nullptr;
    overflow = false;
    if (data) Seek(startBit);
}

bool bf_read::Seek(int bit) {
    const bool valid = bit >= 0 && bit <= dataBits;
    if (!valid) {
        overflow = true;
        bit = dataBits;
    }
    // A partial word is stored at the beginning, leaving full words at the end.
    const int head = dataBytes & 3;
    word = 0;
    if (dataBytes < 4 || bit / 8 < head) {
        if (data) {
            for (int i = 0; i < head; ++i) word |= std::uint32_t(data[i]) << (8 * i);
            next = data + head;
        }
        word >>= bit & 31;
        bitsAvailable = head * 8 - (bit & 31);
        return valid;
    }

    const int relative = bit - head * 8;
    const int offset = head + 4 * (relative / 32);
    const int shift = relative & 31;
    bitsAvailable = 32 - shift;
    if (!data) {
        next = nullptr;
        bitsAvailable = 1;
    } else if (offset < dataBytes) {
        std::memcpy(&word, data + offset, sizeof(word));
        word >>= shift;
        next = data + offset + 4;
    } else if (offset == dataBytes) {
        // The reader reserves a one-bit zero word for the first fetch at EOF.
        next = reinterpret_cast<const std::uint8_t*>(reinterpret_cast<std::uintptr_t>(end) + 4);
        bitsAvailable = 1;
    } else {
        next = reinterpret_cast<const std::uint8_t*>(reinterpret_cast<std::uintptr_t>(data) + offset);
        overflow = true;
    }
    return valid;
}

void bf_write::StartWriting(void* buffer, int bytes, int startBit, int bits) {
    data = buffer;
    dataBytes = std::max(bytes, 0) & ~3;
    dataBits = bits == -1 ? bufferBits(dataBytes) : bits;
    currentBit = startBit;
    overflow = false;
}

int bf_write::GetNumBytesWritten() {
    const auto rounded = static_cast<std::int32_t>(static_cast<std::uint32_t>(currentBit) + 7);
    return rounded >> 3;
}

}
