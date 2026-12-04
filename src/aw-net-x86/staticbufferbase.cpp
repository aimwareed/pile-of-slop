#include "staticbufferbase.hpp"

namespace aw::net {

StaticBufferBase::StaticBufferBase(unsigned char* data, unsigned int size) {
    m_data = data;
    m_size = size;
}

bool StaticBufferBase::EnsureSize(unsigned int required) {
    return (GetPos() + required) <= GetSize();
}

unsigned char* StaticBufferBase::GetOffsetPtr(unsigned int offset) {
    return m_data + offset;
}

const unsigned char* StaticBufferBase::GetRawPtr() const {
    return m_data;
}

unsigned int StaticBufferBase::GetSize() const {
    return m_size;
}

void StaticBufferBase::Init(unsigned char* data, unsigned int size) {
    m_data = data;
    m_size = size;
}

} // namespace aw::net
