// LuaJIT x86 garbage collection, stack frames, trace states, formatting and FFI.
.section .ljrun,"dr"
.set image_base, 0x10000000

.macro case_target table, selector, rva
    .set \selector, (. - \table) / 4
    .long image_base + \rva
.endm

// lua_gc at 0x10fa30, dispatch at 0x10fa49.
.balign 4
gc_request_targets:  // 0x10fb28
    .long image_base + 0x10fa50  // 0: LUA_GCSTOP
    .long image_base + 0x10fa5d  // 1: LUA_GCRESTART
    .long image_base + 0x10fa80  // 2: LUA_GCCOLLECT
    .long image_base + 0x10fa8f  // 3: LUA_GCCOUNT
    .long image_base + 0x10fa9b  // 4: LUA_GCCOUNTB
    .long image_base + 0x10faaa  // 5: LUA_GCSTEP
    .long image_base + 0x10faec  // 6: LUA_GCSETPAUSE
    .long image_base + 0x10fafc  // 7: LUA_GCSETSTEPMUL
    .long image_base + 0x10fb1e  // 8: unused
    .long image_base + 0x10fb0c  // 9: LUA_GCISRUNNING

// lj_err_run at 0x110bd0, dispatch at 0x110c2f.
.balign 4
error_handler_targets:  // 0x110cfc
    .long image_base + 0x110c36  // 0: FRAME_LUA
    .long image_base + 0x110c5b  // 1: FRAME_C
    .long image_base + 0x110c48  // 2: FRAME_CONT
    .long image_base + 0x110c5e  // 3: FRAME_VARG
    .long image_base + 0x110c36  // 4: FRAME_LUAP
    .long image_base + 0x110c50  // 5: FRAME_CP
    .long image_base + 0x110c73  // 6: FRAME_PCALL
    .long image_base + 0x110c73  // 7: FRAME_PCALLH

// err_unwind at 0x110e60, dispatch at 0x110e9a.
.balign 4
unwind_frame_targets:  // 0x110f9c
    .long image_base + 0x110ea1  // 0: FRAME_LUA
    .long image_base + 0x110eb9  // 1: FRAME_C
    .long image_base + 0x110eb3  // 2: FRAME_CONT
    .long image_base + 0x110ec7  // 3: FRAME_VARG
    .long image_base + 0x110ea1  // 4: FRAME_LUAP
    .long image_base + 0x110f17  // 5: FRAME_CP
    .long image_base + 0x110ebe  // 6: FRAME_PCALL
    .long image_base + 0x110ebe  // 7: FRAME_PCALLH

// lj_debug_slotname at 0x111fc0, dispatch at 0x112048.
.balign 4
slot_name_targets:  // 0x11214c
    case_target slot_name_targets, slot_name_mov, 0x11204f
    case_target slot_name_targets, slot_name_uget, 0x112102
    case_target slot_name_targets, slot_name_gget, 0x112087
    case_target slot_name_targets, slot_name_tgets, 0x1120a9
    case_target slot_name_targets, slot_name_default, 0x112028
slot_name_indices:  // 0x112160
    .byte slot_name_mov                      // BC_MOV
    .fill 26, 1, slot_name_default           // BC_NOT through BC_KNIL
    .byte slot_name_uget                     // BC_UGET
    .fill 8, 1, slot_name_default            // BC_USETV through BC_TDUP
    .byte slot_name_gget                     // BC_GGET
    .fill 2, 1, slot_name_default            // BC_GSET through BC_TGETV
    .byte slot_name_tgets                    // BC_TGETS

// lj_cf_debug_getinfo at 0x116aa0, dispatch at 0x116bd6.
.balign 4
debug_info_targets:  // 0x116dc0
    case_target debug_info_targets, debug_info_option_L, 0x116d09
    case_target debug_info_targets, debug_info_option_S, 0x116bdd
    case_target debug_info_targets, debug_info_option_f, 0x116cfe
    case_target debug_info_targets, debug_info_option_l, 0x116c5c
    case_target debug_info_targets, debug_info_option_n, 0x116ccb
    case_target debug_info_targets, debug_info_option_u, 0x116c7b
    case_target debug_info_targets, debug_info_default, 0x116d0e
