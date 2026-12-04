#pragma once
#include <cstdint>

namespace aw::csgo::sdk {
class GameEventManager;
class GameEvent {
public:
    virtual ~GameEvent() = default;
    virtual const char* GetName() const = 0;
    virtual bool IsReliable() const = 0;
    virtual bool IsLocal() const = 0;
    virtual bool IsEmpty(const char* key) = 0;
    virtual bool GetBool(const char* key, bool fallback) = 0;
    virtual int GetInt(const char* key, int fallback) = 0;
    virtual std::uint64_t GetUint64(const char* key, std::uint64_t fallback) = 0;
    virtual float GetFloat(const char* key, float fallback) = 0;
    virtual const char* GetString(const char* key, const char* fallback) = 0;
    virtual const wchar_t* GetWString(const char* key, const wchar_t* fallback) = 0;
    virtual const void* GetPtr(const char* key, const void* fallback) = 0;
    virtual void SetBool(const char* key, bool value) = 0;
    virtual void SetInt(const char* key, int value) = 0;
    virtual void SetUint64(const char* key, std::uint64_t value) = 0;
    virtual void SetFloat(const char* key, float value) = 0;
    virtual void SetString(const char* key, const char* value) = 0;
};
class GameEventListener2 {
public:
    virtual ~GameEventListener2() = default;
    virtual void FireGameEvent(GameEvent*) = 0;
    virtual int GetEventDebugID();
};
} // namespace aw::csgo::sdk
