#include "lua_security.hpp"
#include "context.hpp"
#include "../aw-ui-x86/variablemgr.hpp"

namespace aw::lua::ui {
namespace {
struct PermissionOption { const char* label; const char* key; bool ScriptPerms::*permission; const char* description; };
constexpr PermissionOption labels[] = {
    {"Allow scripts editing lua files", "editlua", &ScriptPerms::editLua, ""},
    {"Allow scripts editing cfg files", "editcfg", &ScriptPerms::editConfig, ""},
    {"Allow internet connections from scripts", "internet", &ScriptPerms::internet,
     "\xff\x02\xe5\x9e\x06\xff\xe2\x9a\xa0 This can leak your IP address or perform DoS attacks."},
    {"Allow game specific scripting (e.g. Panorama JS)", "gamescript", &ScriptPerms::gameScript,
     "\xff\x02\xe5\x9e\x06\xff\xe2\x9a\xa0 This can be used for malicious code with Steam API."},
    {"Allow insecure FFI library for extended API", "ffi", &ScriptPerms::ffi,
     "\xff\x02\xdb\x3e\x0e\xff\xe2\x9a\xa0 This is abusable for malware, run only trusted scripts."}
};
}
LuaSecurityGroup::LuaSecurityGroup(ObjectBase* parent) : Groupbox(parent),
    luaContext(GetModuleMgr()->FindModule<aw::lua::Context>()) {
    SetName("Lua Security", "luaperms");
    SetRect(16, automatic, 296, automatic);
    for (std::size_t i = 0; i < options.size(); ++i) {
        auto option = std::make_unique<aw::ui::Checkbox>(this);
        option->SetName(labels[i].label, labels[i].key);
        if (*labels[i].description) option->SetDescription(labels[i].description);
        option->SetValue(luaContext->permissions.*labels[i].permission);
        option->SetDefault();
        options[i] = std::move(option);
    }
    save = std::make_unique<aw::ui::Button>(this);
    save->SetName("Save Lua Permissions");
    save->SetCallback(aw::ui::ButtonThunk<LuaSecurityGroup, &LuaSecurityGroup::SavePermissions>, this);
    save->SetHeight(24);
    SetFlag(aw::ui::ObjectFlag::SkipConfig, true, true);
    SetFlag(aw::ui::ObjectFlag::DisableVarHelper, true, true);
    SetFlag(aw::ui::ObjectFlag::Restricted, true, true);
}

void LuaSecurityGroup::ReadCheckboxes() {
    for (std::size_t i = 0; i < options.size(); ++i)
        luaContext->permissions.*labels[i].permission = options[i]->GetValue();
}

void LuaSecurityGroup::LoadPermissions() {
    auto* vars = GetModuleMgr()->FindModule<aw::ui::VariableMgr>();
    vars->Load(vars->ReadConfigData("luaperms"), true);
    ReadCheckboxes();
}

void LuaSecurityGroup::SavePermissions() {
    ReadCheckboxes();
    std::string data;
    for (const auto& option : options) data += option->SaveToCommand(false);
    GetModuleMgr()->FindModule<aw::ui::VariableMgr>()->WriteConfigData("luaperms", data);
    luaContext->ResetState();
}
} // namespace aw::lua::ui
