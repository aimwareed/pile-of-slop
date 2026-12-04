// LuaJIT arithmetic, folding, splitting and allocation sinking. All addresses are preferred-image RVAs.
.section .ljopt,"dr"
.set image_base, 0x10000000

.macro case_target table, selector, rva
    .set \selector, (. - \table) / 4
    .long image_base + \rva
.endm

// lj_vm_foldarith at 0x1385e0, dispatch at 0x1385f0 by arithmetic operation.
.balign 4
fold_arithmetic_targets:  // 0x1386f8
    .long image_base + 0x1385f7  // 0: IR_ADD - IR_ADD
    .long image_base + 0x138603  // 1: IR_SUB - IR_ADD
    .long image_base + 0x13860f  // 2: IR_MUL - IR_ADD
    .long image_base + 0x13861b  // 3: IR_DIV - IR_ADD
    .long image_base + 0x138627  // 4: IR_MOD - IR_ADD
    .long image_base + 0x13864f  // 5: IR_POW - IR_ADD
    .long image_base + 0x13866c  // 6: IR_NEG - IR_ADD
    .long image_base + 0x138685  // 7: IR_ABS - IR_ADD
    .long image_base + 0x13869e  // 8: IR_LDEXP - IR_ADD
    .long image_base + 0x1386bf  // 9: IR_MIN - IR_ADD
    .long image_base + 0x1386d7  // 10: IR_MAX - IR_ADD

// lj_vm_foldfpm at 0x138730, dispatch at 0x138740 by floating-point operation.
.balign 4
fold_math_targets:  // 0x1387e8
    .long image_base + 0x138747  // 0: IRFPM_FLOOR
    .long image_base + 0x138761  // 1: IRFPM_CEIL
    .long image_base + 0x13877b  // 2: IRFPM_TRUNC
    .long image_base + 0x138795  // 3: IRFPM_SQRT
    .long image_base + 0x1387ab  // 4: IRFPM_LOG
    .long image_base + 0x1387c2  // 5: IRFPM_LOG2

// split_ir at 0x13b140, dispatch at 0x13b451 by IR opcode.
.balign 4
split_targets:  // 0x13bc64
    case_target split_targets, split_hiop, 0x13b8a8
    case_target split_targets, split_phi, 0x13b820
    case_target split_targets, split_bnot, 0x13b536
    case_target split_targets, split_bswap, 0x13b570
    case_target split_targets, split_band, 0x13b5b4
    case_target split_targets, split_bshl, 0x13b5ca
    case_target split_targets, split_add, 0x13b458
    case_target split_targets, split_mul, 0x13b4e5
    case_target split_targets, split_div, 0x13b500
    case_target split_targets, split_mod, 0x13b512
    case_target split_targets, split_pow, 0x13b524
    case_target split_targets, split_neg, 0x13b498
    case_target split_targets, split_fload, 0x13b5e4
    case_target split_targets, split_xload, 0x13b61d
    case_target split_targets, split_xstore, 0x13b71f
    case_target split_targets, split_conv, 0x13b771
    case_target split_targets, split_callxs, 0x13b9c1
    case_target split_targets, split_default, 0x13b8bb
split_indices:  // 0x13bcac
    .byte split_hiop                          // IR_HIOP
    .fill 2, 1, split_default                 // IR_LOOP through IR_USE
    .byte split_phi                           // IR_PHI
    .fill 11, 1, split_default                // IR_RENAME through IR_KSLOT
    .byte split_bnot                          // IR_BNOT
    .byte split_bswap                         // IR_BSWAP
    .fill 3, 1, split_band                    // IR_BAND through IR_BXOR
    .fill 5, 1, split_bshl                    // IR_BSHL through IR_BROR
    .fill 2, 1, split_add                     // IR_ADD through IR_SUB
    .byte split_mul                           // IR_MUL
    .byte split_div                           // IR_DIV
    .byte split_mod                           // IR_MOD
    .byte split_pow                           // IR_POW
    .byte split_neg                           // IR_NEG
    .fill 21, 1, split_default                // IR_ABS through IR_ULOAD
    .byte split_fload                         // IR_FLOAD
    .byte split_xload                         // IR_XLOAD
    .fill 7, 1, split_default                 // IR_SLOAD through IR_FSTORE
    .byte split_xstore                        // IR_XSTORE
    .fill 12, 1, split_default                // IR_SNEW through IR_XBAR
    .byte split_conv                          // IR_CONV
    .fill 7, 1, split_default                 // IR_TOBIT through IR_CALLS
    .byte split_callxs                        // IR_CALLXS

// sink_mark_ins at 0x13bf20, dispatch at 0x13bf5a by IR opcode.
.balign 4
sink_mark_targets:  // 0x13c0a8
    case_target sink_mark_targets, sink_mark_base, 0x13c0a3
    case_target sink_mark_targets, sink_mark_phi, 0x13c02d
    case_target sink_mark_targets, sink_mark_aload, 0x13bf61
    case_target sink_mark_targets, sink_mark_fload, 0x13bf72
    case_target sink_mark_targets, sink_mark_astore, 0x13bf93
    case_target sink_mark_targets, sink_mark_ustore, 0x13c019
    case_target sink_mark_targets, sink_mark_cnewi, 0x13bfdc
    case_target sink_mark_targets, sink_mark_default, 0x13c070
