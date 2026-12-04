#include "resource.hpp"
#include "renderresources.hpp"

#include <cstdint>
#include <fmt/format.h>
#include <intrin.h>

namespace aw::gfx {

ResourceBase::ResourceBase()
    : m_name(fmt::format("{}", reinterpret_cast<std::uintptr_t>(this))),
      m_resources(nullptr),
      m_refCount(0) {}

void ResourceBase::AttachResources(RenderResources* resources) {
    m_resources = resources;
}

void ResourceBase::DecrementReferenceCount() {
    _InterlockedDecrement(&m_refCount);
}

const std::string& ResourceBase::GetName() const {
    return m_name;
}

int ResourceBase::GetReferenceCount() const {
    return static_cast<int>(m_refCount);
}

void ResourceBase::IncrementReferenceCount() {
    _InterlockedIncrement(&m_refCount);
}

void ResourceBase::SetName(const std::string& name) {
    m_resources->LockResources();
    m_name = name;
    m_resources->UnlockResources();
}

} // namespace aw::gfx
