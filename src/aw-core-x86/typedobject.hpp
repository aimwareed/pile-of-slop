#pragma once

#include <cstdint>

namespace aw {

class ModuleSystem;
class ModuleMgrBase;

template <typename TBase>
class TypedObjectBase {
public:
    virtual ~TypedObjectBase() = default;
    virtual unsigned int GetId() = 0;

    static inline unsigned int __typedIndexCount = 0;
};

template <typename T, typename TBase>
class TypedObject : public TBase {
public:
    static unsigned int StaticId() {
        if (__typedIndex == static_cast<unsigned int>(-1)) {
            __typedIndex = TypedObjectBase<TBase>::__typedIndexCount++;
        }
        return __typedIndex;
    }

    unsigned int GetId() override {
        return __typedIndex;
    }

    static inline unsigned int __typedIndex = static_cast<unsigned int>(-1);
};

class ModuleBase : public TypedObjectBase<ModuleBase> {};
class CallbackObject {};

struct CallbackVars : public TypedObjectBase<CallbackVars> {};

struct CommonInit : public TypedObject<CommonInit, CallbackVars> {
    ModuleSystem* system = nullptr;
    explicit CommonInit(ModuleSystem* sys = nullptr) : system(sys) {}
};

struct CommonShutdown : public TypedObject<CommonShutdown, CallbackVars> {};

struct CommonHook : public TypedObject<CommonHook, CallbackVars> {
    ModuleSystem* system = nullptr;
    explicit CommonHook(ModuleSystem* sys = nullptr) : system(sys) {}
};

struct CommonUnhook : public TypedObject<CommonUnhook, CallbackVars> {
    ModuleSystem* system = nullptr;
    explicit CommonUnhook(ModuleSystem* sys = nullptr) : system(sys) {}
};

template <typename T, typename TTyped>
class ModuleBaseImpl : public TTyped {
public:
    ModuleBaseImpl() = default;
    ModuleMgrBase* mgr = nullptr;
protected:
    explicit ModuleBaseImpl(ModuleMgrBase& manager);
};

template <typename T>
class ModuleWithFactory : public ModuleBaseImpl<T, TypedObject<T, ModuleBase>> {
public:
    static T* CreateModule() {
        return new T();
    }
protected:
    ModuleWithFactory();
};

} // namespace aw
