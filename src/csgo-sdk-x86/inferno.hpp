#pragma once
#include "baseplayer.hpp"

namespace aw::csgo::sdk {
class RecvTable;

class Inferno : public BaseEntity {
public:
    bool IsTouching(BaseEntity* entity);
    static RecvTable* __init_DT_Inferno();
    static RecvTable* __table_DT_Inferno;
    static int __init_GetFireCount();
    static int __prop_GetFireCount;
    static int __init_GetFireDeltaX();
    static int __prop_GetFireDeltaX;
    static int __init_GetFireDeltaY();
    static int __prop_GetFireDeltaY;
    static int __init_GetFireDeltaZ();
    static int __prop_GetFireDeltaZ;
    static int __init_IsFireBurning();
    static int __prop_IsFireBurning;
};
} // namespace aw::csgo::sdk
