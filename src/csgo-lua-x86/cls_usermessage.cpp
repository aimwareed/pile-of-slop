#include "cls_usermessage.hpp"

namespace aw::csgo::lua {
using aw::lua::State;
namespace {
template<class T>
bool ReadField(sdk::UserMessage* message, State& state, T& value) {
    if (state.GetArgCount() < 2) return false;
    const int occurrence = state.GetArgCount() >= 3 ? state.GetInteger(3) : 0;
    return message->Read(state.GetInteger(2), occurrence, &value, sizeof(value));
}
}

void ClsUserMessage::Init(aw::lua::Context* owner) {
    Class::Init(owner);
    name = "UserMessage";
    AddMethod<&ClsUserMessage::GetID>("GetID");
    AddMethod<&ClsUserMessage::GetInt>("GetInt");
    AddMethod<&ClsUserMessage::GetFloat>("GetFloat");
    AddMethod<&ClsUserMessage::GetString>("GetString");
}

void ClsUserMessage::GetID(sdk::UserMessage* message, State& state) { state.PushInteger(message->id); }
void ClsUserMessage::GetInt(sdk::UserMessage* message, State& state) {
    int value{};
    if (ReadField(message, state, value)) state.PushInteger(value);
}
void ClsUserMessage::GetFloat(sdk::UserMessage* message, State& state) {
    float value{};
    if (ReadField(message, state, value)) state.PushNumber(value);
}
void ClsUserMessage::GetString(sdk::UserMessage* message, State& state) {
    char value[512]{};
    if (ReadField(message, state, value)) state.PushString(value);
}
} // namespace aw::csgo::lua
