// Sticker slots, projected bounds and model coloring.
.section .mdlview,"dr"
.set image_base, 0x10000000

// WeaponOverride::OnGetStickerAttributeBySlotIndexInt at 0x70b60, dispatch at 0x70bbe.
.balign 4
sticker_slot_targets:  // 0x70bf0
    .long image_base + 0x70bc5  // 0: sticker slot 0
    .long image_base + 0x70bca  // 1: sticker slot 1
    .long image_base + 0x70bcf  // 2: sticker slot 2
    .long image_base + 0x70bd4  // 3: sticker slot 3
    .long image_base + 0x70bd9  // 4: sticker slot 4

// EspProjection::CalcEntityRect at 0x76b10, dispatch at 0x76b31.
.balign 4
projected_bounds_targets:  // 0x76f38
    .long image_base + 0x76b38  // 0: AxisAligned
    .long image_base + 0x76bed  // 1: Oriented
    .long image_base + 0x76ce9  // 2: Hitboxes
    .long image_base + 0x76bed  // 3: Center
    .long image_base + 0x76bed  // 4: Label

// EspOverlay::DrawMatrixHitboxSet at 0x78020, dispatch at 0x780c1.
.balign 4
group_palette_targets:  // 0x785f0
    .long image_base + 0x780c8  // 1: head
    .long image_base + 0x78122  // 2: chest
    .long image_base + 0x780e4  // 3: stomach
    .long image_base + 0x78122  // 4: left_arm
    .long image_base + 0x78122  // 5: right_arm
    .long image_base + 0x78103  // 6: left_leg
    .long image_base + 0x78103  // 7: right_leg

// EspOverlay::DrawMatrixHitboxSet at 0x78020, dispatch at 0x78156.
.balign 4
group_intensity_targets:  // 0x7860c
    .long image_base + 0x7815d  // 1: head
    .long image_base + 0x78169  // 2: chest
    .long image_base + 0x78161  // 3: stomach
    .long image_base + 0x78169  // 4: left_arm
    .long image_base + 0x78169  // 5: right_arm
    .long image_base + 0x78165  // 6: left_leg
    .long image_base + 0x78165  // 7: right_leg

// ModelChams::OnDrawChamsModel, RVA 0x66580. Each pass has its own dispatch.
// Material 0 has a dedicated slot. Materials 7 through 99 share slot 8.
.macro material_indices
    .byte 0, 1, 2, 3, 4, 5, 6
    .fill 93, 1, 8
    .byte 7  // 100: wireframe
.endm

.balign 4
occluded_material_targets:  // 0x668a8, dispatch at 0x665dd
    .long image_base + 0x6666f  // off
    .long image_base + 0x665e4  // flat
    .long image_base + 0x665eb  // color
    .long image_base + 0x665f2  // metallic
    .long image_base + 0x665f9  // glow
    .long image_base + 0x66600  // pearlescent
    .long image_base + 0x66607  // bubble
    .long image_base + 0x6660e  // wireframe
    .long image_base + 0x6666f  // default
occluded_material_indices:  // 0x668cc
    material_indices

.balign 4
visible_material_targets:  // 0x66934, dispatch at 0x66686
    .long image_base + 0x6671d  // off
    .long image_base + 0x6668d  // flat
    .long image_base + 0x66694  // color
    .long image_base + 0x6669b  // metallic
    .long image_base + 0x666a2  // glow
    .long image_base + 0x666a9  // pearlescent
    .long image_base + 0x666b0  // bubble
    .long image_base + 0x666b7  // wireframe
    .long image_base + 0x6671d  // default
visible_material_indices:  // 0x66958
    material_indices

.balign 4
overlay_material_targets:  // 0x669c0, dispatch at 0x6680a
    .long image_base + 0x6689c  // off
    .long image_base + 0x66811  // flat
    .long image_base + 0x66818  // color
    .long image_base + 0x6681f  // metallic
    .long image_base + 0x66826  // glow
    .long image_base + 0x6682d  // pearlescent
    .long image_base + 0x66834  // bubble
    .long image_base + 0x6683b  // wireframe
    .long image_base + 0x6689c  // default
overlay_material_indices:  // 0x669e4
    material_indices
