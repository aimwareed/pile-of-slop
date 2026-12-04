#pragma once
#include "../aw-cheat-x86/esp_builder_base.hpp"

namespace aw::csgo::sdk { class HandleEntity; class BaseEntity; }
namespace aw::csgo::mod {
class GameSceneEntity;
class EspBuilder : public cheat::EspBuilderBase {
public:
    using EspBuilderBase::EspBuilderBase;
    sdk::HandleEntity* entity;
    sdk::BaseEntity* GetBaseEntity() const { return reinterpret_cast<sdk::BaseEntity*>(entity); }
    GameSceneEntity* previewModel;
};
}
