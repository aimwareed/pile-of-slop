#pragma once

#include "../aw-core-x86/typedobject.hpp"
#include "../aw-gfx-x86/font.hpp"
#include "../aw-gfx-x86/fontresource.hpp"
#include "../aw-gfx-x86/resource.hpp"

namespace aw {
class EulerAngles;
class Vector2;
class Vector3;
struct CommonInit;
} // namespace aw

namespace aw::gfx {
class RenderResources;
} // namespace aw::gfx

namespace aw::cheat {

class EspBase
    : public aw::ModuleBaseImpl<EspBase, aw::TypedObject<EspBase, aw::ModuleBase>> {
public:
    EspBase();
    ~EspBase() override = default;

    virtual void OnInit(aw::CommonInit& ev);

    aw::gfx::RenderResources* GetResources() const { return m_resources; }
    aw::gfx::Font* GetFontMain() const { return m_fontMain.Get(); }
    aw::gfx::Font* GetFontBig() const { return m_fontBig.Get(); }
    aw::gfx::Font* GetFontSmall() const { return m_fontSmall.Get(); }
    aw::gfx::FontResource* GetMini7Resource() const { return m_mini7Res.Get(); }

private:
    aw::gfx::RenderResources* m_resources = nullptr;        // +0x08
    aw::gfx::ResourceRef<aw::gfx::Font> m_fontMain;         // +0x0C
    aw::gfx::ResourceRef<aw::gfx::Font> m_fontBig;          // +0x10
    aw::gfx::ResourceRef<aw::gfx::Font> m_fontSmall;        // +0x14
    aw::gfx::ResourceRef<aw::gfx::FontResource> m_mini7Res; // +0x18
};

class EspProjection {
public:
    virtual bool WorldToScreen(const aw::Vector3& world, aw::Vector2* outScreen) = 0;

    bool AxisAlignedBoxToScreen(
        const aw::Vector3& mins,
        const aw::Vector3& maxs,
        const aw::Vector3& origin,
        const aw::EulerAngles& angles,
        aw::Vector2* outMin,
        aw::Vector2* outMax);

    bool OrientedBoxToScreen(
        const aw::Vector3& mins,
        const aw::Vector3& maxs,
        const aw::Vector3& origin,
        const aw::EulerAngles& angles,
        aw::Vector2* outMin,
        aw::Vector2* outMax);

protected:
    ~EspProjection() = default;
};

} // namespace aw::cheat