debug_info_indices:  // 0x116ddc
    .byte debug_info_option_L                // 'L'
    .fill 6, 1, debug_info_default           // 'M' through 'R'
    .byte debug_info_option_S                // 'S'
    .fill 18, 1, debug_info_default          // 'T' through 'e'
    .byte debug_info_option_f                // 'f'
    .fill 5, 1, debug_info_default           // 'g' through 'k'
    .byte debug_info_option_l                // 'l'
    .byte debug_info_default                 // 'm'
    .byte debug_info_option_n                // 'n'
    .fill 6, 1, debug_info_default           // 'o' through 't'
    .byte debug_info_option_u                // 'u'

// lj_gc_step at 0x119760, dispatch at 0x1197b0.
.balign 4
incremental_gc_targets:  // 0x119a10
    .long image_base + 0x1197b7  // 0: GCSpause
    .long image_base + 0x11982b  // 1: GCSpropagate
    .long image_base + 0x119848  // 2: GCSatomic
    .long image_base + 0x119875  // 3: GCSsweepstring
    .long image_base + 0x1198af  // 4: GCSsweep
    .long image_base + 0x11991c  // 5: GCSfinalize

// gc_onestep at 0x11a270, dispatch at 0x11a287.
.balign 4
gc_one_step_targets:  // 0x11a46c
    .long image_base + 0x11a28e  // 0: GCSpause
    .long image_base + 0x11a303  // 1: GCSpropagate
    .long image_base + 0x11a320  // 2: GCSatomic
    .long image_base + 0x11a348  // 3: GCSsweepstring
    .long image_base + 0x11a381  // 4: GCSsweep
    .long image_base + 0x11a3ec  // 5: GCSfinalize

// lj_gc_fullgc at 0x11afc0, dispatch at 0x11b030.
.balign 4
full_gc_targets:  // 0x11b208
    .long image_base + 0x11b037  // 0: GCSpause
    .long image_base + 0x11b0ab  // 1: GCSpropagate
    .long image_base + 0x11b0c8  // 2: GCSatomic
    .long image_base + 0x11b0ef  // 3: GCSsweepstring
    .long image_base + 0x11b124  // 4: GCSsweep
    .long image_base + 0x11b178  // 5: GCSfinalize

// lj_trace_exit at 0x11e5c0, dispatch at 0x11e9ba.
.balign 4
exit_multres_targets:  // 0x11ea3c
    case_target exit_multres_targets, exit_multres_tsetm, 0x11ea04
    case_target exit_multres_targets, exit_multres_callm, 0x11e9d0
    case_target exit_multres_targets, exit_multres_retm, 0x11e9ea
    case_target exit_multres_targets, exit_multres_default, 0x11ea1a
exit_multres_indices:  // 0x11ea4c
    .byte exit_multres_tsetm                 // BC_TSETM
    .byte exit_multres_default               // BC_TSETR
    .byte exit_multres_callm                 // BC_CALLM
    .byte exit_multres_default               // BC_CALL
    .byte exit_multres_callm                 // BC_CALLMT
    .fill 5, 1, exit_multres_default         // BC_CALLT through BC_ISNEXT
    .byte exit_multres_retm                  // BC_RETM

// trace_flushroot at 0x11f2e0, dispatch at 0x11f30a.
.balign 4
flush_root_targets:  // 0x11f3a4
    case_target flush_root_targets, flush_root_jforl, 0x11f311
    case_target flush_root_targets, flush_root_jiterl, 0x11f337
    case_target flush_root_targets, flush_root_jmp, 0x11f321
    case_target flush_root_targets, flush_root_default, 0x11f339
