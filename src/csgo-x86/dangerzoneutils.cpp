#include "dangerzoneutils.hpp"
#include "../aw-core-x86/crc32.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/item.hpp"
#include "../csgo-sdk-x86/dronegun.hpp"
#include "../csgo-sdk-x86/modelinfo.hpp"
#include <cstring>
#include <unordered_map>

namespace aw::csgo::mod {
std::unordered_map<unsigned int, std::string> s_dangerZoneModels{
    {0x4da28d04, "briefcase"},
    {0x94acfbe5, "explosives"},
    {0xbb555ac8, "heavy weapons"},
    {0x21d5f99, "light weapons"},
    {0x30c4988a, "paradrop"},
    {0xe4138e2, "pistol"},
    {0xc0865f44, "heavy pistols"},
    {0x3f462d2, "random drop"},
    {0x786a6452, "tools"},
    {0xe05226, "heavy tools"},
    {0x59344fe7, "cashbag"},
    {0x1d19a43e, "cash"},
    {0xe99b93c2, "ammo"},
    {0xaa90de7d, "safe"},
    {0xde61540f, "parachute"},
    {0x2e21ae98, "exojump"},
    {0x20a9c4a7, "armor"},
    {0x7d9f98bc, "armor and helmet"},
    {0x93cceba9, "helmet"},
    {0x62bc460d, "drone tablet"},
    {0x2637f78b, "hires tablet"},
    {0x5c55416b, "zone tablet"},
    {0xca7ede8c, "jammer"},
};
bool DangerZoneUtils::IsTurret(sdk::BaseEntity* entity) {
    return entity->IsBaseClass(sdk::Dronegun::__table_DT_Dronegun, false);
}
bool DangerZoneUtils::IsItem(sdk::BaseEntity* entity) {
    if (entity->IsBaseClass(sdk::Item::__table_DT_Item, true)) return true;
    auto* cls = entity->networkable.vtable->getClientClass(&entity->networkable);
    return std::strncmp(cls->name, "CPhysProp", 9) == 0;
}
std::string_view DangerZoneUtils::GetName(sdk::BaseEntity* entity) {
    if (IsTurret(entity)) return "Turret";
    if (auto* model = entity->renderable.vtable->getModel(&entity->renderable)) {
        auto* models = sdk::ModelInfo::Get();
        if (auto* name = models->vtable->getModelName(models, model)) {
            auto found = s_dangerZoneModels.find(Crc32Str(name));
            if (found != s_dangerZoneModels.end()) return found->second;
        }
    }
    return "unknown item";
}
}
