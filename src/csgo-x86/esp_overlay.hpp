#pragma once
#include "esp_projection.hpp"
#include "../aw-core-x86/eulerangles.hpp"
#include "../aw-core-x86/matrix4.hpp"
#include "../aw-core-x86/modulemgrbase.hpp"
#include "../aw-core-x86/vector3.hpp"
#include "../aw-gfx-x86/color.hpp"
#include "../aw-gfx-x86/texture.hpp"
#include <vector>

namespace aw::gfx { class RenderContext; struct RenderFrame; }
namespace aw::csgo::hk { struct GameEvent; struct PostViewDrawScene; }
namespace aw::csgo::sdk { class BaseEntity; class BaseAnimating; class CSPlayer; class BaseCSGrenadeProjectile; class Inferno; struct StudioHitboxSet; }
namespace aw::csgo::mod {
class EspEntityBase;
struct EspDraw : TypedObject<EspDraw, CallbackVars> {
    gfx::RenderContext* context;
    sdk::CSPlayer* local;
    std::vector<sdk::BaseEntity*>* entities;
    std::vector<sdk::CSPlayer*>* players;
    std::vector<sdk::BaseCSGrenadeProjectile*>* projectiles;
    std::vector<sdk::Inferno*>* infernos;
};
struct EspEntity {
    sdk::BaseEntity* entity;
    float depth, alpha;
};
class EspOverlay : public cheat::EspBase {
public:
    virtual bool WorldToScreen(const Vector3&, float*, float*) = 0;
    virtual bool CalcEntityRect(sdk::BaseEntity*, float&, float&, float&, float&, bool) = 0;
    virtual void GetEntityBounds(sdk::BaseEntity*, Vector3*, Vector3*) = 0;
    virtual void GetEntityOrigin(sdk::BaseEntity*, Vector3*, EulerAngles*) = 0;
    virtual const Vector3& GetViewPosition() = 0;
    virtual const EulerAngles& GetViewAngles() = 0;
    virtual float CalcDistanceMultipler(const Vector3&) = 0;
    virtual void CalcOutOfView(const Vector3&, float*, float*, float*) = 0;
    virtual bool ShouldDrawOutOfView(sdk::BaseEntity*) = 0;
    virtual bool IsValidFilteredEntity(sdk::BaseEntity*) = 0;
    virtual bool IsValidRenderEntity(sdk::BaseEntity*) = 0;
    virtual std::vector<EspEntity>& GetDrawnEntities() = 0;
    virtual void DrawSkeleton(gfx::RenderContext*, gfx::Color, sdk::BaseAnimating*) = 0;
    virtual void DrawMatrixSkeleton(gfx::RenderContext*, sdk::StudioHdr*, Matrix3x4*, gfx::Color) = 0;
    virtual void DrawRecordHitboxes(gfx::RenderContext*, sdk::CSPlayer*) = 0;
    virtual void DrawHitboxes(gfx::RenderContext*, sdk::BaseAnimating*, gfx::Color, int) = 0;
    virtual void DrawMatrixHitboxes(gfx::RenderContext*, sdk::BaseAnimating*, Matrix3x4*, gfx::Color, int) = 0;
    virtual void DrawMatrixHitboxSet(gfx::RenderContext*, sdk::StudioHitboxSet*, Matrix3x4*, gfx::Color, int) = 0;
};
extern EspOverlay* g_espOverlay;

namespace impl {
class EspOverlay : public mod::EspOverlay, public mod::EspProjection {
public:
    EspOverlay();
    void OnInit(CommonInit&) override;
    struct DrawHitboxFace {
        Vector3 vertices[4];
        gfx::Color colors[4];
        float depth = -1;
    };
    const Vector3& GetViewPosition() override;
    const EulerAngles& GetViewAngles() override;
    float CalcDistanceMultipler(const Vector3& position) override;
    std::vector<EspEntity>& GetDrawnEntities() override;
    bool WorldToScreen(const Vector3& position, float* x, float* y) override;
    bool WorldToScreen(const Vector3& position, Vector2* point) override;
    void GetEntityBounds(sdk::BaseEntity* entity, Vector3* mins, Vector3* maxs) override;
    void DrawSkeleton(gfx::RenderContext* context, gfx::Color color, sdk::BaseAnimating* entity) override;
    void DrawMatrixSkeleton(gfx::RenderContext* context, sdk::StudioHdr* studio, Matrix3x4* bones, gfx::Color color) override;
    void DrawRecordHitboxes(gfx::RenderContext*, sdk::CSPlayer*) override;
    void DrawHitboxes(gfx::RenderContext* context, sdk::BaseAnimating* entity, gfx::Color color, int mode) override;
    void DrawMatrixHitboxes(gfx::RenderContext* context, sdk::BaseAnimating* entity, Matrix3x4* bones, gfx::Color color, int mode) override;
    void DrawMatrixHitboxSet(gfx::RenderContext* context, sdk::StudioHitboxSet* set, Matrix3x4* bones, gfx::Color color, int mode) override;
    void DrawFilledFace(std::vector<DrawHitboxFace>& faces, gfx::Color color, Vector3* vertices, Vector3* normals);
    void DrawFilledCube(std::vector<DrawHitboxFace>& faces, const Matrix3x4& transform, const Vector3& mins,
                        const Vector3& maxs, gfx::Color color, bool shaded);
    void DrawFilledCapsule(std::vector<DrawHitboxFace>& faces, const Vector3& start, const Vector3& end,
                           float radius, gfx::Color color, bool shaded);
    void OnPreRender(gfx::RenderFrame& frame);
    bool CalcEntityRect(sdk::BaseEntity*, float&, float&, float&, float&, bool) override;
    void GetEntityOrigin(sdk::BaseEntity*, Vector3*, EulerAngles*) override;
    void CalcOutOfView(const Vector3&, float*, float*, float*) override;
    bool ShouldDrawOutOfView(sdk::BaseEntity*) override;
    bool IsValidFilteredEntity(sdk::BaseEntity*) override;
    bool IsValidRenderEntity(sdk::BaseEntity*) override;
private:
    EspEntityBase* GetEspBuilderEntity(sdk::BaseEntity*);
    void UpdateSortedEntities(EspDraw&), OnEspDraw(EspDraw&);
    void OnGameEvent(hk::GameEvent&), OnPostViewDrawScene(hk::PostViewDrawScene&);
    void OnRender(gfx::RenderFrame&), NoRenderingThink();
    std::byte fields32[8]{};
    int lastViewFrame = 0;
    Matrix4 worldToClip, projectionTransposed, viewTransposed;
    Vector3 viewPosition, viewForward;
    EulerAngles viewAngles;
    float width = 0, height = 0;
    std::vector<EspEntity> entities;
    gfx::ResourceRef<gfx::Texture> arrow;
};
}
}
namespace aw {
template<> cheat::EspBase* ModuleWithFactory<cheat::EspBase>::CreateModule();
template<> csgo::mod::EspOverlay* ModuleMgr::CreateModule<csgo::mod::EspOverlay>();
}
