#pragma once
#include "../aw-cheat-x86/esp_base.hpp"
#include "../aw-core-x86/matrix3x4.hpp"
namespace aw::csgo::sdk { struct StudioHdr; }
namespace aw::csgo::mod {
enum class EntityRectType { AxisAligned, Oriented, Hitboxes, Center, Label };
class EspProjection : public cheat::EspProjection {
public:
    bool CalcEntityRect(sdk::StudioHdr* studio, const Matrix3x4* transforms, EulerAngles& angles,
                        Vector3& mins, Vector3& maxs, EntityRectType type, float& left, float& top, float& right, float& bottom);
};
}
