#include "weaponiconatlas.hpp"
#include "../aw-gfx-x86/renderresources.hpp"
#include "../aw-gfx-x86/svgloader.hpp"
#include "../csgo-sdk-x86/interface.hpp"
#include "../csgo-sdk-x86/itemsystem.hpp"
#include <algorithm>
#include <string_view>

namespace aw {
template<> csgo::mod::WeaponIconAtlas* ModuleWithFactory<csgo::mod::WeaponIconAtlas>::CreateModule() {
    return new csgo::mod::impl::WeaponIconAtlas();
}
}
namespace aw::csgo::mod::impl {
WeaponIconAtlas::~WeaponIconAtlas() = default;
WeaponIcon* WeaponIconAtlas::GetIcon(gfx::RenderResources* resources, int item, bool large) {
    auto& cache = icons[large];
    auto it = cache.find(item);
    if (it == cache.end()) {
        LoadIcon(resources, item, large);
        it = cache.find(item);
    }
    return it == cache.end() ? nullptr : &it->second;
}
void WeaponIconAtlas::LoadIcon(gfx::RenderResources* resources, int item, bool large) {
    WeaponIcon icon;
    auto* definition = sdk::GetItemSystem()->GetItemDefinitionByIndex(item);
    if (definition) {
        std::string_view name(definition->name);
        if (name.starts_with("weapon_")) name.remove_prefix(7);
        else if (name.starts_with("item_")) name.remove_prefix(5);
        std::string path = "materials/panorama/images/icons/equipment/";
        path.append(name).append(".svg");
        auto& files = sdk::IFileSystem::Get()->files;
        if (auto* handle = files.vtable->open(&files, path.c_str(), "rb", "GAME")) {
            const auto length = files.vtable->size(&files, handle);
            std::vector<char> xml(static_cast<size_t>(length) + 1);
            files.vtable->read(&files, xml.data(), length, handle);
            files.vtable->close(&files, handle);
            gfx::SVGLoader svg;
            if (svg.LoadFromBuffer(xml.data())) {
                const float scale = large ? 0.8f : 0.4f;
                float width, height;
                svg.GetImageSize(&width, &height);
                const int w = static_cast<int>(width * scale);
                const int h = static_cast<int>(height * scale);
                const int side = (std::max(w, h) + 63) & ~63;
                icon.texture = resources->CreateTexture(side, side, 1);
                auto* pixels = icon.texture->Lock();
                if (svg.Rasterize(pixels, side, side, scale)) {
                    icon.width = w;
                    icon.height = h;
                }
                icon.texture->Unlock();
            }
        }
    }
    icons[large][item] = std::move(icon);
}
}
