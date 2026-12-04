// Menu preview and item display dispatch.
// Fixed targets use the original PE image base.
.section .prevtab,"dr"
.set image_base, 0x10000000

// WeaponGroupbox::FromCSWeapon at 0xa70b0, dispatch at 0xa70e9.
.balign 4
weapon_category_targets:  // 0xa7164
    .long image_base + 0xa7159  // 0: knife
    .long image_base + 0xa70f0  // 1: pistol, select by item ID
    .long image_base + 0xa7112  // 2: submachine gun
    .long image_base + 0xa7119  // 3: rifle
    .long image_base + 0xa7120  // 4: shotgun
    .long image_base + 0xa7127  // 5: sniper, select by item ID
    .long image_base + 0xa7152  // 6: light machine gun

// SkinSavedItem::GenerateName at 0xaef10, dispatch at 0xaf191.
.balign 4
rarity_color_targets:  // 0xaf478
    .long image_base + 0xaf198  // 1: 175, 175, 175
    .long image_base + 0xaf1ac  // 2: 100, 171, 228
    .long image_base + 0xaf1bd  // 3: 75, 105, 205
    .long image_base + 0xaf1ce  // 4: 136, 71, 250
    .long image_base + 0xaf1df  // 5: 213, 44, 230
    .long image_base + 0xaf1f0  // 6: 235, 74, 75
    .long image_base + 0xaf201  // 7: 203, 171, 35
    .long image_base + 0xaf212  // 8: 191, 140, 8

// HitboxSelection::FromStudio at 0xb02c0, dispatch at 0xb02cd.
.balign 4
hitbox_choice_targets:  // 0xb0320
    .long image_base + 0xb031d  // 1: head
    .long image_base + 0xb02d4  // 2: chest
    .long image_base + 0xb02da  // 3: pelvis or stomach by index
    .long image_base + 0xb02e8  // 4: arms
    .long image_base + 0xb02e8  // 5: arms
    .long image_base + 0xb02ee  // 6: thighs, calves or feet by index
    .long image_base + 0xb02ee  // 7: thighs, calves or feet by index
    .long image_base + 0xb02d4  // 8: chest

// AntiAimSelection::SimulateAntiAim at 0xb4140, dispatch at 0xb41a1.
.balign 4
preview_style_targets:  // 0xb437c
    .long image_base + 0xb41a8  // 0: Off
    .long image_base + 0xb41b4  // 1: Backward
    .long image_base + 0xb41c2  // 2: Spinbot
    .long image_base + 0xb4236  // 3: Desync
    .long image_base + 0xb42d4  // 4: DesyncJitter

// AntiAimSelection::UpdateModel at 0xb4960, dispatch at 0xb4a92.
.balign 4
preview_secondary_model_targets:  // 0xb4ae4
    .long image_base + 0xb4a99  // 0: Off, hide
    .long image_base + 0xb4a99  // 1: Backward, hide
    .long image_base + 0xb4a99  // 2: Spinbot, hide
    .long image_base + 0xb4aa5  // 3: Desync, show
    .long image_base + 0xb4aa5  // 4: DesyncJitter, show

// EspSceneView::Update at 0xb50c0, dispatch at 0xb58c5.
.balign 4
preview_drop_zone_targets:  // 0xb5c64
    .long image_base + 0xb58cc  // 0: top gradient
    .long image_base + 0xb590e  // 1: bottom gradient
    .long image_base + 0xb58f8  // 2: left gradient
    .long image_base + 0xb58e2  // 3: right gradient
    .long image_base + 0xb5924  // 4: center, solid color
