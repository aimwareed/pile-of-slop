#include "beam.hpp"
#include "classhelper.hpp"

namespace aw::csgo::sdk {

RecvTable* Beam::__init_DT_Beam() { return GetRecvTableInternal(0x30904291); }
RecvTable* Beam::__table_DT_Beam = __init_DT_Beam();
int Beam::__init_GetEndPos() { return GetRecvPropOffset(__table_DT_Beam, 0x9332be17); }
int Beam::__prop_GetEndPos = __init_GetEndPos();
int Beam::__init_GetOrigin() { return GetRecvPropOffset(__table_DT_Beam, 0x71ab0765); }
int Beam::__prop_GetOrigin = __init_GetOrigin();
} // namespace aw::csgo::sdk
