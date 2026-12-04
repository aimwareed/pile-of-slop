#pragma once

#include <cstddef>
#include <cstdint>

namespace aw::net {

class Buffer {
public:
    virtual const unsigned char* GetRawPtr() const = 0;
    virtual unsigned char* GetOffsetPtr(unsigned int offset) = 0;
    virtual unsigned int GetSize() const = 0;
    virtual bool EnsureSize(unsigned int required) = 0;
    virtual void Clear();

    unsigned int GetPos() const { return m_pos; }
    unsigned char* GetPosPtr() { return GetOffsetPtr(m_pos); }
    unsigned int GetRemaining() const { return GetSize() - m_pos; }
    bool IsOverflowed() const { return m_overflowed; }
    void SetOverflowed() { m_overflowed = true; }

    void ReadData(void* dst, unsigned int size);
    void WriteData(const void* src, unsigned int size);

protected:
    unsigned int m_pos = 0;
    bool m_overflowed = false;
};

} // namespace aw::net
