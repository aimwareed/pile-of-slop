#pragma once
#include "library.hpp"
#include "context.hpp"
#include <unordered_map>
#include <vector>

namespace aw::lua {
struct CallbackData {
    std::string id;
    Reference function;
};
struct CallbackRegister {
    std::string id, event;
    Reference function;
};
struct CallbackUnregister { std::string id, event; };

class LibCallbacks : public Library<LibCallbacks> {
public:
    void Init(Context* owner) override;
    void OnLoadScript(LoadScript&) override;
    void OnUnloadScript(UnloadScript& event) override;
    void OnIsScriptRunning(IsScriptRunning& event) override;
    unsigned int GetCallbackCount(const std::string& event);
    template<class T> void Run(const std::string& event, T argument) {
        State state(context->Lock());
        state.Push(argument);
        RunInternal(event);
        state.PopResults();
        context->Unlock();
    }
    void ProcessRegisterQueue();
protected:
    friend class Context;
    void Register(State& state);
    void Unregister(State& state);
    void RunCallback(CallbackData& callback, int args, const std::string& event);
    void RunInternal(const std::string& event);
private:
    std::unordered_map<std::string, std::vector<CallbackData>> callbacks;
    std::vector<CallbackRegister> additions;
    std::vector<CallbackUnregister> removals;
    int dispatchDepth = 0;
};
} // namespace aw::lua
