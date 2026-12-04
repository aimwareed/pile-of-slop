#pragma once
#include <string>
#include <string_view>

struct lua_State;

namespace aw::lua {

class Reference {
public:
    Reference();
    explicit Reference(lua_State* state);
    Reference(lua_State* state, int index);
    Reference(const Reference& other);
    Reference(Reference&& other) noexcept;
    Reference& operator=(Reference&& other) noexcept;
    ~Reference();

    bool IsOwned(std::string_view script);
    int RegistryIndex() const { return ref_; }
    void Push() const;

private:
    lua_State* state_ = nullptr;
    int ref_ = -1;
    std::string owner_;
};

}
