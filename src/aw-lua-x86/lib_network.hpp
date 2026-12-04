#pragma once
#include "library.hpp"

namespace aw::lua {
struct DynamicWinsockImports;

class LibNetwork : public Library<LibNetwork> {
public:
    explicit LibNetwork(DynamicWinsockImports& imports);
    void Init(Context* owner) override;
protected:
    void Socket(State& state);
    void GetAddrInfo(State& state);
    void GetNameInfo(State& state);
private:
    DynamicWinsockImports& imports;
};
} // namespace aw::lua
