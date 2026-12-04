#include "weapongroupbox.hpp"
#include "csgo_ui_rsrc_data.hpp"
#include "../aw-core-x86/string.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/jpegloader.hpp"
#include "../aw-gfx-x86/renderresources.hpp"
#include "../aw-hk-x86/inputbase.hpp"
#include "../aw-ui-x86/context.hpp"
#include "../aw-ui-x86/objectmgr.hpp"
#include "../aw-ui-x86/popup.hpp"
#include "../aw-ui-x86/resources.hpp"
#include "../aw-ui-x86/window.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include <cmath>

namespace aw::csgo::ui {
using aw::ui::ObjectBase;
using aw::ui::ObjectUpdate;
using aw::ui::Rect;

std::vector<const char*> WeaponTypeName{
    "Shared", "Zeus", "Pistol", "Heavy Pistol", "Submachine Gun", "Rifle",
    "Shotgun", "Scout", "Auto Sniper", "Sniper", "Light Machine Gun", "Knife"
};
std::vector<const char*> WeaponTypeShortName{
    "shared", "zeus", "pistol", "hpistol", "smg", "rifle",
    "shotgun", "scout", "asniper", "sniper", "lmg", "knife"
};

WeaponGroupbox::WeaponGroupbox(ObjectBase* parent) : Groupbox(parent) {
    using namespace aw::rsrc;
    auto* resources = context->resources->renderResources;
    icons[Shared] = resources->LoadTexture(&csgo_ui_rsrc_weapon_shared_png, 4);
    Resource* jpegIcons[]{
        &csgo_ui_rsrc_weapon_taser_jpg, &csgo_ui_rsrc_weapon_glock_jpg, &csgo_ui_rsrc_weapon_revolver_jpg,
        &csgo_ui_rsrc_weapon_p90_jpg, &csgo_ui_rsrc_weapon_ak47_jpg, &csgo_ui_rsrc_weapon_xm1014_jpg,
        &csgo_ui_rsrc_weapon_ssg08_jpg, &csgo_ui_rsrc_weapon_g3sg1_jpg, &csgo_ui_rsrc_weapon_awp_jpg,
        &csgo_ui_rsrc_weapon_m249_jpg, &csgo_ui_rsrc_weapon_knife_jpg
    };
    for (int i = Zeus; i <= Knife; ++i)
        icons[i] = LoadJPEGWithAlpha(resources, jpegIcons[i - Zeus], 4);
}
WeaponGroupbox::~WeaponGroupbox() = default;

WeaponType WeaponGroupbox::FromCSWeapon(sdk::WeaponCSBase* weapon) {
    const auto item = weapon->GetItemDefinitionIndex();
    if (item == 31) return Zeus;
    const auto* data = weapon->GetCSWpnData();
    if (!data) return Shared;
    switch (data->type) {
    case 0: return Knife;
    case 1: return item == 1 || item == 64 ? HeavyPistol : Pistol;
    case 2: return SubmachineGun;
    case 3: return Rifle;
    case 4: return Shotgun;
    case 5:
        if (item == 38 || item == 11) return AutoSniper;
        return item == 40 ? Scout : Sniper;
    case 6: return LightMachineGun;
    default: return Shared;
    }
}

std::vector<ObjectBase*>& WeaponGroupbox::GetChildren() {
    if (entries.empty()) {
        for (int i = Shared; i < Knife + includeKnife; ++i) {
            auto& entry = entries.emplace_back(std::make_unique<WeaponEntry>(this));
            entry->SetName(WeaponTypeName[i], WeaponTypeShortName[i]);
            entry->SetRect(0, 0, rect.w, 0);
            entry->category = static_cast<WeaponType>(i);
        }
    }
    return children;
}

void WeaponGroupbox::Load(std::string_view value) {
    if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
        value.remove_prefix(1);
        value.remove_suffix(1);
    }
    for (int i = Shared; i < Knife + includeKnife; ++i) {
        if (AnsiLowerCompare(WeaponTypeName[i], value)) {
            selected = static_cast<WeaponType>(i);
            break;
        }
    }
}
void WeaponGroupbox::Reset() { selected = defaultCategory; }
std::string WeaponGroupbox::Save() { return '"' + std::string(WeaponTypeName[selected]) + '"'; }