flush_root_indices:  // 0x11f3b4
    .byte flush_root_jforl                   // BC_JFORL
    .fill 2, 1, flush_root_default           // BC_ITERL through BC_IITERL
    .byte flush_root_jiterl                  // BC_JITERL
    .fill 2, 1, flush_root_default           // BC_LOOP through BC_ILOOP
    .byte flush_root_jiterl                  // BC_JLOOP
    .byte flush_root_jmp                     // BC_JMP
    .fill 2, 1, flush_root_default           // BC_FUNCF through BC_IFUNCF
    .byte flush_root_jiterl                  // BC_JFUNCF

// trace_state at 0x11f6c0, dispatch at 0x11f6df.
.balign 4
trace_phase_targets:  // 0x11f9f4
    .long image_base + 0x11f77c  // 17: LJ_TRACE_RECORD
    .long image_base + 0x11f772  // 18: LJ_TRACE_RECORD_1ST
    .long image_base + 0x11f746  // 19: LJ_TRACE_START
    .long image_base + 0x11f8db  // 20: LJ_TRACE_END
    .long image_base + 0x11f9b0  // 21: LJ_TRACE_ASM
    .long image_base + 0x11f6f6  // 22: LJ_TRACE_ERR

// trace_stop at 0x11fa10, dispatch at 0x11fa57.
.balign 4
stop_trace_targets:  // 0x11fc8c
    case_target stop_trace_targets, stop_trace_callm, 0x11fb27
    case_target stop_trace_targets, stop_trace_itern, 0x11fa8b
    case_target stop_trace_targets, stop_trace_forl, 0x11fa5e
    case_target stop_trace_targets, stop_trace_iterl, 0x11fa69
    case_target stop_trace_targets, stop_trace_jmp, 0x11fab6
    case_target stop_trace_targets, stop_trace_default, 0x11fb3a
stop_trace_indices:  // 0x11fca4
    .fill 2, 1, stop_trace_callm             // BC_CALLM through BC_CALL
    .fill 2, 1, stop_trace_default           // BC_CALLMT through BC_CALLT
    .byte stop_trace_callm                   // BC_ITERC
    .byte stop_trace_itern                   // BC_ITERN
    .fill 3, 1, stop_trace_default           // BC_VARG through BC_RETM
    .fill 3, 1, stop_trace_itern             // BC_RET through BC_RET1
    .fill 2, 1, stop_trace_default           // BC_FORI through BC_JFORI
    .byte stop_trace_forl                    // BC_FORL
    .fill 2, 1, stop_trace_default           // BC_IFORL through BC_JFORL
    .byte stop_trace_iterl                   // BC_ITERL
    .fill 2, 1, stop_trace_default           // BC_IITERL through BC_JITERL
    .byte stop_trace_iterl                   // BC_LOOP
    .fill 2, 1, stop_trace_default           // BC_ILOOP through BC_JLOOP
    .byte stop_trace_jmp                     // BC_JMP
    .byte stop_trace_iterl                   // BC_FUNCF

// lj_strscan_scan at 0x11fce0, dispatch at 0x120299.
.balign 4
octal_scan_targets:  // 0x1204e8
    .long image_base + 0x1202a0  // 3: STRSCAN_INT
    .long image_base + 0x1202b8  // 4: STRSCAN_U32
    .long image_base + 0x1202db  // 5: STRSCAN_I64
    .long image_base + 0x1202db  // 6: STRSCAN_U64

// lj_strscan_scan at 0x11fce0, dispatch at 0x12039e.
.balign 4
binary_scan_targets:  // 0x1204f8
    .long image_base + 0x1203a5  // 3: STRSCAN_INT
    .long image_base + 0x12040d  // 4: STRSCAN_U32
    .long image_base + 0x120437  // 5: STRSCAN_I64
    .long image_base + 0x120437  // 6: STRSCAN_U64

// strscan_dec at 0x120510, dispatch at 0x1207ef.
.balign 4
decimal_scan_targets:  // 0x120cac
    .long image_base + 0x1207f6  // 3: STRSCAN_INT
    .long image_base + 0x120855  // 4: STRSCAN_U32
    .long image_base + 0x120889  // 5: STRSCAN_I64
    .long image_base + 0x120889  // 6: STRSCAN_U64

