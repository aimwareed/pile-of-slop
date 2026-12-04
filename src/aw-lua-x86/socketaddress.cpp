#include "socketaddress.hpp"
#include <cstring>

namespace aw::lua {
SocketAddress::SocketAddress(DynamicWinsockImports& imports) : imports(imports) {}

void SocketAddress::FromString(const char* text) {
    if (!std::strchr(text, ':') && std::strchr(text, '.')) {
        ipv4 = {};
        ipv4.sin_family = AF_INET;
        if (!imports.parseAddress(AF_INET, text, &ipv4.sin_addr)) ipv4.sin_family = AF_UNSPEC;
    } else {
        ipv6 = {};
        ipv6.sin6_family = AF_INET6;
        if (!imports.parseAddress(AF_INET6, text, &ipv6.sin6_addr)) ipv6.sin6_family = AF_UNSPEC;
    }
}

unsigned short SocketAddress::GetPort() {
    return IsValid() ? imports.networkToHost(ipv4.sin_port) : 0;
}

unsigned int SocketAddress::GetStorageSize() {
    if (address.sa_family == AF_INET) return sizeof(ipv4);
    if (address.sa_family == AF_INET6) return sizeof(ipv6);
    return 0;
}

bool SocketAddress::IsValid() {
    return address.sa_family == AF_INET || address.sa_family == AF_INET6;
}

void SocketAddress::SetPort(unsigned short port) {
    if (address.sa_family == AF_INET) ipv4.sin_port = imports.hostToNetwork(port);
    else if (address.sa_family == AF_INET6) ipv6.sin6_port = imports.hostToNetwork(port);
}

bool SocketAddress::ToString(char* buffer, unsigned int size) {
    void* bytes = address.sa_family == AF_INET ? static_cast<void*>(&ipv4.sin_addr) : &ipv6.sin6_addr;
    return imports.formatAddress(address.sa_family, bytes, buffer, size) != nullptr;
}
} // namespace aw::lua
