#pragma once
#include "library.hpp"

namespace aw::lua {
class LibGlobal : public Library<LibGlobal> {
public:
    void Init(Context* owner) override;
protected:
    void print(State& state);
    void dofile(State& state);
    void loadfile(State& state);
    void RunScript(State& state);
    void LoadScript(State& state);
    void UnloadScript(State& state);
    void GetScriptName(State& state);
};
} // namespace aw::lua
