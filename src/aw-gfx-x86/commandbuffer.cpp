#include "commandbuffer.hpp"
#include "../aw-core-x86/allocator.hpp"

#include <cstdint>

namespace aw::gfx {

CommandBuffer::CommandBuffer()
    : m_data(aw::MemAlloc(0x8000u)), m_size(0), m_capacity(0x8000u), m_lastOffset(0) {}

CommandBuffer::~CommandBuffer() {
    aw::MemFree(m_data);
    m_data = nullptr;
}

void* CommandBuffer::AddData(unsigned int size) {
    const unsigned int offset = Advance(size);
    m_lastOffset = offset;
    return static_cast<uint8_t*>(m_data) + offset;
}

unsigned int CommandBuffer::Advance(unsigned int size) {
    const unsigned int newSize = m_size + size;
    if (m_capacity < newSize) {
        unsigned int newCap = m_capacity;
        do {
            newCap *= 2;
        } while (newCap < newSize);

        if (m_capacity < newCap || m_size != 0) {
            m_data = aw::MemRealloc(m_data, newCap);
        } else {
            void* newBuf = aw::MemAlloc(newCap);
            aw::MemFree(m_data);
            m_data = newBuf;
        }
        m_capacity = newCap;
    }

    const unsigned int oldOffset = m_size;
    m_size = newSize;
    return oldOffset;
}

void CommandBuffer::AppendData(void*& outPtr, unsigned int size) {
    auto* lastCmd = Back();
    lastCmd->size += size;
    const unsigned int offset = Advance(size);
    outPtr = static_cast<uint8_t*>(m_data) + offset;
}

CommandBase* CommandBuffer::Back() {
    return reinterpret_cast<CommandBase*>(static_cast<uint8_t*>(m_data) + m_lastOffset);
}

void CommandBuffer::Clear() {
    m_size = 0;
    m_lastOffset = 0;
}

CommandBase* CommandBuffer::End() {
    return reinterpret_cast<CommandBase*>(static_cast<uint8_t*>(m_data) + m_size);
}

CommandBase* CommandBuffer::Front() {
    return reinterpret_cast<CommandBase*>(m_data);
}

void CommandBuffer::SetCapacity(unsigned int newCapacity) {
    unsigned int targetCap = m_capacity;
    if (targetCap < newCapacity) {
        do {
            targetCap *= 2;
        } while (targetCap < newCapacity);
    }

    if (m_capacity < targetCap || m_size != 0) {
        m_data = aw::MemRealloc(m_data, targetCap);
        m_capacity = targetCap;
    } else {
        void* newBuf = aw::MemAlloc(targetCap);
        aw::MemFree(m_data);
        m_data = newBuf;
        m_capacity = targetCap;
    }
}

} // namespace aw::gfx