// strscan_hex at 0x120df0, dispatch at 0x120ea8.
.balign 4
hex_scan_targets:  // 0x120f8c
    .long image_base + 0x120eaf  // 3: STRSCAN_INT
    .long image_base + 0x120f1d  // 4: STRSCAN_U32
    .long image_base + 0x120f3e  // 5: STRSCAN_I64
    .long image_base + 0x120f3e  // 6: STRSCAN_U64

// lj_strfmt_pushvf at 0x121530, dispatch at 0x12159f.
.balign 4
format_varargs_targets:  // 0x121738
    .long image_base + 0x1216bc  // 1: STRFMT_ERR
    .long image_base + 0x1215a6  // 2: STRFMT_LIT
    .long image_base + 0x1215bc  // 3: STRFMT_INT
    .long image_base + 0x1215db  // 4: STRFMT_UINT
    .long image_base + 0x1215f8  // 5: STRFMT_NUM
    .long image_base + 0x121622  // 6: STRFMT_STR
    .long image_base + 0x121659  // 7: STRFMT_CHAR
    .long image_base + 0x12168c  // 8: STRFMT_PTR

// lj_strfmt_putarg at 0x121760, dispatch at 0x121806.
.balign 4
format_argument_targets:  // 0x121bf8
    .long image_base + 0x12180d  // 3: STRFMT_INT
    .long image_base + 0x12189b  // 4: STRFMT_UINT
    .long image_base + 0x121901  // 5: STRFMT_NUM
    .long image_base + 0x12191c  // 6: STRFMT_STR
    .long image_base + 0x121ae5  // 7: STRFMT_CHAR
    .long image_base + 0x121b6b  // 8: STRFMT_PTR

// ctype_repr at 0x122c10, dispatch at 0x122c4c.
.balign 4
ctype_repr_targets:  // 0x1234fc
    .long image_base + 0x123088  // 0: CT_NUM
    .long image_base + 0x12347a  // 1: CT_STRUCT
    .long image_base + 0x122c7d  // 2: CT_PTR
    .long image_base + 0x122cf3  // 3: CT_ARRAY
    .long image_base + 0x12341d  // 4: CT_VOID
    .long image_base + 0x123490  // 5: CT_ENUM
    .long image_base + 0x122f3b  // 6: CT_FUNC
    .long image_base + 0x122fdb  // 7: CT_TYPEDEF
    .long image_base + 0x122c53  // 8: CT_ATTRIB

// cur_topslot at 0x124500, dispatch at 0x124528.
.balign 4
top_stack_slot_targets:  // 0x124570
    case_target top_stack_slot_targets, top_stack_slot_tsetm, 0x124557
    case_target top_stack_slot_targets, top_stack_slot_callm, 0x12452f
    case_target top_stack_slot_targets, top_stack_slot_retm, 0x124544
    case_target top_stack_slot_targets, top_stack_slot_default, 0x124565
top_stack_slot_indices:  // 0x124580
    .byte top_stack_slot_tsetm               // BC_TSETM
    .byte top_stack_slot_default             // BC_TSETR
    .byte top_stack_slot_callm               // BC_CALLM
    .byte top_stack_slot_default             // BC_CALL
    .byte top_stack_slot_callm               // BC_CALLMT
    .fill 5, 1, top_stack_slot_default       // BC_CALLT through BC_ISNEXT
    .byte top_stack_slot_retm                // BC_RETM

// clib_getsym at 0x1380e0, dispatch at 0x138124.
.balign 4
default_library_targets:  // 0x1381cc
    .long image_base + 0x13812b  // 0: CLIB_HANDLE_EXE
    .long image_base + 0x13813c  // 1: CLIB_HANDLE_DLL
    .long image_base + 0x138150  // 2: CLIB_HANDLE_CRT
    .long image_base + 0x138169  // 3: CLIB_HANDLE_KERNEL32
    .long image_base + 0x138174  // 4: CLIB_HANDLE_USER32
    .long image_base + 0x13817f  // 5: CLIB_HANDLE_GDI32

