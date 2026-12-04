#pragma once
#include "../aw-ui-x86/tab.hpp"
#include "../aw-ui-x86/filebrowser.hpp"
#include "../aw-ui-x86/groupbox.hpp"
#include "../aw-ui-x86/button.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/editbox.hpp"
#include <memory>

namespace aw::lua { class Context; }
namespace aw::lua::ui {
bool LuaFileBrowserHighlight(aw::ui::FileBrowser* browser, unsigned int index);

class LuaScriptsTab : public aw::ui::Tab {
public:
    explicit LuaScriptsTab(aw::ui::ObjectBase* parent);
    ~LuaScriptsTab() override;
    void Update(aw::ui::ObjectUpdate& update) override;
    std::string ValidateScriptName(std::string name);
protected:
    friend class LuaEditor;
    friend class aw::lua::Context;
    void BtnRefreshScripts();
    void BtnCreateScript();
    void BtnRenameScript();
    void BtnEditScript();
    void BtnDeleteScript();
    void BtnLoadScript();
    void BtnUnloadScript();
    void BtnAutorunScript();
    void BtnResetLuaState();
    void CmdScriptDelete(std::vector<std::string>& args);
    std::string GetCurrentEntry();
private:
    void DeleteScript(const std::string& name);
    aw::lua::Context* GetLuaContext();
    std::unique_ptr<aw::ui::Groupbox> browserGroup;
    std::unique_ptr<aw::ui::FileBrowser> files;
    std::unique_ptr<aw::ui::Groupbox> fileGroup;
    std::unique_ptr<aw::ui::Editbox> filename;
    std::unique_ptr<aw::ui::Button> create, edit, rename;
    std::unique_ptr<aw::ui::Groupbox> scriptGroup;
    std::unique_ptr<aw::ui::Button> load, unload;
    std::unique_ptr<aw::ui::Checkbox> loadWithConfig;
    std::unique_ptr<aw::ui::Button> remove;
    std::unique_ptr<aw::ui::Groupbox> otherGroup;
    std::unique_ptr<aw::ui::Button> reset, refresh, autorun;
    aw::lua::Context* luaContext = nullptr;
};
} // namespace aw::lua::ui
