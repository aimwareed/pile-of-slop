#pragma once
#include "../aw-core-x86/vector3.hpp"

namespace aw::csgo::sdk {
class RecvTable;
extern unsigned int s_gameRulesPtr;

struct ViewVectors {
    Vector3 view, hullMin, hullMax, duckHullMin, duckHullMax, duckView;
};
class CSGameRules {
public:
    struct VTable {
        void* slots0to29[30];
        const ViewVectors* (__thiscall *getViewVectors)(CSGameRules*);
        void* slots31to40[10];
        bool (__thiscall *allowThirdPersonCamera)(CSGameRules*);
    };
    const VTable* vtable;
    static CSGameRules* Get() { return *reinterpret_cast<CSGameRules**>(s_gameRulesPtr); }
    int GetGamePhase() const { return *reinterpret_cast<const int*>(reinterpret_cast<const char*>(this) + __prop_GetGamePhase); }
    bool IsFreezePeriod() const { return *reinterpret_cast<const bool*>(reinterpret_cast<const char*>(this) + __prop_IsFreezePeriod); }
    bool IsValveDS() const { return *reinterpret_cast<const bool*>(reinterpret_cast<const char*>(this) + __prop_IsValveDS); }
    static RecvTable* __init_DT_CSGameRulesProxy();
    static RecvTable* __table_DT_CSGameRulesProxy;
    static int __init_GetGamePhase();
    static int __prop_GetGamePhase;
    static int __init_IsFreezePeriod();
    static int __prop_IsFreezePeriod;
    static int __init_IsValveDS();
    static int __prop_IsValveDS;
};
} // namespace aw::csgo::sdk
