#include "lib_file.hpp"
#include "cls_file.hpp"
#include "context.hpp"
#include "../aw-core-x86/string.hpp"
#include <cwchar>

namespace aw::lua {
void LibFile::Init(Context* owner) {
    LibraryBase::Init(owner);
    BeginTable("file");
    AddCFunction("Open", BindThunk<&LibFile::Open>);
    AddCFunction("Delete", BindThunk<&LibFile::Delete>);
    AddCFunction("Enumerate", BindThunk<&LibFile::Enumerate>);
    AddCFunction("Read", BindThunk<&LibFile::Read>);
    AddCFunction("Write", BindThunk<&LibFile::Write>);
    EndTable();
}
bool LibFile::IsExtensionValid(const wchar_t* extension) {
    if (!extension) return false;
    for (const auto* allowed : {L".dat", L".txt", L".png", L".svg", L".jpg", L".ttf", L".js", L".xml"})
        if (_wcsicmp(extension, allowed) == 0) return true;
    return false;
}
bool LibFile::IsFilenameValid(const wchar_t* filename, ScriptPerms& permissions) {
    const wchar_t* extension = std::wcsrchr(filename, L'.');
    if (!extension) return false;
    if (!IsExtensionValid(extension) &&
        !(permissions.editConfig && _wcsicmp(extension, L".cfg") == 0) &&
        !(permissions.editLua && _wcsicmp(extension, L".lua") == 0)) return false;

    for (const wchar_t* p = filename; *p; ++p) {
        if (*p == L':' || ((*p == L'/' || *p == L'\\') && p != filename && p[-1] == L'.')) return false;
    }
    return true;
}
std::wstring LibFile::CheckedPath(State& state) {
    auto path = UTF8ToUTF16(state.GetString(1));
    if (!IsFilenameValid(path.c_str(), context->permissions)) state.Error<>("Invalid filename.");
    return path;
}
DiskFile LibFile::OpenFile(State& state, const std::wstring& path, DiskFile::OpenMode mode) {
    auto file = DiskFile::Open(path, mode);
    if (!file) {
        auto name = state.Get<std::string>(1);
        state.Error("Failed to open file {}", name);
    }
    return file;
}
void LibFile::Open(State& state) {
    if (state.GetArgCount() == 1) state.Error("Please specify file open mode as second argument");
    if (state.GetArgCount() < 2) return;
    const auto path = CheckedPath(state);
    const auto mode = state.GetString(2);
    DiskFile::OpenMode access;
    switch (mode.empty() ? '\0' : mode.front()) {
    case 'r': access = DiskFile::OpenMode::Read; break;
    case 'w': access = DiskFile::OpenMode::Write; break;
    case 'a': access = DiskFile::OpenMode::ReadWrite; break;
    default: state.Error("Invalid file open mode."); return;
    }
    auto file = OpenFile(state, path, access);
    ClsFile::Push(state, new DiskFile(std::move(file)));
}
void LibFile::Delete(State& state) {
    if (state.GetArgCount() < 1) return;
    auto path = UTF8ToUTF16(state.GetString(1));
    if (IsFilenameValid(path.c_str(), context->permissions)) DiskFile::Delete(path);
}
void LibFile::Enumerate(State& state) {
    if (state.GetArgCount() < 1) return;
    Reference visitor(state.L(), 1);
    std::vector<DiskFilePath> paths;
    DiskFile::Enumerate(paths, {});
    for (const auto& path : paths) {
        if (!IsFilenameValid(path, context->permissions)) continue;
        State call(state.L());
        visitor.Push();
        call.PushString(UTF16ToUTF8(path.Get()));
        call.Call(0);
    }
}
void LibFile::Read(State& state) {
    if (state.GetArgCount() < 1) return;
    auto file = OpenFile(state, CheckedPath(state), DiskFile::OpenMode::Read);
    state.PushString(file.ReadAsString());
}
void LibFile::Write(State& state) {
    if (state.GetArgCount() < 2) return;
    auto file = OpenFile(state, CheckedPath(state), DiskFile::OpenMode::Write);
    std::string data(state.GetString(2));
    if (data.size() < 0x4000000) file.Write(data.data(), static_cast<int>(data.size()));
}
} // namespace aw::lua
