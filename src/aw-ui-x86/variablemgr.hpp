#pragma once
#include "alias.hpp"

namespace aw::ui {
struct ConfigLoad : aw::TypedObject<ConfigLoad, aw::CallbackVars> {
    std::string_view data;
    bool settings = false;
};
struct ConfigReset : aw::TypedObject<ConfigReset, aw::CallbackVars> {};

class VariableMgr : public aw::Module<VariableMgr> {
public:
    VariableMgr();
    std::string Save(bool settings);
    void Load(std::string_view data, bool settings);
    void Reset();
    void OnConfigLoad(ConfigLoad& event);
    void OnConfigSave(ConfigSave& event);
    void OnConfigReset(ConfigReset& event);
    void LoadConfig(std::string_view name);
    void ResetConfig(std::string_view name);
    void SaveConfig(std::string_view name);
    std::string ReadConfigData(std::string_view name);
    void WriteConfigData(std::string_view name, std::string_view data);
protected:
    void CryptConfigData(unsigned char* data, unsigned int size, unsigned int key);
private:
    friend class ConfigurationTab;
    unsigned char fields8[4];
    Context* context;
    std::string currentConfig;
};
} // namespace aw::ui
