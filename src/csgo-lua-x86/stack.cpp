#include "../aw-lua-x86/stack.hpp"
#include "cls_drawmodelctx.hpp"
#include "cls_entity.hpp"
#include "cls_espbuilder.hpp"
#include "cls_gameevent.hpp"
#include "cls_material.hpp"
#include "cls_stringcmd.hpp"
#include "cls_trace.hpp"
#include "cls_usercmd.hpp"
#include "cls_usermessage.hpp"

namespace aw::lua {
template<> struct StackClass<csgo::sdk::BaseHandle> { using type = csgo::lua::ClsEntity; };
template<> struct StackClass<csgo::sdk::Material> { using type = csgo::lua::ClsMaterial; };
template<> struct StackClass<csgo::sdk::Trace> { using type = csgo::lua::ClsTrace; };
template<> struct StackClass<csgo::mod::DrawChamsModel> { using type = csgo::lua::ClsDrawModelContext; };
template<> struct StackClass<csgo::mod::EspBuilder> { using type = csgo::lua::ClsEspBuilder; };
template<> struct StackClass<csgo::sdk::GameEvent> { using type = csgo::lua::ClsGameEvent; };
template<> struct StackClass<csgo::lua::StringCmd> { using type = csgo::lua::ClsStringCmd; };
template<> struct StackClass<csgo::lua::UserCmdEx> { using type = csgo::lua::ClsUserCmd; };
template<> struct StackClass<csgo::sdk::UserMessage> { using type = csgo::lua::ClsUserMessage; };

template void Stack<csgo::sdk::BaseHandle>::Push(State&, csgo::sdk::BaseHandle*);
template void State::Push<csgo::sdk::BaseHandle>(csgo::sdk::BaseHandle*);
template void State::Push<csgo::sdk::Material>(csgo::sdk::Material*);
template void State::Push<csgo::sdk::Trace>(csgo::sdk::Trace*);
template void State::Push<csgo::mod::DrawChamsModel>(csgo::mod::DrawChamsModel*);
template void State::Push<csgo::mod::EspBuilder>(csgo::mod::EspBuilder*);
template void State::Push<csgo::sdk::GameEvent>(csgo::sdk::GameEvent*);
template void State::Push<csgo::lua::StringCmd>(csgo::lua::StringCmd*);
template void State::Push<csgo::lua::UserCmdEx>(csgo::lua::UserCmdEx*);
template void State::Push<csgo::sdk::UserMessage>(csgo::sdk::UserMessage*);
} // namespace aw::lua
