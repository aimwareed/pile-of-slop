#pragma once
#include <winsock2.h>
#include <ws2tcpip.h>

namespace aw::lua {
struct DynamicWinsockImports {
    decltype(&::getaddrinfo) getAddrInfo;
    decltype(&::getnameinfo) getNameInfo;
    decltype(&::freeaddrinfo) freeAddrInfo;
    decltype(&::InetPtonA) parseAddress;
    decltype(&::InetNtopA) formatAddress;
    decltype(&::socket) socket;
    decltype(&::closesocket) close;
    decltype(&::bind) bind;
    decltype(&::send) send;
    decltype(&::sendto) sendTo;
    decltype(&::recv) recv;
    decltype(&::recvfrom) recvFrom;
    decltype(&::htons) hostToNetwork;
    decltype(&::ntohs) networkToHost;
    decltype(&::ioctlsocket) ioctl;
};

DynamicWinsockImports& GetDefaultWinsockImports();
} // namespace aw::lua
