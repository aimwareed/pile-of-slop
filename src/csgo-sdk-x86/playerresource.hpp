#pragma once
#include "baseplayer.hpp"

namespace aw::csgo::sdk {
class RecvTable;
class PlayerResource : public BaseEntity {
public:
    static PlayerResource* Get();
    bool Connected(int index) const { return reinterpret_cast<const bool*>(reinterpret_cast<const char*>(this) + __prop_GetConnected)[index]; }
    int Kills(int index) const { return reinterpret_cast<const int*>(reinterpret_cast<const char*>(this) + __prop_GetKills)[index]; }
    int Deaths(int index) const { return reinterpret_cast<const int*>(reinterpret_cast<const char*>(this) + __prop_GetDeaths)[index]; }
    int Ping(int index) const { return reinterpret_cast<const int*>(reinterpret_cast<const char*>(this) + __prop_GetPing)[index]; }
    int Team(int index) const { return reinterpret_cast<const int*>(reinterpret_cast<const char*>(this) + __prop_GetTeam)[index]; }
    static int __init_IsAlive();
    static int __prop_IsAlive;
    static RecvTable* __init_DT_PlayerResource();
    static RecvTable* __table_DT_PlayerResource;
    static int __init_GetConnected();
    static int __prop_GetConnected;
    static int __init_GetDeaths();
    static int __prop_GetDeaths;
    static int __init_GetHealth();
    static int __prop_GetHealth;
    static int __init_GetKills();
    static int __prop_GetKills;
    static int __init_GetPing();
    static int __prop_GetPing;
    static int __init_GetTeam();
    static int __prop_GetTeam;
};

class CSPlayerResource : public PlayerResource {
public:
    int PlayerC4() const { return *reinterpret_cast<const int*>(reinterpret_cast<const char*>(this) + __prop_GetPlayerC4); }
    static RecvTable* __init_DT_CSPlayerResource();
    static RecvTable* __table_DT_CSPlayerResource;
    static int __init_GetArmor();
    static int __prop_GetArmor;
    static int __init_GetCompetitiveRanking();
    static int __prop_GetCompetitiveRanking;
    static int __init_GetPlayerC4();
    static int __prop_GetPlayerC4;
};
} // namespace aw::csgo::sdk
