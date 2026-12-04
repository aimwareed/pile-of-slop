#pragma once

#include "common.hpp"

namespace aw::gfx {

class CommandBuffer {
public:
    CommandBuffer();
    ~CommandBuffer();

    CommandBuffer(const CommandBuffer&) = delete;
    CommandBuffer& operator=(const CommandBuffer&) = delete;

    void* AddData(unsigned int size);
    void AppendData(void*& outPtr, unsigned int size);
    CommandBase* Back();
    void Clear();
    CommandBase* End();
    CommandBase* Front();
    void SetCapacity(unsigned int newCapacity);

    unsigned int GetSize() const { return m_size; }
    unsigned int GetCapacity() const { return m_capacity; }

protected:
    unsigned int Advance(unsigned int size);

private:
    void* m_data = nullptr;
    unsigned int m_size = 0;
    unsigned int m_capacity = 0x8000;
    unsigned int m_lastOffset = 0;
};

} // namespace aw::gfx
