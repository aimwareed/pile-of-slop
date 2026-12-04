#include "renderresources.hpp"
#include "jpegloader.hpp"
#include "pngloader.hpp"
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-core-x86/rsrc.hpp"

#include <cstring>
#include <cstdint>
#include <fmt/format.h>

namespace aw::gfx {

RenderResources::RenderResources() {
    auto* modSys = aw::GetModuleSystem();
    mgr = modSys;
    modSys->RegisterModuleInternal(TypedObject<RenderResources, ModuleBase>::StaticId(), this);
    modSys->RegisterCallback<CommonInit>(this, 0, CallbackFlags::Default, &RenderResources::OnInit);
}

RenderResources::~RenderResources() {
    DeleteDeadResources();
}

ResourceRef<Texture> RenderResources::CreateTexture(unsigned int /*width*/, unsigned int /*height*/, unsigned int /*mipLevels*/) {
    return {};
}

ResourceRef<Texture> RenderResources::CreateRawTexture(unsigned int /*width*/, unsigned int /*height*/, unsigned int /*mipLevels*/) {
    return {};
}

ResourceRef<Font> RenderResources::CreateFont(const char* faceName, FontStyle& style) {
    auto font = std::make_unique<Font>(faceName, style);
    Font* rawPtr = font.get();
    rawPtr->AttachResources(this);
    rawPtr->SetName(fmt::format("{}.{}.{}", reinterpret_cast<std::uintptr_t>(rawPtr), faceName, style.height));
    OnResourceCreate(std::move(font));
    return ResourceRef<Font>(rawPtr);
}

void RenderResources::DeleteDeadResources() {
    MutexLock lock(m_mutex);
    for (auto it = m_resources.begin(); it != m_resources.end();) {
        if ((*it)->GetReferenceCount() > 0) {
            ++it;
        } else {
            it = m_resources.erase(it);
        }
    }
}

ResourceBase* RenderResources::FindResource(const std::string& name) {
    MutexLock lock(m_mutex);
    for (const auto& res : m_resources) {
        if (res->GetName() == name) {
            return res.get();
        }
    }
    return nullptr;
}

std::string RenderResources::GetResourceName(aw::rsrc::Resource* res) {
    return fmt::format("{}.{}", reinterpret_cast<std::uintptr_t>(res), res->ext);
}

ResourceRef<FontResource> RenderResources::LoadFontResource(aw::rsrc::Resource* res) {
    const std::vector<unsigned char> decrypted = res->Decrypt();
    const std::string name = GetResourceName(res);
    return LoadFontResource(name.c_str(), decrypted.data(), static_cast<unsigned int>(decrypted.size()));
}

ResourceRef<FontResource> RenderResources::LoadFontResource(const char* name, const void* data, unsigned int size) {
    auto fontRes = std::make_unique<FontResource>(data, size);
    FontResource* rawPtr = fontRes.get();
    rawPtr->AttachResources(this);
    rawPtr->SetName(name ? name : "");
    OnResourceCreate(std::move(fontRes));
    return ResourceRef<FontResource>(rawPtr);
}

ResourceRef<Texture> RenderResources::LoadTexture(aw::rsrc::Resource* res, unsigned int mipLevels) {
    const std::string name = GetResourceName(res);
    if (ResourceBase* existing = FindResource(name)) {
        if (existing->GetType() == Texture::kType) {
            return ResourceRef<Texture>(static_cast<Texture*>(existing));
        }
        return {};
    }

    const std::vector<unsigned char> decrypted = res->Decrypt();
    return LoadTextureInternal(
        name.c_str(),
        decrypted.data(),
        static_cast<unsigned int>(decrypted.size()),
        mipLevels);
}

ResourceRef<Texture> RenderResources::LoadTextureInternal(
    const char* name,
    const void* data,
    unsigned int size,
    unsigned int mipLevels) {
    const char* ext = name ? std::strrchr(name, '.') : nullptr;
    if (!ext) {
        return {};
    }

    const auto* bytes = static_cast<const unsigned char*>(data);
    if (_stricmp(ext, ".png") == 0) {
        PNGLoader loader;
        if (loader.LoadFromBuffer(bytes, size)) {
            ResourceRef<Texture> tex = CreateTexture(loader.width, loader.height, mipLevels);
            if (tex) {
                tex->SetName(name);
                tex->QueueUpdate(loader.pixels.data());
            }
            return tex;
        }
    } else if (_stricmp(ext, ".jpg") == 0) {
        JPEGLoader loader;
        if (loader.LoadFromBuffer(bytes, size)) {
            ResourceRef<Texture> tex = CreateTexture(loader.width, loader.height, mipLevels);
            if (tex) {
                tex->SetName(name);
                tex->QueueUpdate(loader.pixels.data());
            }
            return tex;
        }
    }

    return {};
}

void RenderResources::LockResources() {
    m_mutex.Lock(0x7FFFFFFF);
}

void RenderResources::UnlockResources() {
    m_mutex.Unlock();
}

void RenderResources::OnInit(CommonInit& /*ev*/) {
    m_canvasResources.LoadResources(this);
}

void RenderResources::OnResourceCreate(std::unique_ptr<ResourceBase> resource) {
    MutexLock lock(m_mutex);
    m_resources.insert(std::move(resource));
}

} // namespace aw::gfx
