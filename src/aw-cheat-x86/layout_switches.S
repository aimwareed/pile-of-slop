// Bar, icon and text placement in the overlay layout.
.section .awlayout,"dr"
.set image_base, 0x10000000

// EspBuilderBase::DrawBar at 0x17d190, dispatch at 0x17d1b4.
.balign 4
bar_position_targets:  // 0x17d714
    .long image_base + 0x17d1bb  // 0: Top
    .long image_base + 0x17d200  // 1: Bottom
    .long image_base + 0x17d284  // 2: Left
    .long image_base + 0x17d245  // 3: Right
    .long image_base + 0x17d2c3  // 4: Center

// EspBuilderBase::DrawBar at 0x17d190, dispatch at 0x17d47e.
.balign 4
bar_fill_targets:  // 0x17d728
    .long image_base + 0x17d485  // 0: Top
    .long image_base + 0x17d485  // 1: Bottom
    .long image_base + 0x17d4c6  // 2: Left
    .long image_base + 0x17d4c6  // 3: Right
    .long image_base + 0x17d485  // 4: Center

// EspBuilderBase::DrawBar at 0x17d190, dispatch at 0x17d591.
.balign 4
bar_label_targets:  // 0x17d73c
    .long image_base + 0x17d598  // 0: Top
    .long image_base + 0x17d598  // 1: Bottom
    .long image_base + 0x17d5c5  // 2: Left
    .long image_base + 0x17d5c5  // 3: Right
    .long image_base + 0x17d598  // 4: Center

// EspBuilderBase::DrawIcon at 0x17d900, dispatch at 0x17d922.
.balign 4
icon_position_targets:  // 0x17dd58
    .long image_base + 0x17d929  // 0: Top
    .long image_base + 0x17d99c  // 1: Bottom
    .long image_base + 0x17da1f  // 2: Left
    .long image_base + 0x17da02  // 3: Right
    .long image_base + 0x17da4d  // 4: Center

// EspBuilderBase::DrawText at 0x17dd70, dispatch at 0x17dd86.
.balign 4
text_position_targets:  // 0x17e0a8
    .long image_base + 0x17dd8d  // 0: Top
    .long image_base + 0x17ddef  // 1: Bottom
    .long image_base + 0x17de84  // 2: Left
    .long image_base + 0x17de50  // 3: Right
    .long image_base + 0x17deb8  // 4: Center
