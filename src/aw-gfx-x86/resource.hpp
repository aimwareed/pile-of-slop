#pragma once

#include <string>

namespace aw::gfx {

class RenderResources;

class ResourceBase {
public:
    ResourceBase();
    virtual ~ResourceBase() = default;
    virtual unsigned int GetType() = 0;

    void AttachResources(RenderResources* resources);
    void DecrementReferenceCount();
    const std::string& GetName() const;
    int GetReferenceCount() const;
    void IncrementReferenceCount();
    void SetName(const std::string& name);

    RenderResources* GetResources() const { return m_resources; }

private:
    std::string m_name;
    RenderResources* m_resources = nullptr;
    volatile long m_refCount = 0;
};

template <typename T>
class Resource : public ResourceBase {
public:
    unsigned int GetType() override { return T::kType; }
};

template <typename T>
class ResourceRef {
public:
    ResourceRef() = default;

    explicit ResourceRef(T* ptr) : m_ptr(ptr) {
        if (m_ptr) {
            m_ptr->IncrementReferenceCount();
        }
    }

    ResourceRef(const ResourceRef& other) : m_ptr(other.m_ptr) {
        if (m_ptr) {
            m_ptr->IncrementReferenceCount();
        }
    }

    ResourceRef(ResourceRef&& other) noexcept : m_ptr(other.m_ptr) {
        other.m_ptr = nullptr;
    }

    template <typename U>
    ResourceRef(const ResourceRef<U>& other) : m_ptr(other.Get()) {
        if (m_ptr) {
            m_ptr->IncrementReferenceCount();
        }
    }

    template <typename U>
    ResourceRef(ResourceRef<U>&& other) noexcept : m_ptr(other.Release()) {}

    ~ResourceRef() {
        Reset();
    }

    ResourceRef& operator=(const ResourceRef& other) {
        if (this != &other) {
            if (m_ptr) m_ptr->DecrementReferenceCount();
            m_ptr = other.m_ptr;
            if (m_ptr) m_ptr->IncrementReferenceCount();
        }
        return *this;
    }

    ResourceRef& operator=(ResourceRef&& other) noexcept {
        if (this != &other) {
            if (m_ptr) {
                m_ptr->DecrementReferenceCount();
            }
            m_ptr = other.m_ptr;
            other.m_ptr = nullptr;
        }
        return *this;
    }

    void Reset(T* ptr = nullptr) {
        if (m_ptr != ptr) {
            if (m_ptr) {
                m_ptr->DecrementReferenceCount();
            }
            m_ptr = ptr;
            if (m_ptr) {
                m_ptr->IncrementReferenceCount();
            }
        }
    }

    T* Release() {
        T* ptr = m_ptr;
        m_ptr = nullptr;
        return ptr;
    }

    T* Get() const { return m_ptr; }
    T* operator->() const { return m_ptr; }
    T& operator*() const { return *m_ptr; }
    explicit operator bool() const { return m_ptr != nullptr; }

    bool operator==(const ResourceRef& other) const { return m_ptr == other.m_ptr; }
    bool operator!=(const ResourceRef& other) const { return m_ptr != other.m_ptr; }

private:
    T* m_ptr = nullptr;
};

} // namespace aw::gfx
