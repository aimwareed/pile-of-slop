#pragma once
#include "../aw-ui-x86/object.hpp"
#include "../csgo-x86/replicated_animation.hpp"
#include "../csgo-x86/gamescene_entity.hpp"
#include <memory>

namespace aw::ui { class Slider; }
namespace aw::csgo::mod::impl { class RageAntiAim; }
namespace aw::csgo::ui {
class RageAntiAimTab;
class GameSceneView;
class VisualsChamsBuilder;
class AntiAimSelection;
class AntiAimSelectionEntity : public mod::GameSceneEntity {
public:
    explicit AntiAimSelectionEntity(AntiAimSelection* selection) : owner(selection) {}
    void PreDrawModel(hk::DrawModel& event) override;
private:
    AntiAimSelection* owner;
};
enum class AntiAimStyle { Off, Backward, Spinbot, Desync, DesyncJitter };
extern const char* AntiAimStyleName[5];
class alignas(16) AntiAimSelection : public aw::ui::Object<AntiAimSelection> {
public:
    static constexpr unsigned typeId = 654066453;
    AntiAimSelection(aw::ui::ObjectBase* parent, RageAntiAimTab* page);
    ~AntiAimSelection() override;
    void Load(std::string_view value) override;
    std::string Save() override;
    void Reset() override;
    void Update(aw::ui::ObjectUpdate& update) override;
private:
    friend class RageAntiAimTab;
    friend class mod::impl::RageAntiAim;
    friend class AntiAimSelectionEntity;
    void DrawRadius(aw::ui::ObjectUpdate& update, aw::ui::Rect& circle, aw::ui::Rect& bounds, float cx, float cy);
    void UpdateButtons(aw::ui::ObjectUpdate& update, const aw::ui::Rect& bounds);
    void SimulateAnimState(aw::ui::ObjectUpdate& update);
    void SimulateAntiAim(EulerAngles& primary, EulerAngles& secondary, bool& rebuild, float interval);
    void UpdateModel(aw::ui::ObjectUpdate& update);
    RageAntiAimTab* page;
    std::unique_ptr<GameSceneView> view;
    std::unique_ptr<mod::GameScene> scene;
    std::unique_ptr<AntiAimSelectionEntity> primary, secondary;
    std::unique_ptr<VisualsChamsBuilder> primaryMaterial, secondaryMaterial;
    using Model = std::unique_ptr<sdk::ModelHdr, void (*)(sdk::ModelHdr*)>;
    Model playerHdr{nullptr, nullptr}, weaponHdr{nullptr, nullptr};
    mod::ReplicatedBoneState bones;
    mod::ReplicatedAnimState primaryState, secondaryState;
    alignas(16) Matrix3x4 primaryBones[256], secondaryBones[256];
    double accumulator = 0;
    int field30120 = 0, tick = 0;
    float simulationTime = 1, jitterSide = 1;
    AntiAimStyle style = AntiAimStyle::Backward, defaultStyle = AntiAimStyle::Backward;
    float angle = 0, defaultAngle = 0;
    int direction = 0;
    float hover = 0, buttonHover[2]{};
    bool dragging = false;
    float dragOffset = 0;
    std::unique_ptr<aw::ui::Slider> rotation, spinSpeed;
    float spin = 0;
};
#if defined(_MSC_VER) && defined(_M_IX86) && _ITERATOR_DEBUG_LEVEL == 0
static_assert(sizeof(AntiAimSelection) == 0x75f0);
#endif
}
