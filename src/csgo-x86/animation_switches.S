// Player animations, displayed hit-group names and recoil crosshair eligibility.
// Fixed targets use the original PE image base.
.section .animtbl,"dr"
.set image_base, 0x10000000

// ReplicatedAnimState::DoAnimationEvent at 0x3fea0, dispatch at 0x3fef5.
.balign 4
animation_event_targets:  // 0x40244
    .long image_base + 0x3ff9b  // 0: primary action or plant
    .long image_base + 0x3fff8  // 1: weapon activity 962
    .long image_base + 0x40016  // 2: weapon activity 963
    .long image_base + 0x40016  // 3: weapon activity 963
    .long image_base + 0x40034  // 4: alternate action, weapon-type dependent
    .long image_base + 0x40073  // 5: weapon activity 965
    .long image_base + 0x40091  // 6: weapon activity 971
    .long image_base + 0x3ff9b  // 7: primary action
    .long image_base + 0x4021e  // 8: jump
    .long image_base + 0x400eb  // 9: reload, weapon-type dependent
    .long image_base + 0x4013a  // 10: start reload
    .long image_base + 0x40158  // 11: loop reload
    .long image_base + 0x40176  // 12: end reload
    .long image_base + 0x401b2  // 13: clear planting flag
    .long image_base + 0x401c1  // 14: deploy
    .long image_base + 0x400af  // 15: weapon activity 975
    .long image_base + 0x400cd  // 16: weapon activity 974
    .long image_base + 0x3fefc  // 17: underhand throw
    .long image_base + 0x40194  // 18: weapon activity 973

// ReplicatedAnimState::SetUpFlinch at 0x41fb0, dispatch at 0x42099.
.balign 4
injury_direction_targets:  // 0x42278
    .long image_base + 0x420a0  // 0: front
    .long image_base + 0x420a0  // 1: front
    .long image_base + 0x420ae  // 2: back
    .long image_base + 0x420bc  // 3: left
    .long image_base + 0x420cc  // 4: right

// ReplicatedAnimState::SetUpFlinch at 0x41fb0, dispatch at 0x420ea.
.balign 4
injury_group_targets:  // 0x4228c
    .long image_base + 0x4212d  // 0: gut
    .long image_base + 0x420f1  // 1: head
    .long image_base + 0x420f8  // 2: chest
    .long image_base + 0x4212d  // 3: gut
    .long image_base + 0x420ff  // 4: left arm
    .long image_base + 0x42116  // 5: right arm
    .long image_base + 0x42134  // 6: left leg
    .long image_base + 0x4213f  // 7: right leg

// MsgLogHitbox at 0x50310, dispatch at 0x50341.
.balign 4
hit_group_name_targets:  // 0x505bc
    .long image_base + 0x504a4  // 0: generic
    .long image_base + 0x50348  // 1: head
    .long image_base + 0x503f6  // 2: chest
    .long image_base + 0x5040b  // 3: stomach
    .long image_base + 0x50420  // 4: left arm
    .long image_base + 0x50435  // 5: right arm
    .long image_base + 0x50462  // 6: left leg
    .long image_base + 0x50477  // 7: right leg
    .long image_base + 0x503e9  // 8: neck

// Crosshair::DrawRecoilCrosshair at 0x5aaa0, dispatch at 0x5ab57.
.balign 4
crosshair_weapon_targets:  // 0x5afa0
    .long image_base + 0x5ab5e  // draw crosshair for accepted types
crosshair_weapon_indices:  // 0x5afa4
    .fill 6, 1, 0  // weapon types 1 through 6 all take the drawing branch
