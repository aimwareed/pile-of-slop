#include "weapon_csbase.hpp"
#include "classhelper.hpp"

namespace aw::csgo::sdk {
RecvTable* EconEntity::__init_DT_EconEntity() { return GetRecvTableInternal(0xd102e1f9); }
int EconEntity::__init_GetAccountID() { return GetRecvPropOffset(__table_DT_EconEntity, 0x51c52825); }
int EconEntity::__init_GetCustomName() { return GetRecvPropOffset(__table_DT_EconEntity, 0x8469ffc0); }
int EconEntity::__init_GetFallbackPaintKit() { return GetRecvPropOffset(__table_DT_EconEntity, 0xd97a903d); }
int EconEntity::__init_GetFallbackSeed() { return GetRecvPropOffset(__table_DT_EconEntity, 0xc99d1830); }
int EconEntity::__init_GetFallbackStatTrak() { return GetRecvPropOffset(__table_DT_EconEntity, 0x6a49df25); }
int EconEntity::__init_GetFallbackWear() { return GetRecvPropOffset(__table_DT_EconEntity, 0xdcd966a1); }
int EconEntity::__init_GetItem() { return GetRecvPropOffset(__table_DT_EconEntity, 0x30123a0a); }
int EconEntity::__init_GetItemDefinitionIndex() { return GetRecvPropOffset(__table_DT_EconEntity, 0x373f47b8); }
int EconEntity::__init_GetItemIDHigh() { return GetRecvPropOffset(__table_DT_EconEntity, 0x9468e681); }
int EconEntity::__init_GetItemIDLow() { return GetRecvPropOffset(__table_DT_EconEntity, 0x4f536af9); }
int EconEntity::__init_GetOriginalOwnerXuid() { return GetRecvPropOffset(__table_DT_EconEntity, 0xb01afe87); }

RecvTable* EconEntity::__table_DT_EconEntity = __init_DT_EconEntity();
int EconEntity::__prop_GetAccountID = __init_GetAccountID();
int EconEntity::__prop_GetCustomName = __init_GetCustomName();
int EconEntity::__prop_GetFallbackPaintKit = __init_GetFallbackPaintKit();
int EconEntity::__prop_GetFallbackSeed = __init_GetFallbackSeed();
int EconEntity::__prop_GetFallbackStatTrak = __init_GetFallbackStatTrak();
int EconEntity::__prop_GetFallbackWear = __init_GetFallbackWear();
int EconEntity::__prop_GetItem = __init_GetItem();
int EconEntity::__prop_GetItemDefinitionIndex = __init_GetItemDefinitionIndex();
int EconEntity::__prop_GetItemIDHigh = __init_GetItemIDHigh();
int EconEntity::__prop_GetItemIDLow = __init_GetItemIDLow();
int EconEntity::__prop_GetOriginalOwnerXuid = __init_GetOriginalOwnerXuid();
} // namespace aw::csgo::sdk
