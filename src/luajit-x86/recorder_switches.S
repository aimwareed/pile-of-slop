// LuaJIT snapshot, trace recording and serialization. All addresses are preferred-image RVAs.
.section .ljrec,"dr"
.set image_base, 0x10000000

.macro case_target table, selector, rva
    .set \selector, (. - \table) / 4
    .long image_base + \rva
.endm

// lj_snap_restore at 0x13d260, dispatch at 0x13d4b4 by bytecode opcode.
.balign 4
restore_multres_targets:  // 0x13d500
    case_target restore_multres_targets, restore_multres_tsetm, 0x13d4df
    case_target restore_multres_targets, restore_multres_default, 0x13d4bb
restore_multres_indices:  // 0x13d508
    .byte restore_multres_tsetm               // BC_TSETM
    .byte restore_multres_default             // BC_TSETR
    .byte restore_multres_tsetm               // BC_CALLM
    .byte restore_multres_default             // BC_CALL
    .byte restore_multres_tsetm               // BC_CALLMT
    .fill 5, 1, restore_multres_default       // BC_CALLT through BC_ISNEXT
    .byte restore_multres_tsetm               // BC_RETM

// snap_replay_const at 0x13d7a0, dispatch at 0x13d7b0 by IR opcode.
.balign 4
replay_constant_targets:  // 0x13d814
    .long image_base + 0x13d7b7  // 22: IR_KPRI
    .long image_base + 0x13d7ca  // 23: IR_KINT
    .long image_base + 0x13d7d5  // 24: IR_KGC
    .long image_base + 0x13d7fd  // 25: IR_KPTR
    .long image_base + 0x13d80e  // 26: IR_KKPTR
    .long image_base + 0x13d80e  // 27: IR_KNULL
    .long image_base + 0x13d7e9  // 28: IR_KNUM
    .long image_base + 0x13d7e9  // 29: IR_KINT64

// snap_usedef at 0x13df40, dispatch at 0x13dfd3 by bytecode C operand mode.
.balign 4
snapshot_operand_c_targets:  // 0x13e304
    case_target snapshot_operand_c_targets, snapshot_operand_c_var, 0x13dfda
    case_target snapshot_operand_c_targets, snapshot_operand_c_rbase, 0x13dfeb
    case_target snapshot_operand_c_targets, snapshot_operand_c_lit, 0x13e022
    case_target snapshot_operand_c_targets, snapshot_operand_c_func, 0x13e2fd
    case_target snapshot_operand_c_targets, snapshot_operand_c_jump, 0x13e05d
    case_target snapshot_operand_c_targets, snapshot_operand_c_default, 0x13e0a9
snapshot_operand_c_indices:  // 0x13e31c
    .byte snapshot_operand_c_var              // BCMvar
    .byte snapshot_operand_c_rbase            // BCMrbase
    .byte snapshot_operand_c_default          // BCMuv
    .byte snapshot_operand_c_lit              // BCMlit
    .fill 5, 1, snapshot_operand_c_default    // BCMlits through BCMtab
    .byte snapshot_operand_c_func             // BCMfunc
    .byte snapshot_operand_c_jump             // BCMjump

// lj_record_ins at 0x13f010, dispatch at 0x13f039 by pending recorder action.
.balign 4
record_postprocess_targets:  // 0x140604
    .long image_base + 0x13f040  // 1: LJ_POST_FIXCOMP
    .long image_base + 0x13f062  // 2: LJ_POST_FIXGUARD
    .long image_base + 0x13f062  // 3: LJ_POST_FIXGUARDSNAP
    .long image_base + 0x13f099  // 4: LJ_POST_FIXBOOL
    .long image_base + 0x13f0e1  // 5: LJ_POST_FIXCONST
    .long image_base + 0x13f127  // 6: LJ_POST_FFRETRY

// lj_record_ins at 0x13f010, dispatch at 0x13f33b by bytecode C operand mode.
.balign 4
record_operand_c_targets:  // 0x14061c
    .long image_base + 0x13f342  // 3: BCMvar
    .long image_base + 0x13f391  // 4: BCMrbase
    .long image_base + 0x13f391  // 5: BCMuv
    .long image_base + 0x13f391  // 6: BCMlit
    .long image_base + 0x13f391  // 7: BCMlits
    .long image_base + 0x13f375  // 8: BCMpri
    .long image_base + 0x13f3b0  // 9: BCMnum
    .long image_base + 0x13f40c  // 10: BCMstr

