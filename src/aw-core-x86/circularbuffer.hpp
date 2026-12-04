#pragma once
#include <algorithm>
#include <array>

namespace aw {
template<class T, int Capacity>
class CircularArray {
public:
    T& operator[](unsigned int index) { return entries[index % Capacity]; }
    std::array<T, Capacity> entries;
};

template<class T, int Capacity>
class CircularBuffer {
public:
    unsigned int Size() const { return std::min(count, static_cast<unsigned>(Capacity)); }
    T& FromNewest(unsigned int age) { return entries[(count - 1 - age) % Capacity]; }
    T& Next() { return entries[count++ % Capacity]; }
    std::array<T, Capacity> entries;
    unsigned int count = 0;
};
}
