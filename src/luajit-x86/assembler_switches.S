// LuaJIT x86 instruction selection, register assignment and instruction lengths. All addresses are preferred-image RVAs.
.section .ljasm,"dr"
.set image_base, 0x10000000

.macro case_target table, selector, rva
    .set \selector, (. - \table) / 4
    .long image_base + \rva
.endm

// asm_fuseahuref at 0x145b90, dispatch at 0x145bbd by IR opcode.
.balign 4
fuse_reference_targets:  // 0x145c8c
    .long image_base + 0x145bc4  // 56: IR_AREF
    .long image_base + 0x145be2  // 57: IR_HREFK
    .long image_base + 0x145c5a  // 58: IR_HREF
    .long image_base + 0x145c5a  // 59: IR_NEWREF
    .long image_base + 0x145c5a  // 60: IR_UREFO
    .long image_base + 0x145c1b  // 61: IR_UREFC
    .long image_base + 0x145c5a  // 62: IR_FREF
    .long image_base + 0x145c45  // 63: IR_TMPREF

// asm_fxload at 0x1463f0, dispatch at 0x146453 by IR type.
.balign 4
field_load_targets:  // 0x1464f4
    .long image_base + 0x1464c8  // 13: IRT_FLOAT
    .long image_base + 0x1464b2  // 14: IRT_NUM
    .long image_base + 0x14645a  // 15: IRT_I8
    .long image_base + 0x146470  // 16: IRT_U8
    .long image_base + 0x146486  // 17: IRT_I16
    .long image_base + 0x14649c  // 18: IRT_U16

// asm_fxstore at 0x146510, dispatch at 0x14662d by IR type.
.balign 4
field_store_targets:  // 0x1466f8
    .long image_base + 0x146649  // 13: IRT_FLOAT
    .long image_base + 0x146642  // 14: IRT_NUM
    .long image_base + 0x146634  // 15: IRT_I8
    .long image_base + 0x146634  // 16: IRT_U8
    .long image_base + 0x14663b  // 17: IRT_I16
    .long image_base + 0x14663b  // 18: IRT_U16

// asm_hiop at 0x1474e0, dispatch at 0x1475ae by IR opcode.
.balign 4
high_word_targets:  // 0x147670
    case_target high_word_targets, high_word_add, 0x1475b5
    case_target high_word_targets, high_word_sub, 0x1475dd
    case_target high_word_targets, high_word_neg, 0x147605
    case_target high_word_targets, high_word_calln, 0x14765a
    case_target high_word_targets, high_word_default, 0x14766d
high_word_indices:  // 0x147684
    .byte high_word_add                       // IR_ADD
    .byte high_word_sub                       // IR_SUB
    .fill 4, 1, high_word_default             // IR_MUL through IR_POW
    .byte high_word_neg                       // IR_NEG
    .fill 47, 1, high_word_default            // IR_ABS through IR_STRTO
    .byte high_word_calln                     // IR_CALLN
    .byte high_word_default                   // IR_CALLA
    .fill 3, 1, high_word_calln               // IR_CALLL through IR_CALLXS

