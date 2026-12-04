#pragma once
namespace aw::csgo::ui { class AntiAimSelection; class StickerSelect; class WeaponGroupbox; class GameSceneView; }
namespace aw::lua::ui { class LuaEditor; }

#include "object.hpp"
#include "../aw-core-x86/modulesystem.hpp"

#include <set>
#include <unordered_map>

namespace aw::ui {

struct ObjectOrder {
    bool operator()(const ObjectBase* a, const ObjectBase* b) const;
};

struct ObjectHasher {
    std::size_t operator()(unsigned int id) const;
};

class ObjectMgr : public Object<ObjectMgr>, public aw::Module<ObjectMgr> {
public:
    static constexpr unsigned int typeId = 0x5cb9cf91;
    ObjectMgr();
    void DeleteObject(ObjectBase* object);
    ObjectBase* FindObject(std::string_view name);
    std::string GetFullname(ObjectBase* object);
    unsigned int GetObjectId(ObjectBase* object);
    void ProcessDeletionQueue();
    void RegisterObject(ObjectBase* object, bool recursive);
    void SetObjectLock(ObjectBase* object);
    void UnregisterObject(ObjectBase* object, bool recursive);
    void UpdateObject(ObjectBase* object);
    void Update(ObjectUpdate& update) override;
protected:
    void UpdateTopMostObject();
private:
    friend class ObjectChildUpdate;
    friend class aw::csgo::ui::AntiAimSelection;
    friend class aw::csgo::ui::StickerSelect;
    friend class aw::csgo::ui::WeaponGroupbox;
    friend class aw::csgo::ui::GameSceneView;
    friend class aw::lua::ui::LuaEditor;
    friend class ColorPicker;
    friend class Multibox;
    friend class Keybox;
    friend class VariableMgr;
    friend class BindSystem;
    friend class CommandContext;
    friend class MessageBox;
    friend class ConsoleInput;
    friend class Console;
    friend class Window;
    friend class Listbox;
    friend class Combobox;
    friend class Tablist;
    friend class component::WindowSearch;
    // Container types are present in the linker names. Member names are inferred.
    std::set<ObjectBase*, ObjectOrder> ordered;
    std::unordered_map<unsigned int, ObjectBase*, ObjectHasher> byId;
    std::vector<ObjectBase*> deletionQueue;
    ObjectBase* locked;
    ObjectBase* updatedLock;
    ObjectBase* topMost;
    ObjectBase* hoveredWindow;
};

#if defined(_MSC_VER) && defined(_M_IX86) && _ITERATOR_DEBUG_LEVEL == 0
static_assert(sizeof(ObjectMgr) == 232);
#endif
} // namespace aw::ui
