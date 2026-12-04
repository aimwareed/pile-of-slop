#pragma once

namespace aw::csgo::sdk {
class RecvTable;

class Beam {
public:
    static RecvTable* __init_DT_Beam();
    static RecvTable* __table_DT_Beam;
    static int __init_GetEndPos();
    static int __prop_GetEndPos;
    static int __init_GetOrigin();
    static int __prop_GetOrigin;
};
} // namespace aw::csgo::sdk
