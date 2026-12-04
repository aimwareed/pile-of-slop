#pragma once
#include "../aw-core-x86/typedobject.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace aw::hk { enum class Button : uint16_t; class InputBase; }
namespace aw::gfx { struct RenderFrame; }
namespace aw::ui {
struct ConfigSave;
struct ConfigReset;
struct RegisterCommands;
class Context;
class CommandContext;

struct Bind {
    std::string command;
};

struct BindSwitch {
    BindSwitch();
    BindSwitch(const BindSwitch&);
    BindSwitch(BindSwitch&&);
    ~BindSwitch();
    std::string name;
    std::string values[2];
};

struct BindSwitchBase {
    BindSwitch* FindOrAddSlot(int index);
    std::vector<BindSwitch> slots;
};
struct BindHold : BindSwitchBase { bool down = false; };
struct BindToggle : BindSwitchBase { bool toggled = false; };

class BindSystem : public aw::ModuleBaseImpl<BindSystem, aw::TypedObject<BindSystem, aw::ModuleBase>> {
public:
    BindSystem();
    void AddBindHold(hk::Button key, const std::string& name, std::string* values);
    void AddBindToggle(hk::Button key, const std::string& name, std::string* values);
    bool IsBindHold(hk::Button key, const std::string& name);
    bool IsBindToggle(hk::Button key, const std::string& name);
    void RemoveBind(hk::Button key, const std::string& name);
private:
    friend class ActiveBinds;
    using Args = std::vector<std::string>;
    void OnInit(aw::CommonInit& init);
    void OnFrame(gfx::RenderFrame& frame);
    void OnConfigReset(ConfigReset& event);
    void OnConfigSave(ConfigSave& event);
    void OnRegisterCmds(RegisterCommands& event);
protected:
    void BindCommand(Args& args);
    void BindToggleCommand(Args& args);
    void BindHoldCommand(Args& args);
    void ClearBindsCommand(Args& args);
    void ListBindsCommand(Args& args);
    void UnbindCommand(Args& args);
    void UnbindHoldCommand(Args& args);
    void UnbindToggleCommand(Args& args);
    template<class Switch> void BindToggleOrHold(std::array<Switch, 256>& keys, Args& args);
private:
    void ClearSlots(BindSwitchBase& key);
    void ApplySlots(BindSwitchBase& key, bool state);
    std::array<Bind, 256> commands;
    std::array<BindToggle, 256> toggles;
    std::array<BindHold, 256> holds;
    hk::InputBase* input;
    Context* context;
    CommandContext* commandContext;
};

#if defined(_MSC_VER) && defined(_M_IX86) && _ITERATOR_DEBUG_LEVEL == 0
static_assert(sizeof(BindSwitch) == 72 && sizeof(BindSystem) == 0x3814);
#endif
} // namespace aw::ui
