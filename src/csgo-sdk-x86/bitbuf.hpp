#pragma once
#include <cstdint>

namespace aw::csgo::sdk {

class bf_read {
public:
    void StartReading(const void* buffer, int bytes, int startBit = 0, int bits = -1);
    bool Seek(int bit);

    const char* debugName = nullptr;
    bool overflow = false;
    int dataBits = 0;
    int dataBytes = 0;
    std::uint32_t word = 0;
    int bitsAvailable = 0;
    const std::uint8_t* next = nullptr;
    const std::uint8_t* end = nullptr;
    const std::uint8_t* data = nullptr;
};

class bf_write {
public:
    void StartWriting(void* buffer, int bytes, int startBit = 0, int bits = -1);
    int GetNumBytesWritten();

    void* data = nullptr;
    int dataBytes = 0;
    int dataBits = 0;
    int currentBit = 0;
    bool overflow = false;
    bool assertOnOverflow = false;
    const char* debugName = nullptr;
};

static_assert(sizeof(void*) != 4 || (sizeof(bf_read) == 36 && sizeof(bf_write) == 24));

}