// lj_record_ins at 0x13f010, dispatch at 0x13f3a9 by bytecode opcode.
.balign 4
record_bytecode_targets:  // 0x14063c
    case_target record_bytecode_targets, record_bytecode_islt, 0x13f43e
    case_target record_bytecode_targets, record_bytecode_iseqv, 0x13f6ee
    case_target record_bytecode_targets, record_bytecode_istc, 0x13f8d3
    case_target record_bytecode_targets, record_bytecode_ist, 0x13f8ef
    case_target record_bytecode_targets, record_bytecode_istype, 0x13f911
    case_target record_bytecode_targets, record_bytecode_mov, 0x13fcc2
    case_target record_bytecode_targets, record_bytecode_not, 0x13f94f
    case_target record_bytecode_targets, record_bytecode_unm, 0x13fa9f
    case_target record_bytecode_targets, record_bytecode_len, 0x13f96f
    case_target record_bytecode_targets, record_bytecode_addvn, 0x13fb48
    case_target record_bytecode_targets, record_bytecode_modvn, 0x13fbc9
    case_target record_bytecode_targets, record_bytecode_addnv, 0x13faf8
    case_target record_bytecode_targets, record_bytecode_pow, 0x13fc3d
    case_target record_bytecode_targets, record_bytecode_cat, 0x13fcaf
    case_target record_bytecode_targets, record_bytecode_kstr, 0x14007d
    case_target record_bytecode_targets, record_bytecode_kcdata, 0x13fd28
    case_target record_bytecode_targets, record_bytecode_kshort, 0x13fce4
    case_target record_bytecode_targets, record_bytecode_knil, 0x13fcf5
    case_target record_bytecode_targets, record_bytecode_uget, 0x13fd42
    case_target record_bytecode_targets, record_bytecode_usetv, 0x13fd52
    case_target record_bytecode_targets, record_bytecode_uclo, 0x1405ac
    case_target record_bytecode_targets, record_bytecode_tnew, 0x13ff4f
    case_target record_bytecode_targets, record_bytecode_tdup, 0x13ff85
    case_target record_bytecode_targets, record_bytecode_gget, 0x13fd62
    case_target record_bytecode_targets, record_bytecode_tgetv, 0x13fd96
    case_target record_bytecode_targets, record_bytecode_tgetb, 0x13fdb3
    case_target record_bytecode_targets, record_bytecode_tgetr, 0x13fdd0
    case_target record_bytecode_targets, record_bytecode_tsetm, 0x13fded
    case_target record_bytecode_targets, record_bytecode_callm, 0x1400cf
    case_target record_bytecode_targets, record_bytecode_call, 0x14006c
    case_target record_bytecode_targets, record_bytecode_callmt, 0x1400e1
    case_target record_bytecode_targets, record_bytecode_callt, 0x1400f5
    case_target record_bytecode_targets, record_bytecode_iterc, 0x13ffb7
    case_target record_bytecode_targets, record_bytecode_itern, 0x140294
    case_target record_bytecode_targets, record_bytecode_varg, 0x140183
    case_target record_bytecode_targets, record_bytecode_isnext, 0x140392
    case_target record_bytecode_targets, record_bytecode_retm, 0x140198
    case_target record_bytecode_targets, record_bytecode_ret, 0x1401a9
    case_target record_bytecode_targets, record_bytecode_fori, 0x1401ec
    case_target record_bytecode_targets, record_bytecode_jfori, 0x14021b
    case_target record_bytecode_targets, record_bytecode_forl, 0x14024d
    case_target record_bytecode_targets, record_bytecode_iforl, 0x1405ec
    case_target record_bytecode_targets, record_bytecode_jforl, 0x1402d5
    case_target record_bytecode_targets, record_bytecode_iterl, 0x140275
    case_target record_bytecode_targets, record_bytecode_jiterl, 0x140308
    case_target record_bytecode_targets, record_bytecode_loop, 0x1402b6
    case_target record_bytecode_targets, record_bytecode_jloop, 0x14032a
    case_target record_bytecode_targets, record_bytecode_jmp, 0x140378
    case_target record_bytecode_targets, record_bytecode_funcf, 0x14058b
    case_target record_bytecode_targets, record_bytecode_jfuncf, 0x140477
    case_target record_bytecode_targets, record_bytecode_funcv, 0x1404ff
    case_target record_bytecode_targets, record_bytecode_default, 0x14059e
