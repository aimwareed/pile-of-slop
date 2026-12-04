#pragma once
#include "dynamicwinsock.hpp"
#include "class.hpp"

namespace aw::lua {
struct SocketWrapper {
    SOCKET handle;
};

class ClsSocket : public Class<ClsSocket, SocketWrapper, true> {
public:
    explicit ClsSocket(DynamicWinsockImports& imports);
    void Init(Context* owner) override;
    void Bind(SocketWrapper* socket, State& state);
    void SendTo(SocketWrapper* socket, State& state);
    void RecvFrom(SocketWrapper* socket, State& state);
    void Close(SocketWrapper* socket, State& state);
    void __gc(SocketWrapper* socket, State& state);
private:
    DynamicWinsockImports& imports;
};
} // namespace aw::lua
