#include "esp_projection.hpp"
#include "../aw-core-x86/round.hpp"
#include "../aw-core-x86/vector2.hpp"
#include "../csgo-sdk-x86/bonesetup.hpp"
#include <algorithm>
#include <limits>

namespace aw::csgo::mod {
bool EspProjection::CalcEntityRect(sdk::StudioHdr* studio, const Matrix3x4* transforms, EulerAngles& angles,
                                   Vector3& mins, Vector3& maxs, EntityRectType type,
                                   float& left, float& top, float& right, float& bottom) {
    Vector2 lo, hi;
    switch (type) {
    case EntityRectType::AxisAligned:
        if (!AxisAlignedBoxToScreen(mins, maxs, transforms->Position(), angles, &lo, &hi)) return false;
        break;
    case EntityRectType::Oriented:
    case EntityRectType::Center:
    case EntityRectType::Label:
        if (!OrientedBoxToScreen(mins, maxs, transforms->Position(), transforms->Angles(), &lo, &hi)) return false;
        if (type != EntityRectType::Oriented) {
            float x = (lo.x + hi.x) * 0.5f;
            float halfWidth = type == EntityRectType::Label ? 12.0f : 0.0f;
            lo.x = x - halfWidth;
            hi.x = x + halfWidth;
            lo.y = hi.y = (lo.y + hi.y) * 0.5f;
        }
        break;
    case EntityRectType::Hitboxes: {
        auto* set = reinterpret_cast<const sdk::StudioHitboxSet*>(reinterpret_cast<const char*>(studio) + studio->hitboxSetOffset);
        if (!set) return false;
        auto* boxes = reinterpret_cast<const sdk::StudioHitbox*>(reinterpret_cast<const char*>(set) + set->hitboxOffset);
        constexpr float limit = std::numeric_limits<float>::max();
        lo = {limit, limit};
        hi = {-limit, -limit};
        for (int i = 0; i < set->count; ++i) {
            const auto& box = boxes[i];
            float r = std::max(0.0f, box.radius);
            Vector3 corners[8];
            CalcAABBCorners({box.mins.x - r, box.mins.y - r, box.mins.z - r},
                            {box.maxs.x + r, box.maxs.y + r, box.maxs.z + r}, corners);
            for (const auto& corner : corners) {
                Vector2 screen;
                if (!WorldToScreen(corner.Transform(transforms[box.bone]), &screen)) return false;
                lo.x = std::min(lo.x, screen.x);
                lo.y = std::min(lo.y, screen.y);
                hi.x = std::max(hi.x, screen.x);
                hi.y = std::max(hi.y, screen.y);
            }
        }
        break;
    }
    default: return false;
    }
    left = RoundFloat(lo.x, 1);
    top = RoundFloat(lo.y, 1);
    right = RoundFloat(hi.x, 1);
    bottom = RoundFloat(hi.y, 1);
    return true;
}
}
