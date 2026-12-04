#pragma once

#include "coord.hpp"

#include <limits>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace aw::hk { enum class Button : uint16_t; }

namespace aw::ui {
namespace component { class TablistBase; class WindowTablist; class WindowSearch; }

class Context;
class ObjectUpdate;
class ObjectMgr;
class ObjectChildUpdate;

// Enumerator names are inferred from the users of each bit.
enum class ObjectFlag : int {
    Disabled = 0, Hidden = 1, PhysicalChildPositions = 2, OmitFromFullName = 3,
    ScriptCreated = 4, SkipConfig = 5, DisableVarHelper = 6, ScrollWithTab = 7, Restricted = 8
};

class ObjectBase {
public:
    explicit ObjectBase(ObjectBase* parent);
    virtual ~ObjectBase();
    virtual unsigned int GetType();
    virtual void Update(ObjectUpdate& update);
    virtual std::string Save();
    virtual void Load(std::string_view value);
    virtual void Reset();
    virtual void SetDefault();
    virtual bool AllowVarHelper();

    const std::string& GetName() const { return name; }
    ObjectBase* GetParent() const { return parent; }
    const std::string& GetShortName() const { return shortName; }
    const std::string& GetFullName() const { return fullName; }
    const std::vector<ObjectBase*>& GetChildren() const { return children; }
    Rect CalcRect(ObjectUpdate& update);
    void Delete();
    void DeleteAllChildren(ObjectBase* root);
    void DeleteAllChildren();
    ObjectBase* FindChild(std::string_view name, bool descend);
    ObjectBase* FindChildById(unsigned int id, bool descend);
    ObjectBase* FindChildByName(std::string_view name, bool descend);
    ObjectBase* FindChildByShortName(std::string_view name, bool descend);
    bool GetFlag(ObjectFlag flag);
    const Rect& GetRect();
    void LoadChecked(std::string_view value);
    void ResetChildren();
    std::string SaveToCommand(bool recursive);
    void SetDescription(std::string_view description);
    void SetFlag(ObjectFlag flag, bool enabled, bool recursive);
    void SetName(std::string_view name, std::string_view shortName);
    void SetName(std::string_view name);
    void SetPos(const Coord& pos);
    void SetPos(int x, int y);
    void SetPosX(int x) { rect.x = x; }
    void SetPosY(int y) { rect.y = y; }
    void SetWidth(int width) { rect.w = width; }
    void SetHeight(int height) { rect.h = height; }
    void SetRect(const Rect& rect);
    void SetRect(int x, int y, int width, int height);
    void SetShortName(std::string_view shortName);
    void UnlinkChildren(ObjectBase* child);
    void UpdateChildren(ObjectUpdate& update, bool layout);

protected:
    friend class ActiveBinds;
    // The manager constructs the root in place without linking a parent.
    ObjectBase() = default;
    static constexpr int automatic = std::numeric_limits<int>::min();
    friend class ColorPicker;
    friend class Multibox;
    friend class ConsoleInput;
    friend class VariableMgr;
    friend class BindSystem;
    friend class UtilCommands;
    friend class ConVar;
    friend class ConfigurationTab;
    friend class CommandContext;
    friend class MessageBox;
    friend class XMLDocument;
    friend class ObjectChildUpdate;
    friend class ObjectMgr;
    friend class Context;
    friend class Window;
    friend class Tablist;
    friend class component::TablistBase;
    friend class component::WindowTablist;
    friend class component::WindowSearch;
    friend struct ObjectOrder;

    // Member names are inferred from the hierarchy, layout and naming routines.
    Context* context = nullptr;
    ObjectBase* parent = nullptr;
    std::vector<ObjectBase*> children;
    unsigned int flags = 0;
    Rect rect{automatic, automatic, automatic, automatic};
    Coord updateExtent{};
    unsigned int id = 0;
    std::string fullName, shortName, name, description;
    hk::Button boundButton{}; // Window::PostUpdateObject reads this word for the key label.
};

template<class T> class Object : public ObjectBase {
public:
    using ObjectBase::ObjectBase;
    unsigned int GetType() override { return T::typeId; }
};

#if defined(_MSC_VER) && defined(_M_IX86) && _ITERATOR_DEBUG_LEVEL == 0
static_assert(sizeof(ObjectBase) == 156);
#endif

} // namespace aw::ui