record_bytecode_indices:  // 0x14070c
    .fill 4, 1, record_bytecode_islt          // BC_ISLT through BC_ISGT
    .fill 8, 1, record_bytecode_iseqv         // BC_ISEQV through BC_ISNEP
    .fill 2, 1, record_bytecode_istc          // BC_ISTC through BC_ISFC
    .fill 2, 1, record_bytecode_ist           // BC_IST through BC_ISF
    .fill 2, 1, record_bytecode_istype        // BC_ISTYPE through BC_ISNUM
    .byte record_bytecode_mov                 // BC_MOV
    .byte record_bytecode_not                 // BC_NOT
    .byte record_bytecode_unm                 // BC_UNM
    .byte record_bytecode_len                 // BC_LEN
    .fill 4, 1, record_bytecode_addvn         // BC_ADDVN through BC_DIVVN
    .byte record_bytecode_modvn               // BC_MODVN
    .fill 5, 1, record_bytecode_addnv         // BC_ADDNV through BC_MODNV
    .fill 4, 1, record_bytecode_addvn         // BC_ADDVV through BC_DIVVV
    .byte record_bytecode_modvn               // BC_MODVV
    .byte record_bytecode_pow                 // BC_POW
    .byte record_bytecode_cat                 // BC_CAT
    .byte record_bytecode_kstr                // BC_KSTR
    .byte record_bytecode_kcdata              // BC_KCDATA
    .byte record_bytecode_kshort              // BC_KSHORT
    .fill 2, 1, record_bytecode_kstr          // BC_KNUM through BC_KPRI
    .byte record_bytecode_knil                // BC_KNIL
    .byte record_bytecode_uget                // BC_UGET
    .fill 4, 1, record_bytecode_usetv         // BC_USETV through BC_USETP
    .fill 2, 1, record_bytecode_uclo          // BC_UCLO through BC_FNEW
    .byte record_bytecode_tnew                // BC_TNEW
    .byte record_bytecode_tdup                // BC_TDUP
    .fill 2, 1, record_bytecode_gget          // BC_GGET through BC_GSET
    .fill 2, 1, record_bytecode_tgetv         // BC_TGETV through BC_TGETS
    .byte record_bytecode_tgetb               // BC_TGETB
    .byte record_bytecode_tgetr               // BC_TGETR
    .fill 2, 1, record_bytecode_tgetv         // BC_TSETV through BC_TSETS
    .byte record_bytecode_tgetb               // BC_TSETB
    .byte record_bytecode_tsetm               // BC_TSETM
    .byte record_bytecode_tgetr               // BC_TSETR
    .byte record_bytecode_callm               // BC_CALLM
    .byte record_bytecode_call                // BC_CALL
    .byte record_bytecode_callmt              // BC_CALLMT
    .byte record_bytecode_callt               // BC_CALLT
    .byte record_bytecode_iterc               // BC_ITERC
    .byte record_bytecode_itern               // BC_ITERN
    .byte record_bytecode_varg                // BC_VARG
    .byte record_bytecode_isnext              // BC_ISNEXT
    .byte record_bytecode_retm                // BC_RETM
    .fill 3, 1, record_bytecode_ret           // BC_RET through BC_RET1
    .byte record_bytecode_fori                // BC_FORI
    .byte record_bytecode_jfori               // BC_JFORI
    .byte record_bytecode_forl                // BC_FORL
    .byte record_bytecode_iforl               // BC_IFORL
    .byte record_bytecode_jforl               // BC_JFORL
    .byte record_bytecode_iterl               // BC_ITERL
    .byte record_bytecode_iforl               // BC_IITERL
    .byte record_bytecode_jiterl              // BC_JITERL
    .byte record_bytecode_loop                // BC_LOOP
    .byte record_bytecode_iforl               // BC_ILOOP
    .byte record_bytecode_jloop               // BC_JLOOP
    .byte record_bytecode_jmp                 // BC_JMP
    .byte record_bytecode_funcf               // BC_FUNCF
    .byte record_bytecode_iforl               // BC_IFUNCF
    .byte record_bytecode_jfuncf              // BC_JFUNCF
    .byte record_bytecode_funcv               // BC_FUNCV
    .byte record_bytecode_iforl               // BC_IFUNCV
    .byte record_bytecode_kstr                // BC_JFUNCV
    .fill 2, 1, record_bytecode_default       // BC_FUNCC through BC_FUNCCW

