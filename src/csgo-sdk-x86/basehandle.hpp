#pragma once
#include <cstdint>

namespace aw::csgo::sdk {
class BaseEntity;
class BaseHandle {
public:
    BaseHandle();
    explicit BaseHandle(unsigned long value);
    bool operator==(const BaseHandle& other) const;
    bool operator!=(const BaseHandle& other) const;
    BaseEntity* Get() const;
    int GetEntryIndex() const;
    bool IsValid() const;
    void Term();
private:
    std::uint32_t value;
};
BaseHandle GetWorldEntityHandle();
} // namespace aw::csgo::sdk
