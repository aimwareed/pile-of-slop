#pragma once
namespace aw::lua::ui { class LuaEditor; }
namespace aw::csgo::ui { class AntiAimSelection; class StickerSelect; class WeaponGroupbox; class HitboxSelection; class SpectatorWindow; class MainWindow; }

#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-gfx-x86/resource.hpp"

namespace aw::gfx { class Font; class Texture; class FontResource; class RenderResources; struct RenderFrame; }
namespace aw::ui {
namespace component { class WindowTablist; class WindowSearch; class CheckButton; class TextEdit; }
class Window;
class Context;
struct DpiChanged;
struct WindowHeaderButton;

class Resources : public aw::Module<Resources> {
public:
    Resources();
    ~Resources() override;
private:
    friend class FileBrowser;
    friend class aw::csgo::ui::AntiAimSelection;
    friend class aw::csgo::ui::StickerSelect;
    friend class aw::csgo::ui::WeaponGroupbox;
    friend class aw::csgo::ui::HitboxSelection;
    friend class aw::csgo::ui::SpectatorWindow;
    friend class aw::csgo::ui::MainWindow;
    friend class aw::lua::ui::LuaEditor;
    friend class SettingsTab;
    friend class ActiveBinds;
    friend class ActiveBindsWindow;
    friend class Keybox;
    friend class Slider;
    friend class MessageBox;
    friend class ConsoleLog;
    friend class ConsoleInput;
    friend class Console;
    friend class Window;
    friend class component::WindowTablist;
    friend class component::WindowSearch;
    friend class component::CheckButton;
    friend class component::TextEdit;
    friend class ColorPicker;
    friend class Groupbox;
    friend class Multibox;
    friend class Radio;
    friend class Button;
    friend class Checkbox;
    friend class Editbox;
    friend class Listbox;
    friend class Combobox;
    friend class Tablist;
    friend WindowHeaderButton WindowExitButton(Window*, void (*)(Window*));
    void CreateFonts();
    void LoadResources();
    void OnBeginFrame(gfx::RenderFrame&);
    void OnInit(aw::CommonInit&);
    void OnDpiChanged(DpiChanged&);
    void ReloadPending();

    unsigned char fields8[4];
    gfx::ResourceRef<gfx::FontResource> regularFace, semiboldFace, boldFace;
    gfx::ResourceRef<gfx::Font> labelFont, semiboldFont, headerButtonFont, mediumFont, titleFont, consoleFont;
    gfx::ResourceRef<gfx::Texture> logo, checkmark, sliderAdd, sliderSubtract, sliderThumb, carouselButton;
    gfx::ResourceRef<gfx::Texture> consoleIcon, editorIcon, keyboardIcon, exitIcon, dropdownArrow;
    gfx::ResourceRef<gfx::Texture> alphaGrid, resizeIcon, folderIcon;
    bool reloadResources = true, reloadFonts = false;
    Context* context = nullptr;
    gfx::RenderResources* renderResources = nullptr;
};

#if defined(_MSC_VER) && defined(_M_IX86)
static_assert(sizeof(Resources) == 116);
#endif
} // namespace aw::ui
