#include "cls_socket.hpp"
#include "socketaddress.hpp"
#include <string>
#include <vector>

namespace aw::lua {
ClsSocket::ClsSocket(DynamicWinsockImports& imports) : imports(imports) {}

void ClsSocket::Init(Context* owner) {
    Class::Init(owner);
    name = "Socket";
    AddMethod<&ClsSocket::Bind>("Bind");
    AddMethod<&ClsSocket::SendTo>("SendTo");
    AddMethod<&ClsSocket::RecvFrom>("RecvFrom");
    AddMethod<&ClsSocket::Close>("Close");
    metamethods["__gc"] = Method<ClsSocket, &ClsSocket::__gc>;
}

void ClsSocket::Bind(SocketWrapper* socket, State& state) {
    if (state.GetArgCount() >= 3) {
        SocketAddress address(GetDefaultWinsockImports());
        address.FromString(std::string(state.GetString(2)).c_str());
        address.SetPort(static_cast<unsigned short>(state.GetInteger(3)));
        if (address.IsValid() && imports.bind(socket->handle, address.Data(), address.GetStorageSize()) == 0)
            state.PushBoolean(true);
    }
    state.PushBoolean(false);
}

void ClsSocket::SendTo(SocketWrapper* socket, State& state) {
    if (state.GetArgCount() >= 4) {
        SocketAddress address(GetDefaultWinsockImports());
        address.FromString(std::string(state.GetString(2)).c_str());
        address.SetPort(static_cast<unsigned short>(state.GetInteger(3)));
        const auto data = state.GetString(4);
        if (address.IsValid()) {
            int sent = imports.sendTo(socket->handle, data.data(), static_cast<int>(data.size()), 0,
                                      address.Data(), address.GetStorageSize());
            if (sent > 0) state.PushInteger(sent);
        }
    }
    state.PushBoolean(false);
}

void ClsSocket::RecvFrom(SocketWrapper* socket, State& state) {
    if (state.GetArgCount() < 4) return;
    const std::string host(state.GetString(2));
    const auto port = static_cast<unsigned short>(state.GetInteger(3));
    const int capacity = state.GetInteger(4);
    if (capacity >= 0x1000000) return;
    SocketAddress address(GetDefaultWinsockImports());
    address.FromString(host.c_str());
    address.SetPort(port);
    if (!address.IsValid()) return;

    std::vector<char> data(capacity);
    int size = address.GetStorageSize();
    if (imports.recvFrom(socket->handle, data.data(), capacity, 0, address.Data(), &size) <= 0) return;
    // The original pushes the entire zero-initialized buffer after a successful receive.
    state.PushString({data.data(), data.size()});
    char sender[128];
    if (address.ToString(sender, sizeof(sender))) state.PushString(sender);
    state.PushInteger(address.GetPort());
}

void ClsSocket::Close(SocketWrapper* socket, State&) {
    if (socket->handle != INVALID_SOCKET) {
        imports.close(socket->handle);
        socket->handle = INVALID_SOCKET;
    }
}
void ClsSocket::__gc(SocketWrapper* socket, State&) {
    if (socket->handle != INVALID_SOCKET) imports.close(socket->handle);
}
} // namespace aw::lua
