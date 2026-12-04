#include "dynamicwinsock.hpp"
#include "../aw-core-x86/crc32.hpp"
#include "../aw-core-x86/processmodule.hpp"
#include <type_traits>

namespace aw::lua {
DynamicWinsockImports& GetDefaultWinsockImports() {
    static DynamicWinsockImports imports = [] {
        DynamicWinsockImports table{};
        const auto module = GetModuleBase(Crc32Str("ws2_32.dll"), true, true);
        auto resolve = [module](auto& slot, const char* name) {
            using Function = std::remove_reference_t<decltype(slot)>;
            slot = reinterpret_cast<Function>(GetModuleExport(module, Crc32Str(name), true));
        };
        resolve(table.getAddrInfo, "getaddrinfo");
        resolve(table.freeAddrInfo, "freeaddrinfo");
        resolve(table.getNameInfo, "getnameinfo");
        resolve(table.parseAddress, "inet_pton");
        resolve(table.formatAddress, "inet_ntop");
        resolve(table.socket, "socket");
        resolve(table.close, "closesocket");
        resolve(table.bind, "bind");
        resolve(table.send, "send");
        resolve(table.sendTo, "sendto");
        resolve(table.recv, "recv");
        resolve(table.recvFrom, "recvfrom");
        resolve(table.hostToNetwork, "htons");
        resolve(table.networkToHost, "ntohs");
        resolve(table.ioctl, "ioctlsocket");
        return table;
    }();
    return imports;
}
} // namespace aw::lua
