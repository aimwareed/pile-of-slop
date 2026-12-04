#include "esp_base.hpp"
#include "../aw-core-x86/eulerangles.hpp"
#include "../aw-core-x86/matrix3x4.hpp"
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-core-x86/vector2.hpp"
#include "../aw-core-x86/vector3.hpp"
#include "../aw-gfx-x86/renderresources.hpp"

#include <algorithm>
#include <cfloat>

namespace aw::rsrc {
struct Resource;
extern Resource cheat_rsrc_Mini_7_Condensed_Regular_ttf;
} // namespace aw::rsrc

namespace aw::cheat {

namespace {

bool ProjectCornersToScreen(
    EspProjection& projection,
    const aw::Vector3 (&corners)[8],
    aw::Vector2* outMin,
    aw::Vector2* outMax) {
    outMin->x = FLT_MAX;
    outMin->y = FLT_MAX;
    outMax->x = -FLT_MAX;
    outMax->y = -FLT_MAX;

    aw::Vector2 screen;
    for (const aw::Vector3& corner : corners) {
        if (!projection.WorldToScreen(corner, &screen)) {
            return false;
        }
        outMin->x = std::min(outMin->x, screen.x);
        outMin->y = std::min(outMin->y, screen.y);
        outMax->x = std::max(outMax->x, screen.x);
        outMax->y = std::max(outMax->y, screen.y);
    }

    return true;
}

} // namespace

EspBase::EspBase() {
    auto* modSys = aw::GetModuleSystem();
    mgr = modSys;
    modSys->RegisterModuleInternal(TypedObject<EspBase, ModuleBase>::StaticId(), this);
    m_resources = aw::GetModuleMgr()->FindOrCreateModule<aw::gfx::RenderResources>();
    modSys->RegisterCallback<CommonInit>(this, -10, CallbackFlags::Default, &EspBase::OnInit);
}

void EspBase::OnInit(aw::CommonInit& /*ev*/) {
    aw::gfx::FontStyle mainStyle{12, 400, false, false, false, true};
    m_fontMain = m_resources->CreateFont("Verdana", mainStyle);

    aw::gfx::FontStyle bigStyle{64, 700, false, true, true, false};
    m_fontBig = m_resources->CreateFont("Verdana", bigStyle);

    m_mini7Res = m_resources->LoadFontResource(&aw::rsrc::cheat_rsrc_Mini_7_Condensed_Regular_ttf);

    aw::gfx::FontStyle smallStyle{10, 400, false, false, false, true};
    m_fontSmall = m_resources->CreateFont("Mini 7 Condensed", smallStyle);
}

bool EspProjection::AxisAlignedBoxToScreen(
    const aw::Vector3& mins,
    const aw::Vector3& maxs,
    const aw::Vector3& origin,
    const aw::EulerAngles& angles,
    aw::Vector2* outMin,
    aw::Vector2* outMax) {
    const aw::Vector3 center{
        (mins.x + maxs.x) * 0.5f + origin.x,
        (mins.y + maxs.y) * 0.5f + origin.y,
        (mins.z + maxs.z) * 0.5f + origin.z,
    };

    const float halfXY = aw::Vector3(maxs.x - mins.x, maxs.y - mins.y, 0.0f).Length() * 0.5f;
    const float halfZ = aw::Vector3(0.0f, 0.0f, maxs.z - mins.z).Length() * 0.5f;

    const aw::EulerAngles yawOnly(0.0f, angles.yaw, 0.0f);
    aw::Vector3 fwd;
    aw::Vector3 right;
    yawOnly.Vectors(&fwd, &right, nullptr);

    fwd = {fwd.x * halfXY, fwd.y * halfXY, fwd.z * halfXY};
    right = {right.x * halfXY, right.y * halfXY, right.z * halfXY};

    const aw::Vector3 corners[8] = {
        {center.x - right.x, center.y - right.y, (center.z + halfZ) - right.z},
        {center.x + right.x, center.y + right.y, (center.z + halfZ) + right.z},
        {center.x - right.x, center.y - right.y, (center.z - halfZ) - right.z},
        {center.x + right.x, center.y + right.y, (center.z - halfZ) + right.z},
        {center.x - fwd.x, center.y - fwd.y, (center.z + halfZ) - fwd.z},
        {center.x + fwd.x, center.y + fwd.y, (center.z + halfZ) + fwd.z},
        {center.x - fwd.x, center.y - fwd.y, (center.z - halfZ) - fwd.z},
        {center.x + fwd.x, center.y + fwd.y, (center.z - halfZ) + fwd.z},
    };

    return ProjectCornersToScreen(*this, corners, outMin, outMax);
}

bool EspProjection::OrientedBoxToScreen(
    const aw::Vector3& mins,
    const aw::Vector3& maxs,
    const aw::Vector3& origin,
    const aw::EulerAngles& angles,
    aw::Vector2* outMin,
    aw::Vector2* outMax) {
    const aw::Matrix3x4 transform(angles, origin);
    aw::Vector3 localCorners[8];
    aw::CalcAABBCorners(mins, maxs, localCorners);

    aw::Vector3 worldCorners[8];
    for (int i = 0; i < 8; ++i) {
        worldCorners[i] = localCorners[i].Transform(transform);
    }

    return ProjectCornersToScreen(*this, worldCorners, outMin, outMax);
}

} // namespace aw::cheat
