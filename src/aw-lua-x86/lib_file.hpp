#pragma once
#include "library.hpp"
#include "../aw-core-x86/diskfile.hpp"

namespace aw::lua {
struct ScriptPerms;
class LibFile : public Library<LibFile> {
public:
    void Init(Context* owner) override;
protected:
    bool IsExtensionValid(const wchar_t* extension);
    bool IsFilenameValid(const wchar_t* filename, ScriptPerms& permissions);
    void Open(State& state);
    void Delete(State& state);
    void Enumerate(State& state);
    void Read(State& state);
    void Write(State& state);
private:
    DiskFile OpenFile(State& state, const std::wstring& path, DiskFile::OpenMode mode);
    std::wstring CheckedPath(State& state);
};
} // namespace aw::lua
