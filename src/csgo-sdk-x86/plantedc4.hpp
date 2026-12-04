#pragma once

namespace aw::csgo::sdk {
class RecvTable;

class PlantedC4 {
public:
    static RecvTable* __init_DT_PlantedC4();
    static RecvTable* __table_DT_PlantedC4;
    static int __init_GetBlowTime();
    static int __prop_GetBlowTime;
    static int __init_GetBombDefuser();
    static int __prop_GetBombDefuser;
    static int __init_GetDefuseTime();
    static int __prop_GetDefuseTime;
    static int __init_IsBombTicking();
    static int __prop_IsBombTicking;
};
} // namespace aw::csgo::sdk
