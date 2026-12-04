#include "item.hpp"
#include "classhelper.hpp"

namespace aw::csgo::sdk {

RecvTable* Item::__init_DT_Item() { return GetRecvTableInternal(0x9e19c9d3); }
RecvTable* Item::__table_DT_Item = __init_DT_Item();
} // namespace aw::csgo::sdk
