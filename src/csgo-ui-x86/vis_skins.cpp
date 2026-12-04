#include "menu_pages.hpp"
#include "menu_controls.hpp"
#include "gamesceneview.hpp"
#include "stickerselect.hpp"
#include "../aw-core-x86/string.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/slider.hpp"
#include "../csgo-sdk-x86/itemsystem.hpp"
#include "../csgo-x86/gamescene_econentity.hpp"
#include "../csgo-x86/gamescene_renderer.hpp"
#include "../csgo-x86/skinchanger.hpp"
#include <cstdlib>
#include <fmt/format.h>
#include <limits>

namespace aw::csgo::ui {
namespace {
std::string kitName(const char* token, const char* fallback) {
    auto* localize = sdk::IVGuiLocalize::Get();
    const wchar_t* name = localize->vtable->find(localize, token);
    return name ? UTF16ToUTF8(name) : std::string(fallback);
}
}

std::string SkinSavedItem::GenerateName() {
    if (!item) return {};
    const auto* localized = item->definition->GetLocalizedName();
    std::string name = localized ? UTF16ToUTF8(localized) : std::string(item->definition->name);
    if (item->paints.empty()) return name;

    const auto& kit = *item->paints[paintIndex];
    static constexpr unsigned char colors[][3] = {
        {255,255,255}, {175,175,175}, {100,171,228}, {75,105,205}, {136,71,250},
        {213,44,230}, {235,74,75}, {203,171,35}, {191,140,8}
    };
    const auto& rgb = colors[kit.rarity >= 1 && kit.rarity <= 8 ? kit.rarity : 0];
    const unsigned char escape[] = {0xff, 2, rgb[0], rgb[1], rgb[2], 0xff};
    name += " - ";
    name.append(reinterpret_cast<const char*>(escape), sizeof(escape));
    return name + kitName(kit.localizationToken, kit.name);
}

VisualsSkins::VisualsSkins(aw::ui::ObjectBase* parent) : Tab(parent) {
    preview = detail::makeGroup(this, {16, 16, 328, automatic}, "Preview");
    scene = mod::g_gameSceneRenderer->CreateScene();
    model = std::make_unique<mod::GameSceneEconEntity>();
    scene->AttachEntity(model.get());
    scene->width = scene->height = 296;
    scene->fov = 60;
    view = std::make_unique<GameSceneView>(preview.get(), scene.get());
    view->SetRect(0, automatic, 296, 296);
    view->angles = {0, 90, 0};
    view->minAngles = {-90, std::numeric_limits<float>::lowest(), 0};
    view->maxAngles = {90, std::numeric_limits<float>::max(), 0};

    stickerGroup = detail::makeGroup(this, {16, automatic, 328, automatic}, "Stickers");
    for (int i = 0; i < 5; ++i) {
        stickers[i] = std::make_unique<StickerSelect>(stickerGroup.get());
        stickers[i]->SetName(std::string(1, static_cast<char>('A' + i)));
        stickers[i]->SetRect(i * 40, 0, 32, 32);
    }

    listGroup = detail::makeGroup(this, {16, automatic, 328, automatic}, "List");
    remove = std::make_unique<aw::ui::Button>(listGroup.get());
    remove->SetRect(156, 0, 140, 28);
    remove->SetName("Remove");
    remove->SetCallback([](void* self) { static_cast<VisualsSkins*>(self)->RemoveSkinButton(); }, this);
    add = std::make_unique<aw::ui::Button>(listGroup.get());
    add->SetRect(0, 0, 140, 28);
    add->SetName("Add");
    add->SetCallback([](void* self) { static_cast<VisualsSkins*>(self)->AddSkinButton(); }, this);
    list = std::make_unique<aw::ui::Listbox>(listGroup.get());
    list->SetRect(0, automatic, 296, 150);
    list->onSelect = OnListSelect;

    configuration = detail::makeGroup(this, {360, 16, 264, automatic}, "Configuration");
    item = std::make_unique<aw::ui::Combobox>(configuration.get());
    item->SetName("Item");
    item->SetDescription("Select weapon or model.");
    item->SetOptions({"Test1", "Test2"});
    item->onChange = [](void* self) { static_cast<VisualsSkins*>(self)->OnItemSelect(); };
    item->callbackArgument = this;
    item->SetPos(0, 38);
    paintKit = std::make_unique<aw::ui::Combobox>(configuration.get());
    paintKit->SetName("Paint Kits");
    paintKit->SetDescription("Select skin of model.");
    paintKit->SetOptions({"Test1", "Test2"});
    wear = std::make_unique<aw::ui::Slider>(configuration.get());
    wear->SetName("Wear");
    wear->SetDescription("Quality of item texture.");
    wear->SetRange(0, 1, 0.01f);
    auto edit = [&](const char* name, const char* description) {
        auto box = std::make_unique<aw::ui::Editbox>(configuration.get());
        box->SetName(name);
        box->SetDescription(description);
        return box;
    };
    seed = edit("Seed", "Seed of texture generation.");
    statTrak = edit("StatTrak", "Kill counter of weapon.");
    customName = edit("Name", "Custom name of item.");
    enabled = detail::makeControl<aw::ui::Checkbox>(this, "Enabled", "enabled");
    enabled->SetPos(configuration->GetRect().x + 16, configuration->GetRect().y + 48);
    enabled->button.style = 1;
    enabled->SetValue(false);
    enabled->SetDefault();
}
VisualsSkins::~VisualsSkins() = default;

void VisualsSkins::InitializeSkins() { OnItemSelect(); }

void VisualsSkins::OnItemSelect() {
    paintKit->SetValue(0);
    std::vector<std::string> names;
    if (item->GetValue() < static_cast<int>(items.size())) {
        const auto& selected = items[item->GetValue()];
        for (auto* paint : selected.paints) names.push_back(kitName(paint->localizationToken, paint->name));
        paintKit->SetOptions(names);
        names.clear();
        for (auto* sticker : selected.stickers) names.push_back(kitName(sticker->localizationToken, sticker->name));
    } else {
        paintKit->SetOptions(names);
    }
    for (auto& sticker : stickers) sticker->SetOptions(names);
}

void VisualsSkins::AddSkinButton() {
    if (item->GetValue() >= static_cast<int>(items.size())) return;
    const auto& selected = items[item->GetValue()];
    int paint = paintKit->GetValue();
    int paintId = static_cast<unsigned>(paint) < selected.paints.size() ? selected.paints[paint]->id : 0;
    int indices[5];
    for (int i = 0; i < 5; ++i)
        indices[i] = stickers[i]->IsStickerSet() ? stickers[i]->GetStickerId() : -1;
    mod::g_skinChanger->AddSkin(selected.definition->index, paintId, fmt::to_string(wear->GetValue()),
                                seed->GetText(), statTrak->GetText(), customName->GetText(), indices);
}

void VisualsSkins::RemoveSkinButton() {
    auto index = list->GetSelected();
    if (index < saved.size()) {
        mod::g_skinChanger->RemoveSkin(saved[index].item->definition->index);
        saved.erase(saved.begin() + index);
    }
    if (index < list->entries.size()) list->entries.erase(list->entries.begin() + index);
}

bool VisualsSkins::OnListSelect(aw::ui::Listbox* list, unsigned index) {
    auto* page = static_cast<VisualsSkins*>(list->GetParent()->GetParent());
    if (index >= page->saved.size()) return true;
    const auto& saved = page->saved[index];
    page->item->SetValue(static_cast<int>(saved.item - page->items.data()));
    page->OnItemSelect();
    page->paintKit->SetValue(saved.paintIndex);
    for (int i = 0; i < 5; ++i) page->stickers[i]->SetStickerId(saved.stickers[i]);
    page->wear->SetValue(saved.wear);
    page->seed->Load(saved.seed);
    page->statTrak->Load(saved.statTrak);
    page->customName->Load(saved.customName);
    return true;
}

void VisualsSkins::Update(aw::ui::ObjectUpdate& update) {
    using aw::ui::ObjectFlag;
    bool disabled = !enabled->GetValue();
    for (auto* group : {preview.get(), listGroup.get(), configuration.get(), stickerGroup.get()})
        group->SetFlag(ObjectFlag::Disabled, disabled, false);

    bool noPaint = paintKit->options.empty();
    for (aw::ui::ObjectBase* control : std::array<aw::ui::ObjectBase*, 5>{
             paintKit.get(), wear.get(), seed.get(), statTrak.get(), customName.get()})
        control->SetFlag(ObjectFlag::Disabled, noPaint, false);
    for (auto& sticker : stickers) sticker->SetFlag(ObjectFlag::Disabled, noPaint, false);

    if (item->GetValue() < static_cast<int>(items.size())) {
        const auto& selected = items[item->GetValue()];
        const auto paint = static_cast<unsigned>(paintKit->GetValue());
        model->SetItemDefinitionIndex(selected.definition->index);
        model->SetPaintKit(paint < paintKit->options.size() && paint < selected.paints.size() ? selected.paints[paint]->id : 0);
        model->SetPaintKitSeed(std::atoi(seed->GetText().c_str()));
        model->SetPaintKitWear(wear->GetValue());
        model->SetStattrak(statTrak->GetText());
        model->SetCustomName(customName->GetText());
        const int slots = selected.definition->vtable->stickerSlots(selected.definition);
        for (int i = 0; i < 5; ++i) {
            auto& sticker = *stickers[i];
            sticker.SetFlag(ObjectFlag::Disabled, i >= slots, false);
            int index = sticker.IsStickerSet() ? sticker.GetStickerId() : -1;
            int id = static_cast<unsigned>(index) < selected.stickers.size() ? selected.stickers[index]->id : -1;
            model->SetSticker(static_cast<mod::StickerSlot>(i), id);
        }
    }
    Tab::Update(update);
}
} // namespace aw::csgo::ui
