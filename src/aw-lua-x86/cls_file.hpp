#pragma once
#include "class.hpp"
#include "../aw-core-x86/diskfile.hpp"

namespace aw::lua {
class ClsFile : public Class<ClsFile, DiskFile, false> {
public:
    void Init(Context* owner) override;
    void Read(DiskFile* file, State& state);
    void Write(DiskFile* file, State& state);
    void Size(DiskFile* file, State& state);
    void Close(DiskFile* file, State& state);
    void __gc(DiskFile* file, State& state);
};
} // namespace aw::lua
