#include "resources.hpp"
#include "context.hpp"
#include "ui_rsrc_data.hpp"
#include "../aw-gfx-x86/renderresources.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"

#include <limits>

namespace aw::ui {
Resources::Resources() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, -1000, CallbackFlags::Default, &Resources::OnInit);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Resources::OnDpiChanged);
    context = GetModuleMgr()->FindOrCreateModule<Context>();
    renderResources = GetModuleMgr()->FindOrCreateModule<gfx::RenderResources>();
    system->RegisterCallback(this, std::numeric_limits<int>::min(), CallbackFlags::Default, &Resources::OnBeginFrame);
}

Resources::~Resources() = default;

void Resources::LoadResources() {
    using namespace aw::rsrc;
    boldFace = renderResources->LoadFontResource(&ui_rsrc_TitilliumWeb_Bold_ttf);
    regularFace = renderResources->LoadFontResource(&ui_rsrc_TitilliumWeb_Regular_ttf);
    semiboldFace = renderResources->LoadFontResource(&ui_rsrc_TitilliumWeb_SemiBold_ttf);
    logo = renderResources->LoadTexture(&ui_rsrc_logo_png, 3);
    checkmark = renderResources->LoadTexture(&ui_rsrc_checkmark_png, 3);
    sliderAdd = renderResources->LoadTexture(&ui_rsrc_slider_add_png, 3);
    sliderSubtract = renderResources->LoadTexture(&ui_rsrc_slider_sub_png, 3);
    sliderThumb = renderResources->LoadTexture(&ui_rsrc_slider_bar_button_png, 3);
    carouselButton = renderResources->LoadTexture(&ui_rsrc_carouselbutton_png, 3);
    consoleIcon = renderResources->LoadTexture(&ui_rsrc_icon_console_png, 4);
    editorIcon = renderResources->LoadTexture(&ui_rsrc_icon_lua_editor_png, 4);
    keyboardIcon = renderResources->LoadTexture(&ui_rsrc_icon_keyboard_png, 4);
    exitIcon = renderResources->LoadTexture(&ui_rsrc_exitbutton_png, 3);
    dropdownArrow = renderResources->LoadTexture(&ui_rsrc_arrowdown_png, 3);
    alphaGrid = renderResources->LoadTexture(&ui_rsrc_alphagrid_png, 3);
    resizeIcon = renderResources->LoadTexture(&ui_rsrc_resizer_png, 3);
    folderIcon = renderResources->LoadTexture(&ui_rsrc_folder_png, 3);
}

void Resources::CreateFonts() {
    auto makeFont = [&](int height, int weight, const char* face = "Titillium Web") {
        gfx::FontStyle style{};
        style.height = context->dpi.VirtualToPhysical(height);
        style.weight = weight;
        style.antiAliased = true;
        return renderResources->CreateFont(face, style);
    };
    labelFont = makeFont(16, 600);
    semiboldFont = makeFont(18, 600);
    headerButtonFont = makeFont(18, 700);
    mediumFont = makeFont(18, 500);
    titleFont = makeFont(20, 600);
    consoleFont = makeFont(14, 400, "Consolas");
}

void Resources::ReloadPending() {
    if (reloadResources) {
        reloadResources = reloadFonts = false;
        LoadResources();
        CreateFonts();
    } else if (reloadFonts) {
        reloadFonts = false;
        CreateFonts();
    }
}

void Resources::OnBeginFrame(gfx::RenderFrame&) { ReloadPending(); }
void Resources::OnInit(aw::CommonInit&) { ReloadPending(); }
void Resources::OnDpiChanged(DpiChanged&) {
    if (logo) reloadFonts = true;
    else reloadResources = true;
}
} // namespace aw::ui