// asm_ir at 0x148280, dispatch at 0x1482ac by IR opcode.
.balign 4
emit_ir_targets:  // 0x1494f8
    case_target emit_ir_targets, emit_ir_lt, 0x1485e5
    case_target emit_ir_targets, emit_ir_eq, 0x1485fa
    case_target emit_ir_targets, emit_ir_retf, 0x148643
    case_target emit_ir_targets, emit_ir_nop, 0x1483d3
    case_target emit_ir_targets, emit_ir_gcstep, 0x14852f
    case_target emit_ir_targets, emit_ir_hiop, 0x14851a
    case_target emit_ir_targets, emit_ir_loop, 0x1482b3
    case_target emit_ir_targets, emit_ir_use, 0x1483de
    case_target emit_ir_targets, emit_ir_phi, 0x14840f
    case_target emit_ir_targets, emit_ir_prof, 0x148544
    case_target emit_ir_targets, emit_ir_bnot, 0x148658
    case_target emit_ir_targets, emit_ir_bswap, 0x14866f
    case_target emit_ir_targets, emit_ir_band, 0x1486b6
    case_target emit_ir_targets, emit_ir_bor, 0x1486cd
    case_target emit_ir_targets, emit_ir_bxor, 0x1486e4
    case_target emit_ir_targets, emit_ir_bshl, 0x1486fb
    case_target emit_ir_targets, emit_ir_bshr, 0x148717
    case_target emit_ir_targets, emit_ir_bsar, 0x148733
    case_target emit_ir_targets, emit_ir_brol, 0x14874f
    case_target emit_ir_targets, emit_ir_bror, 0x148768
    case_target emit_ir_targets, emit_ir_add, 0x148781
    case_target emit_ir_targets, emit_ir_sub, 0x1487ed
    case_target emit_ir_targets, emit_ir_mul, 0x148827
    case_target emit_ir_targets, emit_ir_div, 0x148905
    case_target emit_ir_targets, emit_ir_mod, 0x148861
    case_target emit_ir_targets, emit_ir_pow, 0x14891f
    case_target emit_ir_targets, emit_ir_neg, 0x14889d
    case_target emit_ir_targets, emit_ir_abs, 0x14895b
    case_target emit_ir_targets, emit_ir_ldexp, 0x148975
    case_target emit_ir_targets, emit_ir_min, 0x148a49
    case_target emit_ir_targets, emit_ir_max, 0x148a83
    case_target emit_ir_targets, emit_ir_fpmath, 0x148a1f
    case_target emit_ir_targets, emit_ir_addov, 0x148abd
    case_target emit_ir_targets, emit_ir_subov, 0x148810
    case_target emit_ir_targets, emit_ir_mulov, 0x14884a
    case_target emit_ir_targets, emit_ir_aref, 0x148ad4
    case_target emit_ir_targets, emit_ir_hrefk, 0x148b6c
    case_target emit_ir_targets, emit_ir_href, 0x148b55
    case_target emit_ir_targets, emit_ir_newref, 0x148b81
    case_target emit_ir_targets, emit_ir_urefo, 0x148c06
    case_target emit_ir_targets, emit_ir_fref, 0x148c1b
    case_target emit_ir_targets, emit_ir_tmpref, 0x148c51
    case_target emit_ir_targets, emit_ir_strref, 0x148c7e
    case_target emit_ir_targets, emit_ir_lref, 0x148d02
    case_target emit_ir_targets, emit_ir_aload, 0x148d2a
    case_target emit_ir_targets, emit_ir_fload, 0x148e08
    case_target emit_ir_targets, emit_ir_sload, 0x148e1d
    case_target emit_ir_targets, emit_ir_alen, 0x148e32
    case_target emit_ir_targets, emit_ir_astore, 0x148e82
    case_target emit_ir_targets, emit_ir_fstore, 0x148e97
    case_target emit_ir_targets, emit_ir_snew, 0x148eac
    case_target emit_ir_targets, emit_ir_tnew, 0x148efc
    case_target emit_ir_targets, emit_ir_tdup, 0x148f7c
    case_target emit_ir_targets, emit_ir_cnew, 0x148fc4
    case_target emit_ir_targets, emit_ir_bufhdr, 0x148fd9
    case_target emit_ir_targets, emit_ir_bufput, 0x148fee
    case_target emit_ir_targets, emit_ir_bufstr, 0x149132
    case_target emit_ir_targets, emit_ir_tbar, 0x14916c
    case_target emit_ir_targets, emit_ir_obar, 0x149181
    case_target emit_ir_targets, emit_ir_conv, 0x149196
    case_target emit_ir_targets, emit_ir_tobit, 0x148a34
    case_target emit_ir_targets, emit_ir_tostr, 0x1491ab
    case_target emit_ir_targets, emit_ir_strto, 0x149255
    case_target emit_ir_targets, emit_ir_calln, 0x149381
    case_target emit_ir_targets, emit_ir_calla, 0x14937b
    case_target emit_ir_targets, emit_ir_callxs, 0x1493bb
    case_target emit_ir_targets, emit_ir_default, 0x1494c9
