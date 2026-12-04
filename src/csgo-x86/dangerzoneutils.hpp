#pragma once
#include <string_view>
namespace aw::csgo::sdk { class BaseEntity; }
namespace aw::csgo::mod {
class DangerZoneUtils {
public:
    static std::string_view GetName(sdk::BaseEntity* entity);
    static bool IsItem(sdk::BaseEntity* entity);
    static bool IsTurret(sdk::BaseEntity* entity);
};
}
