#pragma once

#include "buffer.hpp"

namespace aw::net {

class StaticBufferBase : public Buffer {
public:
    StaticBufferBase(unsigned char* data, unsigned int size);

    const unsigned char* GetRawPtr() const override;
    unsigned char* GetOffsetPtr(unsigned int offset) override;
    unsigned int GetSize() const override;
    bool EnsureSize(unsigned int required) override;

protected:
    void Init(unsigned char* data, unsigned int size);

    unsigned char* m_data = nullptr;
    unsigned int m_size = 0;
};

template<unsigned int Capacity>
class StaticBufferStack : public StaticBufferBase {
public:
    StaticBufferStack() : StaticBufferBase(nullptr, 0) { Init(storage, Capacity); }
private:
    unsigned char storage[Capacity];
};

} // namespace aw::net
