#pragma once

namespace aw::csgo::sdk {
class RecvTable;

class Item {
public:
    static RecvTable* __init_DT_Item();
    static RecvTable* __table_DT_Item;
};
} // namespace aw::csgo::sdk