sink_mark_indices:  // 0x13c0c8
    .byte sink_mark_base                      // IR_BASE
    .fill 5, 1, sink_mark_default             // IR_PVAL through IR_USE
    .byte sink_mark_phi                       // IR_PHI
    .fill 46, 1, sink_mark_default            // IR_RENAME through IR_LREF
    .fill 2, 1, sink_mark_aload               // IR_ALOAD through IR_HLOAD
    .byte sink_mark_default                   // IR_ULOAD
    .byte sink_mark_fload                     // IR_FLOAD
    .byte sink_mark_aload                     // IR_XLOAD
    .fill 2, 1, sink_mark_default             // IR_SLOAD through IR_VLOAD
    .byte sink_mark_aload                     // IR_ALEN
    .fill 2, 1, sink_mark_astore              // IR_ASTORE through IR_HSTORE
    .byte sink_mark_ustore                    // IR_USTORE
    .fill 2, 1, sink_mark_astore              // IR_FSTORE through IR_XSTORE
    .fill 5, 1, sink_mark_default             // IR_SNEW through IR_CNEW
    .byte sink_mark_cnewi                     // IR_CNEWI
    .fill 3, 1, sink_mark_default             // IR_BUFHDR through IR_BUFSTR
    .byte sink_mark_aload                     // IR_TBAR
    .fill 9, 1, sink_mark_default             // IR_OBAR through IR_CALLL
    .fill 2, 1, sink_mark_aload               // IR_CALLS through IR_CALLXS

// sink_sweep_ins at 0x13c1a0, dispatch at 0x13c1e7 by IR opcode.
.balign 4
sink_sweep_targets:  // 0x13c304
    case_target sink_sweep_targets, sink_sweep_phi, 0x13c27a
    case_target sink_sweep_targets, sink_sweep_newref, 0x13c232
    case_target sink_sweep_targets, sink_sweep_astore, 0x13c1ee
    case_target sink_sweep_targets, sink_sweep_tnew, 0x13c25d
    case_target sink_sweep_targets, sink_sweep_default, 0x13c2a9
sink_sweep_indices:  // 0x13c318
    .byte sink_sweep_phi                      // IR_PHI
    .fill 39, 1, sink_sweep_default           // IR_RENAME through IR_HREF
    .byte sink_sweep_newref                   // IR_NEWREF
    .fill 14, 1, sink_sweep_default           // IR_UREFO through IR_ALEN
    .fill 2, 1, sink_sweep_astore             // IR_ASTORE through IR_HSTORE
    .byte sink_sweep_default                  // IR_USTORE
    .fill 2, 1, sink_sweep_astore             // IR_FSTORE through IR_XSTORE
    .fill 2, 1, sink_sweep_default            // IR_SNEW through IR_XSNEW
    .fill 4, 1, sink_sweep_tnew               // IR_TNEW through IR_CNEWI

// lj_ir_kvalue at 0x14f650, dispatch at 0x14f665 by IR opcode.
.balign 4
ir_constant_targets:  // 0x14f718
    .long image_base + 0x14f66c  // 22: IR_KPRI
    .long image_base + 0x14f67e  // 23: IR_KINT
    .long image_base + 0x14f690  // 24: IR_KGC
    .long image_base + 0x14f6a6  // 25: IR_KPTR
    .long image_base + 0x14f6a6  // 26: IR_KKPTR
    .long image_base + 0x14f6c6  // 27: IR_KNULL
    .long image_base + 0x14f6d3  // 28: IR_KNUM
    .long image_base + 0x14f6e2  // 29: IR_KINT64

// lj_ir_numcmp at 0x14f740, dispatch at 0x14f74d by IR opcode.
.balign 4
compare_numbers_targets:  // 0x14f7dc
    .long image_base + 0x14f78e  // 0: IR_LT
    .long image_base + 0x14f7a0  // 1: IR_GE
    .long image_base + 0x14f7b2  // 2: IR_LE
    .long image_base + 0x14f7c4  // 3: IR_GT
    .long image_base + 0x14f78e  // 4: IR_ULT
    .long image_base + 0x14f7a0  // 5: IR_UGE
    .long image_base + 0x14f7b2  // 6: IR_ULE
    .long image_base + 0x14f7c4  // 7: IR_UGT
    .long image_base + 0x14f754  // 8: IR_EQ
    .long image_base + 0x14f771  // 9: IR_NE

// lj_ir_strcmp at 0x14f850, dispatch at 0x14f868 by IR opcode.
.balign 4
compare_strings_targets:  // 0x14f894
    .long image_base + 0x14f86f  // 0: IR_LT
    .long image_base + 0x14f877  // 1: IR_GE
    .long image_base + 0x14f87f  // 2: IR_LE
    .long image_base + 0x14f887  // 3: IR_GT

