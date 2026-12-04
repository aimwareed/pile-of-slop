#pragma once

#include "canvas_resources.hpp"
#include "font.hpp"
#include "fontresource.hpp"
#include "resource.hpp"
#include "texture.hpp"
#include "../aw-core-x86/mutex.hpp"
#include "../aw-core-x86/typedobject.hpp"

#include <memory>
#include <set>
#include <string>

namespace aw::rsrc {
struct Resource;
}

namespace aw::gfx {

class RenderResources
    : public aw::ModuleBaseImpl<RenderResources, aw::TypedObject<RenderResources, aw::ModuleBase>> {
public:
    RenderResources();
    ~RenderResources() override;

    virtual ResourceRef<Texture> CreateTexture(unsigned int width, unsigned int height, unsigned int mipLevels);
    virtual ResourceRef<Texture> CreateRawTexture(unsigned int width, unsigned int height, unsigned int mipLevels);

    ResourceRef<Font> CreateFont(const char* faceName, FontStyle& style);
    void DeleteDeadResources();
    ResourceBase* FindResource(const std::string& name);
    std::string GetResourceName(aw::rsrc::Resource* res);
    ResourceRef<FontResource> LoadFontResource(aw::rsrc::Resource* res);
    ResourceRef<FontResource> LoadFontResource(const char* name, const void* data, unsigned int size);
    ResourceRef<Texture> LoadTexture(aw::rsrc::Resource* res, unsigned int mipLevels);

    void LockResources();
    void UnlockResources();
    void OnInit(aw::CommonInit& ev);
    void OnResourceCreate(std::unique_ptr<ResourceBase> resource);

    CanvasResources& GetCanvasResources() { return m_canvasResources; }

    template <typename Visitor>
    void ForEachResource(Visitor&& visitor) {
        for (const auto& res : m_resources) {
            visitor(res.get());
        }
    }

protected:
    ResourceRef<Texture> LoadTextureInternal(
        const char* name,
        const void* data,
        unsigned int size,
        unsigned int mipLevels);

private:
    aw::Mutex m_mutex;
    std::set<std::unique_ptr<ResourceBase>> m_resources;
    CanvasResources m_canvasResources;
};

} // namespace aw::gfx

namespace aw {
template<> gfx::RenderResources* ModuleWithFactory<gfx::RenderResources>::CreateModule();
}
