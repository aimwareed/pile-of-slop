#include "lib_panorama.hpp"
#include "../aw-lua-x86/context.hpp"
#include "../csgo-sdk-x86/panorama.hpp"

namespace aw::csgo::lua {
void LibPanorama::Init(aw::lua::Context* owner) {
    LibraryBase::Init(owner);
    panorama = sdk::PanoramaUIEngine::Get();
    BeginTable("panorama");
    AddCFunction("RunScript", BindThunk<&LibPanorama::RunScript>);
    EndTable();
}
void LibPanorama::RunScript(aw::lua::State& state) {
    if (state.GetArgCount() < 1 || !context->AllowsGameScript()) return;
    auto script = state.GetString(1);
    if (auto* ui = panorama->vtable->getUIEngine(panorama)) {
        if (auto* root = sdk::GetPanoramaRootPanel(ui))
            ui->vtable->runScript(ui, root, script.data(), "panorama/layout/base.xml", 8, 10, 0, 0);
    }
}
}
