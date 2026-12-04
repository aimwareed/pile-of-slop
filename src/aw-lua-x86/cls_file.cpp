#include "cls_file.hpp"
#include <lua.hpp>
#include <cstdint>

namespace aw::lua {
void ClsFile::Init(Context* owner) {
    Class::Init(owner);
    name = "File";
    AddMethod<&ClsFile::Read>("Read");
    AddMethod<&ClsFile::Write>("Write");
    AddMethod<&ClsFile::Size>("Size");
    AddMethod<&ClsFile::Close>("Close");
    metamethods["__gc"] = Method<ClsFile, &ClsFile::__gc>;
}
void ClsFile::Read(DiskFile* file, State& state) {
    int count = state.GetArgCount() < 2 ? file->Size() : state.GetInteger(2);
    if (count < 0) { state.Error("Invalid read size."); return; }
    std::string data(count, '\0');
    if (!file->Read(data.data(), count)) { state.Error("Failed to read file."); return; }
    state.PushString(data);
}
void ClsFile::Write(DiskFile* file, State& state) {
    if (state.GetArgCount() < 2) return;
    std::string data(state.GetString(2));
    if (data.size() + static_cast<uint64_t>(file->Size()) > 0x4000000) {
        state.Error("File size limit exceeded.");
        return;
    }
    if (!file->Write(data.data(), static_cast<int>(data.size()))) state.Error("Failed to write data.");
}
void ClsFile::Size(DiskFile* file, State& state) { state.PushInteger(file->Size()); }
void ClsFile::Close(DiskFile* file, State&) { file->Close(); }
void ClsFile::__gc(DiskFile* file, State& state) {
    *static_cast<DiskFile**>(lua_touserdata(state.L(), 1)) = nullptr;
    delete file;
}
} // namespace aw::lua