// crec_ct_ct at 0x15c890, dispatch at 0x15c96c.
.balign 4
record_conversion_targets:  // 0x15cf94
    case_target record_conversion_targets, record_conversion_bool_from_bool, 0x15cf14
    case_target record_conversion_targets, record_conversion_bool_from_int, 0x15c973
    case_target record_conversion_targets, record_conversion_int_from_bool, 0x15cb72
    case_target record_conversion_targets, record_conversion_int_from_float, 0x15cabf
    case_target record_conversion_targets, record_conversion_int_from_complex, 0x15ca9b
    case_target record_conversion_targets, record_conversion_int_from_pointer, 0x15cb17
    case_target record_conversion_targets, record_conversion_float_from_bool, 0x15ccfe
    case_target record_conversion_targets, record_conversion_float_from_float, 0x15ccce
    case_target record_conversion_targets, record_conversion_float_from_complex, 0x15cc33
    case_target record_conversion_targets, record_conversion_complex_from_int, 0x15cc57
    case_target record_conversion_targets, record_conversion_complex_from_complex, 0x15cd52
    case_target record_conversion_targets, record_conversion_vector_nyi, 0x15cf89
    case_target record_conversion_targets, record_conversion_pointer_from_int, 0x15ceaf
    case_target record_conversion_targets, record_conversion_pointer_from_float, 0x15cee5
    case_target record_conversion_targets, record_conversion_refarray_from_refarray, 0x15cf5e
    case_target record_conversion_targets, record_conversion_default, 0x15cf89
record_conversion_indices:  // 0x15cfd4
    // Destination bool
    .byte record_conversion_bool_from_bool   // bool_from_bool
    .fill 2, 1, record_conversion_bool_from_int // bool_from_int through bool_from_float
    .fill 5, 1, record_conversion_default    // bool_from_complex through bool_from_struct
    // Destination int
    .fill 2, 1, record_conversion_int_from_bool // int_from_bool through int_from_int
    .byte record_conversion_int_from_float   // int_from_float
    .byte record_conversion_int_from_complex // int_from_complex
    .byte record_conversion_default          // int_from_vector
    .fill 2, 1, record_conversion_int_from_pointer // int_from_pointer through int_from_refarray
    .byte record_conversion_default          // int_from_struct
    // Destination float
    .fill 2, 1, record_conversion_float_from_bool // float_from_bool through float_from_int
    .byte record_conversion_float_from_float // float_from_float
    .byte record_conversion_float_from_complex // float_from_complex
    .fill 4, 1, record_conversion_default    // float_from_vector through float_from_struct
    // Destination complex
    .byte record_conversion_default          // complex_from_bool
    .fill 2, 1, record_conversion_complex_from_int // complex_from_int through complex_from_float
    .byte record_conversion_complex_from_complex // complex_from_complex
    .fill 4, 1, record_conversion_default    // complex_from_vector through complex_from_struct
    // Destination vector
    .byte record_conversion_default          // vector_from_bool
    .fill 4, 1, record_conversion_vector_nyi // vector_from_int through vector_from_vector
    .fill 3, 1, record_conversion_default    // vector_from_pointer through vector_from_struct
    // Destination pointer
    .byte record_conversion_default          // pointer_from_bool
    .byte record_conversion_pointer_from_int // pointer_from_int
    .byte record_conversion_pointer_from_float // pointer_from_float
    .fill 2, 1, record_conversion_default    // pointer_from_complex through pointer_from_vector
    .fill 3, 1, record_conversion_bool_from_bool // pointer_from_pointer through pointer_from_struct
    // Destination refarray
    .fill 6, 1, record_conversion_default    // refarray_from_bool through refarray_from_pointer
    .byte record_conversion_refarray_from_refarray // refarray_from_refarray
    .byte record_conversion_default          // refarray_from_struct
    // Destination struct
    .fill 7, 1, record_conversion_default    // struct_from_bool through struct_from_refarray
    .byte record_conversion_refarray_from_refarray // struct_from_struct