// lj_record_setup at 0x141400, dispatch at 0x14165e by bytecode opcode.
.balign 4
setup_root_targets:  // 0x141794
    case_target setup_root_targets, setup_root_callm, 0x14172f
    case_target setup_root_targets, setup_root_itern, 0x1416a2
    case_target setup_root_targets, setup_root_ret, 0x141718
    case_target setup_root_targets, setup_root_forl, 0x141665
    case_target setup_root_targets, setup_root_iterl, 0x14168c
    case_target setup_root_targets, setup_root_loop, 0x1416d7
    case_target setup_root_targets, setup_root_funcf, 0x141725
    case_target setup_root_targets, setup_root_default, 0x141732
setup_root_indices:  // 0x1417b4
    .fill 2, 1, setup_root_callm              // BC_CALLM through BC_CALL
    .fill 2, 1, setup_root_default            // BC_CALLMT through BC_CALLT
    .byte setup_root_callm                    // BC_ITERC
    .byte setup_root_itern                    // BC_ITERN
    .fill 3, 1, setup_root_default            // BC_VARG through BC_RETM
    .fill 3, 1, setup_root_ret                // BC_RET through BC_RET1
    .fill 2, 1, setup_root_default            // BC_FORI through BC_JFORI
    .byte setup_root_forl                     // BC_FORL
    .fill 2, 1, setup_root_default            // BC_IFORL through BC_JFORL
    .byte setup_root_iterl                    // BC_ITERL
    .fill 2, 1, setup_root_default            // BC_IITERL through BC_JITERL
    .byte setup_root_loop                     // BC_LOOP
    .fill 3, 1, setup_root_default            // BC_ILOOP through BC_JMP
    .byte setup_root_funcf                    // BC_FUNCF

// lj_serialize_peektype at 0x14e0f0, dispatch at 0x14e12b by serialized tag.
.balign 4
peek_serialized_type_targets:  // 0x14e168
    case_target peek_serialized_type_targets, peek_serialized_type_nil, 0x14e163
    case_target peek_serialized_type_targets, peek_serialized_type_false, 0x14e132
    case_target peek_serialized_type_targets, peek_serialized_type_true, 0x14e139
    case_target peek_serialized_type_targets, peek_serialized_type_null, 0x14e140
    case_target peek_serialized_type_targets, peek_serialized_type_int, 0x14e147
    case_target peek_serialized_type_targets, peek_serialized_type_tab, 0x14e14e
    case_target peek_serialized_type_targets, peek_serialized_type_default, 0x14e15c
    case_target peek_serialized_type_targets, peek_serialized_type_int64, 0x14e155
peek_serialized_type_indices:  // 0x14e188
    .byte peek_serialized_type_nil            // SER_TAG_NIL
    .byte peek_serialized_type_false          // SER_TAG_FALSE
    .byte peek_serialized_type_true           // SER_TAG_TRUE
    .fill 3, 1, peek_serialized_type_null     // SER_TAG_NULL through SER_TAG_LIGHTUD64
    .fill 2, 1, peek_serialized_type_int      // SER_TAG_INT through SER_TAG_NUM
    .fill 7, 1, peek_serialized_type_tab      // SER_TAG_TAB through SER_TAG_DICT_MT
    .byte peek_serialized_type_default        // SER_TAG_DICT_STR
    .fill 3, 1, peek_serialized_type_int64    // SER_TAG_INT64 through SER_TAG_COMPLEX

// recff_format at 0x1588a0, dispatch at 0x1589b0 by format type.
.balign 4
record_format_targets:  // 0x158bbc
    .long image_base + 0x158b7e  // 1: STRFMT_ERR
    .long image_base + 0x1589b7  // 2: STRFMT_LIT
    .long image_base + 0x1589f6  // 3: STRFMT_INT
    .long image_base + 0x158a00  // 4: STRFMT_UINT
    .long image_base + 0x158aaf  // 5: STRFMT_NUM
    .long image_base + 0x158acc  // 6: STRFMT_STR
    .long image_base + 0x158b17  // 7: STRFMT_CHAR
    .long image_base + 0x158b7e  // 8: STRFMT_PTR