emit_ir_indices:  // 0x149604
    .fill 8, 1, emit_ir_lt                    // IR_LT through IR_UGT
    .fill 2, 1, emit_ir_eq                    // IR_EQ through IR_NE
    .byte emit_ir_lt                          // IR_ABC
    .byte emit_ir_retf                        // IR_RETF
    .byte emit_ir_nop                         // IR_NOP
    .fill 2, 1, emit_ir_default               // IR_BASE through IR_PVAL
    .byte emit_ir_gcstep                      // IR_GCSTEP
    .byte emit_ir_hiop                        // IR_HIOP
    .byte emit_ir_loop                        // IR_LOOP
    .byte emit_ir_use                         // IR_USE
    .byte emit_ir_phi                         // IR_PHI
    .byte emit_ir_default                     // IR_RENAME
    .byte emit_ir_prof                        // IR_PROF
    .fill 9, 1, emit_ir_default               // IR_KPRI through IR_KSLOT
    .byte emit_ir_bnot                        // IR_BNOT
    .byte emit_ir_bswap                       // IR_BSWAP
    .byte emit_ir_band                        // IR_BAND
    .byte emit_ir_bor                         // IR_BOR
    .byte emit_ir_bxor                        // IR_BXOR
    .byte emit_ir_bshl                        // IR_BSHL
    .byte emit_ir_bshr                        // IR_BSHR
    .byte emit_ir_bsar                        // IR_BSAR
    .byte emit_ir_brol                        // IR_BROL
    .byte emit_ir_bror                        // IR_BROR
    .byte emit_ir_add                         // IR_ADD
    .byte emit_ir_sub                         // IR_SUB
    .byte emit_ir_mul                         // IR_MUL
    .byte emit_ir_div                         // IR_DIV
    .byte emit_ir_mod                         // IR_MOD
    .byte emit_ir_pow                         // IR_POW
    .byte emit_ir_neg                         // IR_NEG
    .byte emit_ir_abs                         // IR_ABS
    .byte emit_ir_ldexp                       // IR_LDEXP
    .byte emit_ir_min                         // IR_MIN
    .byte emit_ir_max                         // IR_MAX
    .byte emit_ir_fpmath                      // IR_FPMATH
    .byte emit_ir_addov                       // IR_ADDOV
    .byte emit_ir_subov                       // IR_SUBOV
    .byte emit_ir_mulov                       // IR_MULOV
    .byte emit_ir_aref                        // IR_AREF
    .byte emit_ir_hrefk                       // IR_HREFK
    .byte emit_ir_href                        // IR_HREF
    .byte emit_ir_newref                      // IR_NEWREF
    .fill 2, 1, emit_ir_urefo                 // IR_UREFO through IR_UREFC
    .byte emit_ir_fref                        // IR_FREF
    .byte emit_ir_tmpref                      // IR_TMPREF
    .byte emit_ir_strref                      // IR_STRREF
    .byte emit_ir_lref                        // IR_LREF
    .fill 3, 1, emit_ir_aload                 // IR_ALOAD through IR_ULOAD
    .fill 2, 1, emit_ir_fload                 // IR_FLOAD through IR_XLOAD
    .byte emit_ir_sload                       // IR_SLOAD
    .byte emit_ir_aload                       // IR_VLOAD
    .byte emit_ir_alen                        // IR_ALEN
    .fill 3, 1, emit_ir_astore                // IR_ASTORE through IR_USTORE
    .fill 2, 1, emit_ir_fstore                // IR_FSTORE through IR_XSTORE
    .fill 2, 1, emit_ir_snew                  // IR_SNEW through IR_XSNEW
    .byte emit_ir_tnew                        // IR_TNEW
    .byte emit_ir_tdup                        // IR_TDUP
    .fill 2, 1, emit_ir_cnew                  // IR_CNEW through IR_CNEWI
    .byte emit_ir_bufhdr                      // IR_BUFHDR
    .byte emit_ir_bufput                      // IR_BUFPUT
    .byte emit_ir_bufstr                      // IR_BUFSTR
    .byte emit_ir_tbar                        // IR_TBAR
    .byte emit_ir_obar                        // IR_OBAR
    .byte emit_ir_nop                         // IR_XBAR
    .byte emit_ir_conv                        // IR_CONV
    .byte emit_ir_tobit                       // IR_TOBIT
    .byte emit_ir_tostr                       // IR_TOSTR
    .byte emit_ir_strto                       // IR_STRTO
    .byte emit_ir_calln                       // IR_CALLN
    .byte emit_ir_calla                       // IR_CALLA
    .fill 2, 1, emit_ir_calln                 // IR_CALLL through IR_CALLS
    .byte emit_ir_callxs                      // IR_CALLXS
    .byte emit_ir_nop                         // IR_CARG