gfx::ResourceRef<gfx::Texture> WeaponGroupbox::LoadJPEGWithAlpha(gfx::RenderResources* resources,
                                                               rsrc::Resource* asset, unsigned int levels) {
    const auto name = resources->GetResourceName(asset);
    if (auto* cached = resources->FindResource(name)) {
        if (cached->GetType() == gfx::Texture::kType)
            return gfx::ResourceRef<gfx::Texture>(static_cast<gfx::Texture*>(cached));
        return {};
    }
    const auto bytes = asset->Decrypt();
    gfx::JPEGLoader image;
    if (!image.LoadFromBuffer(bytes.data(), static_cast<unsigned int>(bytes.size()))) return {};

    float total = 0, count = 0;
    for (size_t i = 0; i < image.pixels.size(); i += 4) {
        const int sum = image.pixels[i] + image.pixels[i + 1] + image.pixels[i + 2];
        if (sum > 32) {
            total += sum;
            ++count;
        }
    }
    const float multiplier = count ? std::sqrt(765.0f / (total / count)) : 1.0f;
    constexpr int side = 128;
    const int top = (side - static_cast<int>(image.height)) / 2;
    std::vector<gfx::Color> output(side * side, {0, 0, 0, 0});
    for (int y = 0; y < side; ++y) {
        const auto sourceY = static_cast<unsigned int>(y - top);
        if (sourceY >= image.height) continue;
        for (unsigned int x = 0; x < std::min<unsigned int>(image.width, side); ++x) {
            const auto* p = &image.pixels[4 * (sourceY * image.width + x)];
            auto color = gfx::Color{p[0], p[1], p[2], p[3]}.ToColorF() * multiplier;
            color.Clamp();
            const float sum = color.r + color.g + color.b;
            if (sum < 128) color.a = 3 * sum;
            output[y * side + x] = color.ToColor();
        }
    }
    auto texture = resources->CreateTexture(side, side, levels);
    texture->SetName(name);
    texture->QueueUpdate(reinterpret_cast<const unsigned char*>(output.data()));
    return texture;
}

void WeaponGroupbox::UpdateWeapon(WeaponType weapon) {
    currentWeapon = !includeKnife && weapon == Knife ? Shared : weapon;
    effectiveCategory = selected == Shared ? Shared : currentWeapon;
    if (selected != Shared && previousWeapon != currentWeapon) {
        closeOnUpdate = true;
        previousWeapon = currentWeapon;
        if (currentWeapon != Shared) selected = currentWeapon;
    }
}

void WeaponGroupbox::Update(ObjectUpdate& update) {
    if (closeOnUpdate) {
        closeOnUpdate = open = false;
        if (update.objectMgr->locked == this) update.objectMgr->SetObjectLock(nullptr);
    }
    const Rect box = CalcRect(update);
    auto& list = update.render->GetRenderList();
    if (openAmount > 0 && update.window) {
        update.window->QueueTopmostObject({this, update.origin, list.GetScissor()});
        update.origin.y = box.y + box.h;
        return;
    }
    const int side = update.CalcDpi(40);
    Rect button{box.x + box.w - side, box.y, side, side};
    const auto fade = [&](float value, bool hovered) {
        return hovered ? std::min(1.0f, value + update.deltaSeconds * 15)
                       : std::max(0.0f, value - update.deltaSeconds * 7.5f);
    };
    const auto tint = [](float amount) {
        return gfx::InterpolateColor({255, 255, 255, 255}, {255, 57, 11, 255}, amount).ToColor();
    };

    openAmount = fade(openAmount, open);
    if (open || openAmount > 0) {
        const int count = Knife + includeKnife;
        const int height = update.CalcDpi(32);
        Rect popup{button.x + side, button.y, update.CalcDpi(192), count * height};
        if (open && update.input->IsButtonPressed(hk::Button::Mouse1) && !button.IsOver(update.cursor)) {
            if (popup.IsOver(update.cursor)) {
                selected = static_cast<WeaponType>((update.cursor.y - popup.y) / height);
                if (selected != Shared) effectiveCategory = previousWeapon = currentWeapon;
            }
            open = false;
            openAmount -= update.deltaSeconds * 7.5f;
        }
        if (openAmount > 0) aw::ui::detail::drawPopup(update, popup, openAmount, popup.x, [&] {
            for (int i = 0; i < count; ++i) {
                Rect row{popup.x, popup.y + i * height, popup.w, height};
                float& hover = rowHover[i];
                hover = fade(hover, row.IsOver(update.cursor));
                if (i == selected) hover = std::max(0.75f, hover);
                gfx::CanvasRoundRect face(&list);
                face.SetColor(gfx::InterpolateColor({100, 100, 100, 0}, {100, 100, 100, 100}, hover).ToColor());
                face.SetRoundFactor(update.CalcDpi(3.0f));
                face.Draw(row, true);
                row.x += update.CalcDpi(8);
                row.w = height;
                gfx::CanvasRect icon(&list, icons[i].Get());
                icon.SetColor(tint(hover));
                icon.DrawFilled(row);
                row.x += height;
                row.w = popup.w - height;
                gfx::CanvasText label(&list, update.resources->semiboldFont.Get());
                label.SetText(WeaponTypeName[i]);
                label.SetColor(tint(hover));
                label.Draw(row, gfx::CanvasTextAlign::Left);
            }
        }, 32, 200);
    } else rowHover.fill(0);

    const bool over = button.IsOver(update.cursor);
    buttonHover = fade(buttonHover, over);
    if (over && update.input->IsButtonPressed(hk::Button::Mouse1)) {
        open = !open;
        if (open) update.objectMgr->SetObjectLock(this);
    }
    if (open) buttonHover = 1;
    else if (update.objectMgr->locked == this) update.objectMgr->SetObjectLock(nullptr);
    for (auto* child : children) {
        if (child->GetType() == WeaponEntry::typeId)
            child->SetFlag(aw::ui::ObjectFlag::Hidden, child != children[selected], false);
    }
    Groupbox::Update(update);
    if (selected != Shared) button.x -= update.CalcDpi(8);
    gfx::CanvasRect icon(&list, icons[selected].Get());
    icon.SetColor(tint(buttonHover));
    icon.DrawFilled(button);
}
} // namespace aw::csgo::ui
