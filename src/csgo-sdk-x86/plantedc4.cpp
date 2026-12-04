#include "plantedc4.hpp"
#include "classhelper.hpp"

namespace aw::csgo::sdk {

RecvTable* PlantedC4::__init_DT_PlantedC4() { return GetRecvTableInternal(0x97752ecb); }
RecvTable* PlantedC4::__table_DT_PlantedC4 = __init_DT_PlantedC4();
int PlantedC4::__init_GetBlowTime() { return GetRecvPropOffset(__table_DT_PlantedC4, 0xb153b13d); }
int PlantedC4::__prop_GetBlowTime = __init_GetBlowTime();
int PlantedC4::__init_GetBombDefuser() { return GetRecvPropOffset(__table_DT_PlantedC4, 0x29ca04da); }
int PlantedC4::__prop_GetBombDefuser = __init_GetBombDefuser();
int PlantedC4::__init_GetDefuseTime() { return GetRecvPropOffset(__table_DT_PlantedC4, 0x57e5b8ab); }
int PlantedC4::__prop_GetDefuseTime = __init_GetDefuseTime();
int PlantedC4::__init_IsBombTicking() { return GetRecvPropOffset(__table_DT_PlantedC4, 0x345f0454); }
int PlantedC4::__prop_IsBombTicking = __init_IsBombTicking();
} // namespace aw::csgo::sdk