// asm_setup_regsp at 0x14a300, dispatch at 0x14a4d6 by IR opcode.
.balign 4
setup_regsp_targets:  // 0x14a810
    case_target setup_regsp_targets, setup_regsp_hiop, 0x14a614
    case_target setup_regsp_targets, setup_regsp_loop, 0x14a4dd
    case_target setup_regsp_targets, setup_regsp_bshl, 0x14a75b
    case_target setup_regsp_targets, setup_regsp_brol, 0x14a765
    case_target setup_regsp_targets, setup_regsp_div, 0x14a6ea
    case_target setup_regsp_targets, setup_regsp_pow, 0x14a69f
    case_target setup_regsp_targets, setup_regsp_fpmath, 0x14a711
    case_target setup_regsp_targets, setup_regsp_newref, 0x14a63f
    case_target setup_regsp_targets, setup_regsp_aload, 0x14a7e6
    case_target setup_regsp_targets, setup_regsp_tnew, 0x14a665
    case_target setup_regsp_targets, setup_regsp_cnew, 0x14a64e
    case_target setup_regsp_targets, setup_regsp_obar, 0x14a682
    case_target setup_regsp_targets, setup_regsp_conv, 0x14a798
    case_target setup_regsp_targets, setup_regsp_calln, 0x14a579
    case_target setup_regsp_targets, setup_regsp_calll, 0x14a566
    case_target setup_regsp_targets, setup_regsp_callxs, 0x14a4f4
    case_target setup_regsp_targets, setup_regsp_default, 0x14a7b8
setup_regsp_indices:  // 0x14a854
    .byte setup_regsp_hiop                    // IR_HIOP
    .byte setup_regsp_loop                    // IR_LOOP
    .fill 18, 1, setup_regsp_default          // IR_USE through IR_BXOR
    .fill 3, 1, setup_regsp_bshl              // IR_BSHL through IR_BSAR
    .fill 2, 1, setup_regsp_brol              // IR_BROL through IR_BROR
    .fill 3, 1, setup_regsp_default           // IR_ADD through IR_MUL
    .fill 2, 1, setup_regsp_div               // IR_DIV through IR_MOD
    .byte setup_regsp_pow                     // IR_POW
    .fill 5, 1, setup_regsp_default           // IR_NEG through IR_MAX
    .byte setup_regsp_fpmath                  // IR_FPMATH
    .fill 6, 1, setup_regsp_default           // IR_ADDOV through IR_HREF
    .byte setup_regsp_newref                  // IR_NEWREF
    .fill 6, 1, setup_regsp_default           // IR_UREFO through IR_LREF
    .fill 3, 1, setup_regsp_aload             // IR_ALOAD through IR_ULOAD
    .byte setup_regsp_default                 // IR_FLOAD
    .byte setup_regsp_aload                   // IR_XLOAD
    .byte setup_regsp_default                 // IR_SLOAD
    .byte setup_regsp_aload                   // IR_VLOAD
    .fill 6, 1, setup_regsp_default           // IR_ALEN through IR_XSTORE
    .fill 2, 1, setup_regsp_newref            // IR_SNEW through IR_XSNEW
    .fill 2, 1, setup_regsp_tnew              // IR_TNEW through IR_TDUP
    .byte setup_regsp_cnew                    // IR_CNEW
    .byte setup_regsp_tnew                    // IR_CNEWI
    .byte setup_regsp_default                 // IR_BUFHDR
    .byte setup_regsp_newref                  // IR_BUFPUT
    .byte setup_regsp_tnew                    // IR_BUFSTR
    .byte setup_regsp_default                 // IR_TBAR
    .byte setup_regsp_obar                    // IR_OBAR
    .byte setup_regsp_default                 // IR_XBAR
    .byte setup_regsp_conv                    // IR_CONV
    .byte setup_regsp_aload                   // IR_TOBIT
    .byte setup_regsp_tnew                    // IR_TOSTR
    .byte setup_regsp_obar                    // IR_STRTO
    .fill 2, 1, setup_regsp_calln             // IR_CALLN through IR_CALLA
    .byte setup_regsp_calll                   // IR_CALLL
    .byte setup_regsp_calln                   // IR_CALLS
    .byte setup_regsp_callxs                  // IR_CALLXS

