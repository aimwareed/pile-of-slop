#pragma once
#include "reference.hpp"
#include "../aw-core-x86/format.hpp"
#include <vector>

namespace aw::lua {

class State {
public:
    explicit State(lua_State* state);
    ~State();
    void Call(int results);
    void Error(const char* message);
    template<class... Args>
    void Error(fmt::format_string<Args...> format, Args&&... args) {
        const auto message = FormatString(format, std::forward<Args>(args)...);
        Error(message.c_str());
    }
    int GetArgCount();
    Reference GetGlobal(const char* name);
    int GetRetCount();
    void SetRetCount(int count) { retCount_ = count; }
    void PopResults();
    const char* GetScriptName();
    int GetType(int index);
    template<class T> T Get(int index);
    template<class T> T* GetPtr(int index);
    template<class T> void Push(const T& value);
    template<class T> void Push(T* value);
    double GetNumber(int index);
    int GetInteger(int index);
    bool GetBoolean(int index);
    std::string_view GetString(int index);
    lua_State* L();
    void* NewUserdata(std::size_t size);
    void PushValue(int index);
    void PushString(std::string_view text);
    void PushNumber(double value);
    void PushInteger(int value);
    void PushBoolean(bool value);
    void PushClosure(int (*fn)(lua_State*), int upvalues);
    void Replace(int index);
    int UpvalueIndex(int index);

protected:
    const char* GetScriptName(int level);

private:
    lua_State* state_;
    int argCount_;
    int retCount_ = 0;
};

template<> int State::Get<int>(int index);
template<> unsigned char State::Get<unsigned char>(int index);
template<> float State::Get<float>(int index);
template<> bool State::Get<bool>(int index);
template<> std::string_view State::Get<std::string_view>(int index);
template<> std::string State::Get<std::string>(int index);
template<> void State::Push<int>(const int& value);
template<> void State::Push<unsigned int>(const unsigned int& value);
template<> void State::Push<float>(const float& value);
template<> void State::Push<std::string_view>(const std::string_view& value);
template<> void State::Push<std::vector<unsigned char>>(const std::vector<unsigned char>& value);

}
