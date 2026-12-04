#include "viewmodel.hpp"
#include "classhelper.hpp"

namespace aw::csgo::sdk {
RecvTable* BaseViewModel::__init_DT_BaseViewModel() { return GetRecvTableInternal(0x8c9587c4); }
int BaseViewModel::__init_GetModelIndex() { return GetRecvPropOffset(__table_DT_BaseViewModel, 0x97f1fbbe); }
int BaseViewModel::__init_GetSequence() { return GetRecvPropOffset(__table_DT_BaseViewModel, 0xe2ab8734); }
int BaseViewModel::__init_GetViewModelIndex() { return GetRecvPropOffset(__table_DT_BaseViewModel, 0xed1a84c3); }
int BaseViewModel::__init_GetWeapon() { return GetRecvPropOffset(__table_DT_BaseViewModel, 0xa02792c6); }

RecvTable* BaseViewModel::__table_DT_BaseViewModel = __init_DT_BaseViewModel();
int BaseViewModel::__prop_GetModelIndex = __init_GetModelIndex();
int BaseViewModel::__prop_GetSequence = __init_GetSequence();
int BaseViewModel::__prop_GetViewModelIndex = __init_GetViewModelIndex();
int BaseViewModel::__prop_GetWeapon = __init_GetWeapon();

RecvTable* BaseWeaponWorldModel::__init_DT_BaseWeaponWorldModel() { return GetRecvTableInternal(0xd2fa9b55); }
int BaseWeaponWorldModel::__init_GetCombatWeaponParent() { return GetRecvPropOffset(__table_DT_BaseWeaponWorldModel, 0xeb743175); }
int BaseWeaponWorldModel::__init_GetModelIndex() { return GetRecvPropOffset(__table_DT_BaseWeaponWorldModel, 0x97f1fbbe); }

RecvTable* BaseWeaponWorldModel::__table_DT_BaseWeaponWorldModel = __init_DT_BaseWeaponWorldModel();
int BaseWeaponWorldModel::__prop_GetCombatWeaponParent = __init_GetCombatWeaponParent();
int BaseWeaponWorldModel::__prop_GetModelIndex = __init_GetModelIndex();

RecvTable* PredictedViewModel::__init_DT_PredictedViewModel() { return GetRecvTableInternal(0x10a4ba0f); }

RecvTable* PredictedViewModel::__table_DT_PredictedViewModel = __init_DT_PredictedViewModel();

RecvTable* CSRagdoll::__init_DT_CSRagdoll() { return GetRecvTableInternal(0xd20d98c9); }
int CSRagdoll::__init_GetPlayer() { return GetRecvPropOffset(__table_DT_CSRagdoll, 0x510d4f45); }

RecvTable* CSRagdoll::__table_DT_CSRagdoll = __init_DT_CSRagdoll();
int CSRagdoll::__prop_GetPlayer = __init_GetPlayer();
} // namespace aw::csgo::sdk
