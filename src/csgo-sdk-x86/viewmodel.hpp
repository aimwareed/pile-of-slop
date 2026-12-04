#pragma once

namespace aw::csgo::sdk {
class RecvTable;
class BaseViewModel {
public:
    static RecvTable* __init_DT_BaseViewModel();
    static RecvTable* __table_DT_BaseViewModel;
    static int __init_GetModelIndex();
    static int __prop_GetModelIndex;
    static int __init_GetSequence();
    static int __prop_GetSequence;
    static int __init_GetViewModelIndex();
    static int __prop_GetViewModelIndex;
    static int __init_GetWeapon();
    static int __prop_GetWeapon;
};

class BaseWeaponWorldModel {
public:
    static RecvTable* __init_DT_BaseWeaponWorldModel();
    static RecvTable* __table_DT_BaseWeaponWorldModel;
    static int __init_GetCombatWeaponParent();
    static int __prop_GetCombatWeaponParent;
    static int __init_GetModelIndex();
    static int __prop_GetModelIndex;
};

class PredictedViewModel : public BaseViewModel {
public:
    static RecvTable* __init_DT_PredictedViewModel();
    static RecvTable* __table_DT_PredictedViewModel;
};

class CSRagdoll {
public:
    static RecvTable* __init_DT_CSRagdoll();
    static RecvTable* __table_DT_CSRagdoll;
    static int __init_GetPlayer();
    static int __prop_GetPlayer;
};
} // namespace aw::csgo::sdk
