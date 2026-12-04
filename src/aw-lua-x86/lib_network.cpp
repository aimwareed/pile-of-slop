#include "cls_socket.hpp"
#include "lib_network.hpp"
#include "socketaddress.hpp"
#include "context.hpp"

namespace aw::lua {
LibNetwork::LibNetwork(DynamicWinsockImports& imports) : imports(imports) {}

void LibNetwork::Init(Context* owner) {
    LibraryBase::Init(owner);
    BeginTable("network");
    AddCFunction("Socket", BindThunk<&LibNetwork::Socket>);
    AddCFunction("GetAddrInfo", BindThunk<&LibNetwork::GetAddrInfo>);
    AddCFunction("GetNameInfo", BindThunk<&LibNetwork::GetNameInfo>);
    EndTable();
}

void LibNetwork::Socket(State& state) {
    if (!context->permissions.internet) return;
    if (state.GetArgCount() < 1) { state.Error("Specify socket type"); return; }
    if (state.GetString(1) != "UDP") { state.Error("Unknown socket type"); return; }
    SOCKET socket = imports.socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (socket == INVALID_SOCKET) { state.Error("Failed to create socket"); return; }
    u_long nonblocking = 1;
    imports.ioctl(socket, FIONBIO, &nonblocking);
    ClsSocket::Push(state, SocketWrapper{socket});
}

void LibNetwork::GetAddrInfo(State& state) {
    if (!context->permissions.internet || state.GetArgCount() < 1) return;
    const std::string host(state.GetString(1));
    addrinfo hints{};
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* result = nullptr;
    if (imports.getAddrInfo(host.c_str(), nullptr, &hints, &result) != 0) return;
    void* address;
    if (result->ai_family == AF_INET) address = &reinterpret_cast<sockaddr_in*>(result->ai_addr)->sin_addr;
    else address = &reinterpret_cast<sockaddr_in6*>(result->ai_addr)->sin6_addr;
    char text[128];
    if (imports.formatAddress(result->ai_family, address, text, sizeof(text))) state.PushString(text);
    imports.freeAddrInfo(result);
}

void LibNetwork::GetNameInfo(State& state) {
    if (!context->permissions.internet || state.GetArgCount() < 1) return;
    SocketAddress address(GetDefaultWinsockImports());
    address.FromString(std::string(state.GetString(1)).c_str());
    if (!address.IsValid()) return;
    char host[128], service[32];
    if (imports.getNameInfo(address.Data(), address.GetStorageSize(), host, sizeof(host),
                            service, sizeof(service), 0) == 0)
        state.PushString(host);
}
} // namespace aw::lua
