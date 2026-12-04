#pragma once
#include "dynamicwinsock.hpp"

namespace aw::lua {
class SocketAddress {
public:
    explicit SocketAddress(DynamicWinsockImports& imports);
    void FromString(const char* address);
    unsigned short GetPort();
    unsigned int GetStorageSize();
    bool IsValid();
    void SetPort(unsigned short port);
    bool ToString(char* buffer, unsigned int size);
    sockaddr* Data() { return &address; }
private:
    union {
        sockaddr_storage storage;
        sockaddr address;
        sockaddr_in ipv4;
        sockaddr_in6 ipv6;
    };
    DynamicWinsockImports& imports;
};
} // namespace aw::lua
