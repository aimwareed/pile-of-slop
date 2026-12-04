#pragma once
#include "tab.hpp"
#include "filebrowser.hpp"
#include "groupbox.hpp"
#include "editbox.hpp"
#include "button.hpp"
#include <memory>

namespace aw::ui {
class AdvancedTab;
class ConfigurationTab : public Tab {
public:
    explicit ConfigurationTab(ObjectBase* parent);
    ~ConfigurationTab() override;
protected:
    using Args = std::vector<std::string>;
    AdvancedTab* GetAdvancedTab();
    std::string GetCurrentEntry();
    std::string ValidateConfigName(std::string name);
    void BtnNewSettings();
    void BtnRenameSettings();
    void BtnSaveSettings();
    void BtnLoadSettings();
    void BtnResetSettings();
    void BtnDeleteSettings();
    void BtnRefreshSettings();
    void BtnDefaultSettings();
    void BtnClipboardImport();
    void BtnClipboardExport();
    void CmdCfgDelete(Args& args);
    void CmdCfgLoad(Args& args);
    void CmdCfgReset(Args& args);
    void CmdCfgSave(Args& args);
private:
    void Confirm(std::string_view title, std::string message, std::string command);
    std::unique_ptr<Groupbox> browse;
    std::unique_ptr<FileBrowser> files;
    std::unique_ptr<Groupbox> file;
    std::unique_ptr<Editbox> filename;
    std::unique_ptr<Button> create, rename;
    std::unique_ptr<Groupbox> configuration;
    std::unique_ptr<Button> load, save, setDefault, reset, remove;
    std::unique_ptr<Groupbox> other;
    std::unique_ptr<Button> refresh, exportText, importText;
};
} // namespace aw::ui