// asm_setup_regsp at 0x14a300, dispatch at 0x14a624 by IR opcode.
.balign 4
setup_high_word_targets:  // 0x14a8a8
    .long image_base + 0x14a62b  // 95: IR_CALLN
    .long image_base + 0x14a7e6  // 96: IR_CALLA
    .long image_base + 0x14a62b  // 97: IR_CALLL
    .long image_base + 0x14a62b  // 98: IR_CALLS
    .long image_base + 0x14a62b  // 99: IR_CALLXS

// asm_tail_link at 0x14b7c0, dispatch at 0x14b94f by bytecode opcode.
.balign 4
link_multres_targets:  // 0x14ba40
    case_target link_multres_targets, link_multres_tsetm, 0x14b970
    case_target link_multres_targets, link_multres_callm, 0x14b956
    case_target link_multres_targets, link_multres_retm, 0x14b967
    case_target link_multres_targets, link_multres_default, 0x14b977
link_multres_indices:  // 0x14ba50
    .byte link_multres_tsetm                  // BC_TSETM
    .byte link_multres_default                // BC_TSETR
    .byte link_multres_callm                  // BC_CALLM
    .byte link_multres_default                // BC_CALL
    .byte link_multres_callm                  // BC_CALLMT
    .fill 5, 1, link_multres_default          // BC_CALLT through BC_ISNEXT
    .byte link_multres_retm                   // BC_RETM

// asm_x86_inslen at 0x14c220, dispatch at 0x14c24a by instruction length action.
.balign 4
decode_instruction_targets:  // 0x14c32c
    .long image_base + 0x14c2a2  // 0: base length with prefixes
    .long image_base + 0x14c251  // 1: accumulate prefix
    .long image_base + 0x14c257  // 2: two-byte opcode
    .long image_base + 0x14c2ad  // 3: advance to ModR/M
    .long image_base + 0x14c2b0  // 4: operand-size adjusted length
    .long image_base + 0x14c2b5  // 5: fixed length
    .long image_base + 0x14c2be  // 6: group 3
    .long image_base + 0x14c265  // 7: VEX or legacy LES/LDS
    .long image_base + 0x14c2dc  // 8: operand-size adjusted ModR/M
    .long image_base + 0x14c2e1  // 9: ModR/M

// asm_x86_inslen at 0x14c220, dispatch at 0x14c2ef by ModR/M mode.
.balign 4
decode_modrm_targets:  // 0x14c354
    .long image_base + 0x14c2f6  // 0: memory, no displacement or disp32
    .long image_base + 0x14c306  // 1: memory, disp8
    .long image_base + 0x14c309  // 2: memory, disp32
    .long image_base + 0x14c326  // 3: register
