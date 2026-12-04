// SDK values, game damage, wire format and Lua material argument dispatch.
// Fixed targets use the original PE image base.
.section .valtabl,"dr"
.set image_base, 0x10000000

// ClsMaterial::SetShaderParam at 0x90690, dispatch at 0x9071c.
.balign 4
shader_param_targets:  // 0x9087c
    .long image_base + 0x90723  // 1: LUA_TBOOLEAN, setInt
    .long image_base + 0x90871  // 2: LUA_TLIGHTUSERDATA, return
    .long image_base + 0x90741  // 3: LUA_TNUMBER, setFloat
    .long image_base + 0x9076b  // 4: LUA_TSTRING, setString
    .long image_base + 0x9078c  // 5: LUA_TTABLE, setVector

// CSPlayer::TraceDamage at 0x9e4e0, dispatches at 0x9e56a and 0x9e67f.
.balign 4
hitgroup_scale_targets:  // 0x9e6cc
    .long image_base + 0x9e571  // 1: head
    .long image_base + 0x9e589  // 2: chest
    .long image_base + 0x9e59d  // 3: stomach
    .long image_base + 0x9e589  // 4: left arm
    .long image_base + 0x9e589  // 5: right arm
    .long image_base + 0x9e5b9  // 6: left leg
    .long image_base + 0x9e5b9  // 7: right leg
armor_group_targets:  // 0x9e6e8
    .long image_base + 0x9e691  // 0: apply armor calculation
    .long image_base + 0x9e686  // 1: test for helmet
    .long image_base + 0x9e6c1  // 2: return unarmored damage
armor_group_indices:  // 0x9e6f4
    .byte 0, 1, 0, 0, 0, 0, 2, 2, 0  // Hit groups 0 through 8.

// WeaponCSBase::IsHitscan at 0x9faa0, dispatch at 0x9fac6.
.balign 4
hitscan_type_targets:  // 0x9fae0
    .long image_base + 0x9facd  // 0: return true
    .long image_base + 0x9fad1  // 1: check item definition 31
hitscan_type_indices:  // 0x9fae8
    .fill 6, 1, 0               // Weapon types 1 through 6.
    .byte 1, 0                  // Weapon types 7 and 8.

// Variant::Variant at 0xa1600, dispatch at 0xa1622.
.balign 4
variant_copy_targets:  // 0xa1678
    .long image_base + 0xa1668  // 0: Int, copy one word
    .long image_base + 0xa1668  // 1: Float, copy one word
    .long image_base + 0xa1629  // 2: Vector, copy three words
    .long image_base + 0xa1642  // 3: VectorXY, copy two words
    .long image_base + 0xa1668  // 4: String, copy one word
    .long image_base + 0xa1668  // 5: Array, copy one word
    .long image_base + 0xa1668  // 6: DataTable, copy one word
    .long image_base + 0xa1655  // 7: Int64, copy two words

// Variant::operator!= at 0xa16b0, dispatch at 0xa16ca.
.balign 4
variant_compare_targets:  // 0xa175c
    .long image_base + 0xa174b  // 0: Int
    .long image_base + 0xa16d1  // 1: Float
    .long image_base + 0xa16e3  // 2: Vector
    .long image_base + 0xa1713  // 3: VectorXY
    .long image_base + 0xa174b  // 4: String
    .long image_base + 0xa174b  // 5: Array
    .long image_base + 0xa174b  // 6: DataTable
    .long image_base + 0xa1734  // 7: Int64

// ProtobufReader::Read at 0xa5010, dispatch at 0xa506c.
.balign 4
protobuf_wire_targets:  // 0xa51dc
    .long image_base + 0xa5073  // 0: varint
    .long image_base + 0xa50d8  // 1: fixed64
    .long image_base + 0xa50f6  // 2: length-delimited
    .long image_base + 0xa514c  // 3: start group, fail
    .long image_base + 0xa514c  // 4: end group, fail
    .long image_base + 0xa50bd  // 5: fixed32
