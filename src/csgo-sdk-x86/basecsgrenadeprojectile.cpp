#include "grenade.hpp"
#include "baseplayer.hpp"
#include "modelinfo.hpp"
#include <cstring>

namespace aw::csgo::sdk {
CSWeaponID BaseCSGrenadeProjectile::GetWeaponID() {
    static RecvTable *decoy, *molotov, *smoke, *snowball;
    if (!decoy) {
        decoy = GetRecvTable(0x1dd7e33d);
        molotov = GetRecvTable(0x22522d81);
        smoke = GetRecvTable(0xb1cd6390);
        snowball = GetRecvTable(0x1ee9082c);
    }
    auto* entity = reinterpret_cast<BaseEntity*>(this);
    auto* table = entity->networkable.vtable->getClientClass(&entity->networkable)->table;
    if (table == __table_DT_BaseCSGrenadeProjectile) {
        auto* models = ModelInfo::Get();
        auto* model = entity->renderable.vtable->getModel(&entity->renderable);
        auto* name = models->vtable->getModelName(models, model);
        return std::memcmp(name + 20, "flas", 4) == 0 ? CSWeaponID::Flashbang : CSWeaponID::HEGrenade;
    }
    if (table == decoy) return CSWeaponID::Decoy;
    if (table == molotov) {
        static int incendiary;
        if (!incendiary) incendiary = GetRecvProp(molotov, 0x2c8249b2)->offset;
        return entity->Property<bool>(incendiary) ? CSWeaponID::Incendiary : CSWeaponID::Molotov;
    }
    if (table == smoke) return CSWeaponID::SmokeGrenade;
    if (table == snowball) return CSWeaponID::Snowball;
    return CSWeaponID::HEGrenade;
}
}
