#include "dronegun.hpp"
#include "classhelper.hpp"

namespace aw::csgo::sdk {

RecvTable* Dronegun::__init_DT_Dronegun() { return GetRecvTableInternal(0xa0a011da); }
RecvTable* Dronegun::__table_DT_Dronegun = __init_DT_Dronegun();
} // namespace aw::csgo::sdk
