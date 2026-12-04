#pragma once
#include "../aw-ui-x86/window.hpp"
#include <memory>

namespace aw::ui { class Text; class Listbox; class Checkbox; class Combobox; class ColorPicker; class Multibox; class Slider; class Button; }
namespace aw::csgo::sdk { class BaseEntity; class PlayerResource; }
namespace aw::csgo::ui {
class Player {
public:
    Player();
    Player(Player&&);
    bool active = false;
    int row = 0, list = -1, entityIndex = 0;
    std::string name;
    int account = 0, team = 0;
    bool highlight = false;
    gfx::Color highlightColor{255, 255, 255, 255};
    bool ignore = false;
    float priority = 0;
    bool force = false;
    int resolver = 0, bodyAim = 0, safePointHead = 0;
};
class PlayerListWindow : public aw::ui::Window {
public:
    explicit PlayerListWindow(aw::ui::Context* context);
    ~PlayerListWindow() override;
    void Update(aw::ui::ObjectUpdate& update) override;
    gfx::Color GetFriendHighlightColor(sdk::BaseEntity* entity);
    bool IsFriendHighlight(sdk::BaseEntity* entity);
    bool IsFriendIgnoreTarget(sdk::BaseEntity* entity);
    bool IsForceTarget(sdk::BaseEntity* entity);
    float GetTargetPriority(sdk::BaseEntity* entity);
    int GetBodyAimOverride(sdk::BaseEntity* entity);
    int GetResolverForce(sdk::BaseEntity* entity);
    int GetSafePointHeadOverride(sdk::BaseEntity* entity);
protected:
    static bool ListSelect(aw::ui::Listbox* list, unsigned row);
private:
    Player* FindRow(int list, unsigned row);
    template<int List>
    static void ListFormat(aw::ui::Listbox* list, unsigned row, std::string& name);
    void RebuildPlayerList();
    const Player* FindPlayer(sdk::BaseEntity* entity) const;
    void ApplyBtnCallback();
    std::vector<Player> players;
    int selectedList = -1;
    unsigned int selectedRow = 0;
    int lastTick = -1;
    sdk::PlayerResource* resource = nullptr;
    sdk::BaseEntity* localPlayer = nullptr;
    std::unique_ptr<aw::ui::Multibox> friendOptions;
    std::unique_ptr<aw::ui::Checkbox> highlight;
    std::unique_ptr<aw::ui::ColorPicker> highlightColor;
    std::unique_ptr<aw::ui::Checkbox> ignore;
    std::unique_ptr<aw::ui::Slider> priority;
    std::unique_ptr<aw::ui::Checkbox> force;
    std::unique_ptr<aw::ui::Combobox> resolver, bodyAim, safePointHead;
    std::unique_ptr<aw::ui::Text> friendlyLabel, enemyLabel;
    std::unique_ptr<aw::ui::Listbox> friendlyList, enemyList;
    std::unique_ptr<aw::ui::Button> apply;
};
}
