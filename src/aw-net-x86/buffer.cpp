#include "buffer.hpp"

#include <cstring>

namespace aw::net {

void Buffer::Clear() {
    m_pos = 0;
    m_overflowed = false;
}

void Buffer::ReadData(void* dst, unsigned int size) {
    const unsigned int nextPos = m_pos + size;
    if (nextPos <= GetSize()) {
        std::memcpy(dst, GetOffsetPtr(m_pos), size);
        m_pos = nextPos;
    } else {
        m_overflowed = true;
        std::memset(dst, 0, size);
        m_pos = GetSize();
    }
}

void Buffer::WriteData(const void* src, unsigned int size) {
    if (EnsureSize(size)) {
        std::memcpy(GetOffsetPtr(m_pos), src, size);
        m_pos += size;
    }
}

} // namespace aw::net
