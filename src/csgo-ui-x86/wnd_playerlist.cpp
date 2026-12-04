#include "wnd_playerlist.hpp"
#include "csgo_ui_rsrc_data.hpp"
#include "menu_controls.hpp"
#include "../aw-gfx-x86/renderresources.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-ui-x86/context.hpp"
#include "../aw-ui-x86/button.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/colorpicker.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/listbox.hpp"
#include "../aw-ui-x86/multibox.hpp"
#include "../aw-ui-x86/slider.hpp"
#include "../aw-ui-x86/text.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/playerinfo.hpp"
#include "../csgo-sdk-x86/playerresource.hpp"
#include <algorithm>

namespace aw::csgo::ui {
Player::Player() = default;
Player::Player(Player&&) = default;
PlayerListWindow::PlayerListWindow(aw::ui::Context* context) : Window(context) {
    SetIcon(context->GetRenderSystem()->GetResources()->LoadTexture(&rsrc::csgo_ui_rsrc_icon_player_png, 4), 0.75f);
    SetName("Players", "plist");
    SetRect(20, 20, 448, 470);

    auto makeLabel = [&](int x, const char* name) {
        auto label = std::make_unique<aw::ui::Text>(this);
        label->SetRect(x, 16, 200, automatic);
        label->SetText(name);
        return label;
    };
    friendlyLabel = makeLabel(16, "Friendlies");
    friendlyList = std::make_unique<aw::ui::Listbox>(this);
    friendlyList->SetRect(16, 32, 200, 184);
    friendlyList->SetCallbacks(ListFormat<0>, ListSelect);
    enemyLabel = makeLabel(232, "Enemies");
    enemyList = std::make_unique<aw::ui::Listbox>(this);
    enemyList->SetRect(232, 32, 200, 184);
    enemyList->SetCallbacks(ListFormat<1>, ListSelect);

    auto below = [](aw::ui::ObjectBase* object) {
        const auto& rect = object->GetRect();
        return rect.y + rect.h + 16;
    };
    friendOptions = detail::makeControl<aw::ui::Multibox>(this, "Friend", "friend");
    friendOptions->SetRect(16, 232, 200, automatic);
    highlight = detail::makeControl<aw::ui::Checkbox>(friendOptions.get(), "Highlight", "highlight");
    highlightColor = std::make_unique<aw::ui::ColorPicker>(highlight.get());
    ignore = detail::makeControl<aw::ui::Checkbox>(friendOptions.get(), "Ignore Target", "ignore");
    priority = detail::makeControl<aw::ui::Slider>(this, "Target Priority", "priority");
    priority->SetRect(16, below(friendOptions.get()), 200, automatic);
    priority->SetRange(1, 100, 1);
    force = detail::makeControl<aw::ui::Checkbox>(this, "Force Target", "forcetarget");
    force->SetRect(16, below(priority.get()), 200, automatic);
    apply = std::make_unique<aw::ui::Button>(this);
    apply->SetRect(16, 397, 416, automatic);
    apply->SetName("Apply");
    apply->SetCallback(aw::ui::ButtonThunk<PlayerListWindow, &PlayerListWindow::ApplyBtnCallback>, this);

    resolver = detail::makeControl<aw::ui::Combobox>(this, "Override Resolver", "resolver");
    resolver->SetRect(232, 232, 200, automatic);
    resolver->SetOptions({"Default", "On", "Off"});
    bodyAim = detail::makeControl<aw::ui::Combobox>(this, "Override Bodyaim", "bodyaim");
    bodyAim->SetRect(232, below(resolver.get()), 200, automatic);
    bodyAim->SetOptions({"Default", "On", "Off", "Force"});
    safePointHead = detail::makeControl<aw::ui::Combobox>(this, "Override Safe Point", "sp");
    safePointHead->SetRect(232, below(bodyAim.get()), 200, automatic);
    safePointHead->SetOptions({"Default", "On", "Off", "Force"});
}
PlayerListWindow::~PlayerListWindow() = default;

Player* PlayerListWindow::FindRow(int list, unsigned row) {
    for (auto& player : players) {
        if (player.list == list && static_cast<unsigned>(player.row) == row) return &player;
    }
    return nullptr;
}
template<int List>
void PlayerListWindow::ListFormat(aw::ui::Listbox* list, unsigned row, std::string& name) {
    auto* window = static_cast<PlayerListWindow*>(list->GetParent());
    auto* player = window->FindRow(List, row);
    const char* color = "\xff\x02\xff\xff\xff\xff";
    if (window->selectedList == List && list->GetSelected() == row) color = "\xff\x02\xd6\x20\x14\xff";
    else if (player && player->highlight) color = "\xff\x02\x03\xfc\x6f\xff";
    name.insert(0, color);
}
bool PlayerListWindow::ListSelect(aw::ui::Listbox* list, unsigned row) {
    auto* window = static_cast<PlayerListWindow*>(list->GetParent());
    if (list == window->friendlyList.get() || list == window->enemyList.get()) {
        window->selectedList = list == window->enemyList.get();
        window->selectedRow = row;
    }
    if (auto* player = window->FindRow(window->selectedList, window->selectedRow)) {
        window->highlight->SetValue(player->highlight);
        window->highlightColor->SetValue(player->highlightColor);
        window->ignore->SetValue(player->ignore);
        window->priority->SetValue(player->priority);
        window->force->SetValue(player->force);
        window->resolver->SetValue(player->resolver);
        window->bodyAim->SetValue(player->bodyAim);
        window->safePointHead->SetValue(player->safePointHead);
    }
    return true;
}

void PlayerListWindow::RebuildPlayerList() {
    auto& globals = sdk::GlobalVars::Client();
    if (lastTick == globals.tickcount) return;
    if (localPlayer && resource) {
        // Client indices include maxClients. The dump allocates one slot too few.
        players.resize(static_cast<std::size_t>(std::max(0, globals.maxClients)) + 1);
        for (auto& player : players) player.active = false;
        const int localIndex = localPlayer->networkable.vtable->entityIndex(&localPlayer->networkable);
        for (int index = 0; index <= globals.maxClients; ++index) {
            if (index == localIndex || !resource->Connected(index) || resource->Team(index) < 2) continue;
            auto* engine = sdk::EngineClient::Get();
            sdk::PlayerInfo info;
            if (!engine->vtable->getPlayerInfo(engine, index, &info) || info.fakeplayer) continue;
            engine->vtable->getPlayerInfo(engine, index, &info);
            auto& player = players[index];
            player.active = true;
            player.row = -1;
            player.entityIndex = index;
            player.name = info.name;
            player.team = resource->Team(index);
            player.list = localPlayer->GetTeamNumber() != player.team;
            if (player.account != info.friendsID) {
                player.account = info.friendsID;
                player.highlight = player.ignore = player.force = false;
                player.highlightColor = {255, 255, 255, 255};
                player.priority = 1;
                player.resolver = player.bodyAim = player.safePointHead = 0;
            }
        }
    }
    lastTick = globals.tickcount;
}

void PlayerListWindow::Update(aw::ui::ObjectUpdate& update) {
    localPlayer = sdk::GetLocalPlayer();
    resource = sdk::PlayerResource::Get();
    RebuildPlayerList();
    friendlyList->Clear();
    enemyList->Clear();
    for (auto& player : players) {
        if (!player.active) continue;
        auto* list = player.list == 0 ? friendlyList.get() : enemyList.get();
        player.row = static_cast<int>(list->GetEntries().size());
        list->AddEntry(player.name, {});
    }
    if (selectedList != -1) {
        const bool friendly = selectedList == 0;
        resolver->SetFlag(aw::ui::ObjectFlag::Disabled, friendly, false);
        bodyAim->SetFlag(aw::ui::ObjectFlag::Disabled, friendly, false);
        safePointHead->SetFlag(aw::ui::ObjectFlag::Disabled, friendly, false);
        auto* list = friendly ? friendlyList.get() : enemyList.get();
        if (selectedRow > list->GetEntries().size()) {
            selectedRow = 0;
            list->SetSelected(0);
        }
    }
    Window::Update(update);
}

const Player* PlayerListWindow::FindPlayer(sdk::BaseEntity* entity) const {
    auto index = static_cast<unsigned>(entity->networkable.vtable->entityIndex(&entity->networkable));
    return index < players.size() && players[index].active ? &players[index] : nullptr;
}
gfx::Color PlayerListWindow::GetFriendHighlightColor(sdk::BaseEntity* entity) {
    auto* player = FindPlayer(entity);
    return player ? player->highlightColor : gfx::Color{255, 255, 255, 255};
}
bool PlayerListWindow::IsFriendHighlight(sdk::BaseEntity* entity) {
    auto* player = FindPlayer(entity);
    return player && player->highlight;
}
bool PlayerListWindow::IsFriendIgnoreTarget(sdk::BaseEntity* entity) {
    auto* player = FindPlayer(entity);
    return player && player->ignore;
}
bool PlayerListWindow::IsForceTarget(sdk::BaseEntity* entity) {
    auto* player = FindPlayer(entity);
    return player && player->force;
}
float PlayerListWindow::GetTargetPriority(sdk::BaseEntity* entity) {
    auto* player = FindPlayer(entity);
    return player ? player->priority : 1.0f;
}
int PlayerListWindow::GetBodyAimOverride(sdk::BaseEntity* entity) {
    auto* player = FindPlayer(entity);
    return player ? player->bodyAim : 0;
}
int PlayerListWindow::GetSafePointHeadOverride(sdk::BaseEntity* entity) {
    auto* player = FindPlayer(entity);
    return player ? player->safePointHead : 0;
}
int PlayerListWindow::GetResolverForce(sdk::BaseEntity* entity) {
    auto* player = FindPlayer(entity);
    return player ? player->resolver : 0;
}
void PlayerListWindow::ApplyBtnCallback() {
    for (auto& player : players) {
        if (player.row != static_cast<int>(selectedRow) || player.list != selectedList) continue;
        player.highlight = highlight->GetValue();
        player.highlightColor = highlightColor->GetValue();
        player.ignore = ignore->GetValue();
        player.priority = priority->GetValue();
        player.force = force->GetValue();
        player.resolver = resolver->GetValue();
        player.bodyAim = bodyAim->GetValue();
        player.safePointHead = safePointHead->GetValue();
        return;
    }
}
}