// fold_bufput_kfold_fmt at 0x14fbb0, dispatch at 0x14fc01 by IR call ID.
.balign 4
fold_formatted_buffer_targets:  // 0x14fc94
    .long image_base + 0x14fc08  // 10: IRCALL_lj_strfmt_putfxint
    .long image_base + 0x14fc37  // 11: IRCALL_lj_strfmt_putfnum_int
    .long image_base + 0x14fc37  // 12: IRCALL_lj_strfmt_putfnum_uint
    .long image_base + 0x14fc37  // 13: IRCALL_lj_strfmt_putfnum
    .long image_base + 0x14fc19  // 14: IRCALL_lj_strfmt_putfstr
    .long image_base + 0x14fc28  // 15: IRCALL_lj_strfmt_putfchar

// fold_kfold_int64comp at 0x150c60, dispatch at 0x150c87 by IR opcode.
.balign 4
compare_int64_targets:  // 0x150d24
    .long image_base + 0x150c8e  // 0: IR_LT
    .long image_base + 0x150ca4  // 1: IR_GE
    .long image_base + 0x150cb6  // 2: IR_LE
    .long image_base + 0x150cc8  // 3: IR_GT
    .long image_base + 0x150cda  // 4: IR_ULT
    .long image_base + 0x150cec  // 5: IR_UGE
    .long image_base + 0x150cfe  // 6: IR_ULE
    .long image_base + 0x150d10  // 7: IR_UGT

// fold_kfold_intcomp at 0x150de0, dispatch at 0x150df6 by IR opcode.
.balign 4
compare_int_targets:  // 0x150e5c
    .long image_base + 0x150dfd  // 0: IR_LT
    .long image_base + 0x150e09  // 1: IR_GE
    .long image_base + 0x150e15  // 2: IR_LE
    .long image_base + 0x150e21  // 3: IR_GT
    .long image_base + 0x150e2d  // 4: IR_ULT
    .long image_base + 0x150e38  // 5: IR_UGE
    .long image_base + 0x150e41  // 6: IR_ULE
    .long image_base + 0x150e4a  // 7: IR_UGT
    .long image_base + 0x150e55  // 8: IR_EQ
    .long image_base + 0x150e55  // 9: IR_NE
    .long image_base + 0x150e4a  // 10: IR_ABC

// kfold_int64arith at 0x152900, dispatch at 0x152911 by IR opcode.
.balign 4
int64_operation_targets:  // 0x152a24
    .long image_base + 0x152953  // 33: IR_BAND
    .long image_base + 0x152965  // 34: IR_BOR
    .long image_base + 0x152977  // 35: IR_BXOR
    .long image_base + 0x152989  // 36: IR_BSHL
    .long image_base + 0x1529ae  // 37: IR_BSHR
    .long image_base + 0x1529be  // 38: IR_BSAR
    .long image_base + 0x1529e3  // 39: IR_BROL
    .long image_base + 0x152a02  // 40: IR_BROR
    .long image_base + 0x152918  // 41: IR_ADD
    .long image_base + 0x15292a  // 42: IR_SUB
    .long image_base + 0x15293c  // 43: IR_MUL

// kfold_intop at 0x152a50, dispatch at 0x152a61 by IR opcode.
.balign 4
int_operation_targets:  // 0x152b6c
    .long image_base + 0x152aa8  // 33: IR_BAND
    .long image_base + 0x152ab4  // 34: IR_BOR
    .long image_base + 0x152ac0  // 35: IR_BXOR
    .long image_base + 0x152acc  // 36: IR_BSHL
    .long image_base + 0x152add  // 37: IR_BSHR
    .long image_base + 0x152aee  // 38: IR_BSAR
    .long image_base + 0x152aff  // 39: IR_BROL
    .long image_base + 0x152b1f  // 40: IR_BROR
    .long image_base + 0x152a68  // 41: IR_ADD
    .long image_base + 0x152a74  // 42: IR_SUB
    .long image_base + 0x152a80  // 43: IR_MUL
    .long image_base + 0x152b61  // 44: IR_DIV
    .long image_base + 0x152a8d  // 45: IR_MOD
    .long image_base + 0x152b61  // 46: IR_POW
    .long image_base + 0x152a9e  // 47: IR_NEG
    .long image_base + 0x152b61  // 48: IR_ABS
    .long image_base + 0x152b61  // 49: IR_LDEXP
    .long image_base + 0x152b3f  // 50: IR_MIN
    .long image_base + 0x152b50  // 51: IR_MAX

// kfold_xload at 0x152bc0, dispatch at 0x152bd7 by IR type.
.balign 4
fold_load_targets:  // 0x152c5c
    .long image_base + 0x152bde  // 14: IRT_NUM
    .long image_base + 0x152bf4  // 15: IRT_I8
    .long image_base + 0x152c04  // 16: IRT_U8
    .long image_base + 0x152c14  // 17: IRT_I16
    .long image_base + 0x152c24  // 18: IRT_U16
    .long image_base + 0x152c34  // 19: IRT_INT
    .long image_base + 0x152c34  // 20: IRT_U32
    .long image_base + 0x152c43  // 21: IRT_I64
    .long image_base + 0x152c43  // 22: IRT_U64
