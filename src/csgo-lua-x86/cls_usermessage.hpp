#pragma once
#include "../aw-lua-x86/class.hpp"
#include "../csgo-sdk-x86/protobuf.hpp"

namespace aw::csgo::sdk {
class UserMessage : public ProtobufReader {
public:
    UserMessage(const void* bytes, unsigned int length, int id) : ProtobufReader(bytes, length), id(id) {}
    int id;
};
}
namespace aw::csgo::lua {
class ClsUserMessage : public aw::lua::Class<ClsUserMessage, sdk::UserMessage, false> {
public:
    void Init(aw::lua::Context* owner) override;
private:
    void GetID(sdk::UserMessage* message, aw::lua::State& state);
    void GetInt(sdk::UserMessage* message, aw::lua::State& state);
    void GetFloat(sdk::UserMessage* message, aw::lua::State& state);
    void GetString(sdk::UserMessage* message, aw::lua::State& state);
};
} // namespace aw::csgo::lua
