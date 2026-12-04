#pragma once
namespace aw::csgo::ui { class VisualsSkins; }
namespace aw::lua::ui { class LuaScriptsTab; }
#include "object.hpp"
#include "scroll.hpp"
#include "../aw-gfx-x86/texture.hpp"

namespace aw::ui {
class Listbox;
void ListboxDefaultFormatFn(Listbox* list, unsigned int index, std::string& label);

struct ListboxEntry {
    ListboxEntry() = default;
    ListboxEntry(const std::string& name, const gfx::ResourceRef<gfx::Texture>& texture)
        : name(name), texture(texture) {}
    ListboxEntry(const ListboxEntry&) = default;
    ListboxEntry& operator=(const ListboxEntry&) = default;
    ListboxEntry(ListboxEntry&& other);
    ListboxEntry& operator=(ListboxEntry&&) = default;

    std::string name;
    gfx::ResourceRef<gfx::Texture> texture;
};

class Listbox : public Object<Listbox> {
public:
    static constexpr unsigned int typeId = static_cast<unsigned>(-306948488);
    explicit Listbox(ObjectBase* parent);
    ~Listbox() override;
    std::string GetEntry(unsigned int index);
    const std::vector<ListboxEntry>& GetEntries() const { return entries; }
    unsigned int GetSelected() const { return selected; }
    void SetSelected(unsigned int index) { selected = index; }
    void SetCallbacks(void (*formatter)(Listbox*, unsigned, std::string&), bool (*select)(Listbox*, unsigned)) {
        format = formatter;
        onSelect = select;
    }
    bool AllowVarHelper() override;
    void Update(ObjectUpdate& update) override;
    void AddEntry(const std::string& name, gfx::ResourceRef<gfx::Texture> texture);
    void Clear();
    void SetOptions(const std::vector<std::string>& values);
private:
    friend class aw::csgo::ui::VisualsSkins;
    friend class FileBrowser;
    friend class ConfigurationTab;
    friend class aw::lua::ui::LuaScriptsTab;
    friend class component::WindowSearch;
    friend void ListboxDefaultFormatFn(Listbox*, unsigned int, std::string&);
    bool holdingLock = false;
    std::vector<ListboxEntry> entries;
    unsigned int selected = 0;
    component::Scroll scroll;
    void (*format)(Listbox*, unsigned int, std::string&) = ListboxDefaultFormatFn;
    bool (*onSelect)(Listbox*, unsigned int) = nullptr;
    bool (*filter)(Listbox*, unsigned int) = nullptr;
};
#if defined(_MSC_VER) && defined(_M_IX86) && _ITERATOR_DEBUG_LEVEL == 0
static_assert(sizeof(Listbox) == 244 && sizeof(ListboxEntry) == 28);
#endif
} // namespace aw::ui
