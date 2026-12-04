// LuaJIT's x86 FFI parser, C conversions, arithmetic and library initialization.
// Fixed branch addresses are relative to the preferred PE image base.
.section .luacprs,"dr"
.set image_base, 0x10000000

.macro case_target table, selector, rva
    .set \selector, (. - \table) / 4
    .long image_base + \rva
.endm

// lj_cconv_ct_ct at 0x12f230, dispatch at 0x12f2eb.
// Index = (destination << 3) + source. Each row gives eight source classes
// in CCX order: bool, integer, float, complex, vector, pointer, refarray, struct.
.balign 4
c_conversion_targets:  // 0x12f8c4
    case_target c_conversion_targets, c_conversion_bool_from_bool, 0x12f364
    case_target c_conversion_targets, c_conversion_bool_from_int, 0x12f384
    case_target c_conversion_targets, c_conversion_bool_from_float, 0x12f417
    case_target c_conversion_targets, c_conversion_int_from_int_or_bool, 0x12f6af
    case_target c_conversion_targets, c_conversion_int_from_float, 0x12f472
    case_target c_conversion_targets, c_conversion_int_from_complex, 0x12f45b
    case_target c_conversion_targets, c_conversion_int_from_pointer, 0x12f489
    case_target c_conversion_targets, c_conversion_int_from_array, 0x12f4a0
    case_target c_conversion_targets, c_conversion_float_from_bool_or_int, 0x12f506
    case_target c_conversion_targets, c_conversion_float_from_float, 0x12f615
    case_target c_conversion_targets, c_conversion_float_from_complex, 0x12f4c4
    case_target c_conversion_targets, c_conversion_complex_from_int, 0x12f4e0
    case_target c_conversion_targets, c_conversion_complex_from_float, 0x12f5ef
    case_target c_conversion_targets, c_conversion_complex_from_complex, 0x12f2f2
    case_target c_conversion_targets, c_conversion_vector_from_scalar, 0x12f64b
    case_target c_conversion_targets, c_conversion_vector_from_vector, 0x12f69b
    case_target c_conversion_targets, c_conversion_pointer_from_int, 0x12f6a2
    case_target c_conversion_targets, c_conversion_pointer_from_float, 0x12f70b
    case_target c_conversion_targets, c_conversion_pointer_from_pointer, 0x12f7fe
    case_target c_conversion_targets, c_conversion_pointer_from_aggregate, 0x12f82c
    case_target c_conversion_targets, c_conversion_array_from_array, 0x12f853
    case_target c_conversion_targets, c_conversion_struct_from_struct, 0x12f88f
    case_target c_conversion_targets, c_conversion_invalid, 0x12f8ae
c_conversion_indices:  // 0x12f920
    // Destination: bool
    .byte c_conversion_bool_from_bool             // bool
    .byte c_conversion_bool_from_int              // integer
    .byte c_conversion_bool_from_float            // float
    .fill 5, 1, c_conversion_invalid              // complex through struct
    // Destination: integer
    .fill 2, 1, c_conversion_int_from_int_or_bool // bool through integer
    .byte c_conversion_int_from_float             // float
    .byte c_conversion_int_from_complex           // complex
    .byte c_conversion_invalid                    // vector
    .byte c_conversion_int_from_pointer           // pointer
    .byte c_conversion_int_from_array             // refarray
    .byte c_conversion_invalid                    // struct
    // Destination: float
    .fill 2, 1, c_conversion_float_from_bool_or_int // bool through integer
    .byte c_conversion_float_from_float           // float
    .byte c_conversion_float_from_complex         // complex
    .fill 4, 1, c_conversion_invalid              // vector through struct
    // Destination: complex
    .byte c_conversion_invalid                    // bool
    .byte c_conversion_complex_from_int           // integer
    .byte c_conversion_complex_from_float         // float
    .byte c_conversion_complex_from_complex       // complex
    .fill 4, 1, c_conversion_invalid              // vector through struct
    // Destination: vector
    .byte c_conversion_invalid                    // bool
    .fill 3, 1, c_conversion_vector_from_scalar   // integer through complex
    .byte c_conversion_vector_from_vector         // vector
    .fill 3, 1, c_conversion_invalid              // pointer through struct
    // Destination: pointer
    .byte c_conversion_invalid                    // bool
    .byte c_conversion_pointer_from_int           // integer
    .byte c_conversion_pointer_from_float         // float
    .fill 2, 1, c_conversion_invalid              // complex through vector
    .byte c_conversion_pointer_from_pointer       // pointer
    .fill 2, 1, c_conversion_pointer_from_aggregate // refarray through struct
    // Destination: refarray
    .fill 6, 1, c_conversion_invalid              // bool through pointer
    .byte c_conversion_array_from_array           // refarray
    .byte c_conversion_invalid                    // struct
    // Destination: struct
    .fill 7, 1, c_conversion_invalid              // bool through refarray
    .byte c_conversion_struct_from_struct         // struct

// lj_lib_register at 0x130700, dispatch at 0x130958.
.balign 4
lib_init_targets:  // 0x130afc
    .long image_base + 0x13095f  // 249: LIBINIT_LUA
    .long image_base + 0x130a00  // 250: LIBINIT_SET
    .long image_base + 0x130a59  // 251: LIBINIT_NUMBER
    .long image_base + 0x130a78  // 252: LIBINIT_COPY
    .long image_base + 0x130a9b  // 253: LIBINIT_LASTCL
    .long image_base + 0x130ab4  // 254: LIBINIT_FFID
    .long image_base + 0x130aea  // 255: LIBINIT_END

// carith_int64 at 0x131ac0, dispatch at 0x131c47.
.balign 4
arith64_targets:  // 0x131eb4
    .long image_base + 0x131c4e  // 10: MM_add
    .long image_base + 0x131c66  // 11: MM_sub
    .long image_base + 0x131c7e  // 12: MM_mul
    .long image_base + 0x131c9e  // 13: MM_div
    .long image_base + 0x131d10  // 14: MM_mod
    .long image_base + 0x131db0  // 15: MM_pow
    .long image_base + 0x131e71  // 16: MM_unm

// lj_carith_shift64 at 0x132850, dispatch at 0x132859.
// The index is the IR opcode minus IR_BSHL.
.balign 4
shift64_targets:  // 0x1328d4
    .long image_base + 0x132860  // 0: IR_BSHL
    .long image_base + 0x132875  // 1: IR_BSHR
    .long image_base + 0x13288a  // 2: IR_BSAR
    .long image_base + 0x13289f  // 3: IR_BROL
    .long image_base + 0x1328b4  // 4: IR_BROR

// cp_decl_attributes at 0x132a10, dispatch at 0x132a37.
.balign 4
decl_attribute_targets:  // 0x132c04
    case_target decl_attribute_targets, decl_attribute_qual_const, 0x132a3e
    case_target decl_attribute_targets, decl_attribute_qual_volatile, 0x132a4a
    case_target decl_attribute_targets, decl_attribute_consume, 0x132bd0
    case_target decl_attribute_targets, decl_attribute_asm_name, 0x132a65
    case_target decl_attribute_targets, decl_attribute_gcc_attribute, 0x132a56
    case_target decl_attribute_targets, decl_attribute_declspec, 0x132ae9
    case_target decl_attribute_targets, decl_attribute_calling_convention, 0x132bb6
    case_target decl_attribute_targets, decl_attribute_return_to_declarator, 0x132bee
decl_attribute_indices:  // 0x132c24
    .byte decl_attribute_qual_const               // CTOK_CONST
    .byte decl_attribute_qual_volatile            // CTOK_VOLATILE
    .byte decl_attribute_consume                  // CTOK_RESTRICT
    .fill 6, 1, decl_attribute_return_to_declarator // CTOK_INLINE through CTOK_REGISTER
    .byte decl_attribute_consume                  // CTOK_EXTENSION
    .byte decl_attribute_asm_name                 // CTOK_ASM
    .byte decl_attribute_gcc_attribute            // CTOK_ATTRIBUTE
    .byte decl_attribute_declspec                 // CTOK_DECLSPEC
    .byte decl_attribute_calling_convention       // CTOK_CCDECL
    .byte decl_attribute_consume                  // CTOK_PTRSZ

// cp_decl_gccattribute at 0x133130, dispatch at 0x133229.
// Each attribute has two spellings, plain and double-underscore wrapped.
.balign 4
gcc_attribute_targets:  // 0x1334b0
    case_target gcc_attribute_targets, gcc_attribute_aligned, 0x133230
    case_target gcc_attribute_targets, gcc_attribute_packed, 0x13326c
    case_target gcc_attribute_targets, gcc_attribute_mode, 0x133279
    case_target gcc_attribute_targets, gcc_attribute_vector_size, 0x133362
    case_target gcc_attribute_targets, gcc_attribute_regparm, 0x13338d
    case_target gcc_attribute_targets, gcc_attribute_cdecl, 0x1333b6
    case_target gcc_attribute_targets, gcc_attribute_thiscall, 0x1333cd
    case_target gcc_attribute_targets, gcc_attribute_fastcall, 0x1333e3
    case_target gcc_attribute_targets, gcc_attribute_stdcall, 0x1333f9
    case_target gcc_attribute_targets, gcc_attribute_sseregparm, 0x133406
gcc_attribute_indices:  // 0x1334d8
    .fill 2, 1, gcc_attribute_aligned             // 0 through 1
    .fill 2, 1, gcc_attribute_packed              // 2 through 3
    .fill 2, 1, gcc_attribute_mode                // 4 through 5
    .fill 2, 1, gcc_attribute_vector_size         // 6 through 7
    .fill 2, 1, gcc_attribute_regparm             // 8 through 9
    .fill 2, 1, gcc_attribute_cdecl               // 10 through 11
    .fill 2, 1, gcc_attribute_thiscall            // 12 through 13
    .fill 2, 1, gcc_attribute_fastcall            // 14 through 15
    .fill 2, 1, gcc_attribute_stdcall             // 16 through 17
    .fill 2, 1, gcc_attribute_sseregparm          // 18 through 19

// cp_decl_gccattribute at 0x133130, dispatch at 0x1332ef.
.balign 4
mode_width_targets:  // 0x1334ec
    case_target mode_width_targets, mode_width_bytes_8, 0x13330b
    case_target mode_width_targets, mode_width_bytes_2, 0x1332fd
    case_target mode_width_targets, mode_width_bytes_32, 0x133319
    case_target mode_width_targets, mode_width_bytes_1, 0x1332f6
    case_target mode_width_targets, mode_width_bytes_4, 0x133304
    case_target mode_width_targets, mode_width_bytes_16, 0x133312
    case_target mode_width_targets, mode_width_unknown_width, 0x13334a
mode_width_indices:  // 0x133508
    .byte mode_width_bytes_8                      // 'D'
    .fill 3, 1, mode_width_unknown_width          // 'E' through 'G'
    .byte mode_width_bytes_2                      // 'H'
    .fill 6, 1, mode_width_unknown_width          // 'I' through 'N'
    .byte mode_width_bytes_32                     // 'O'
    .byte mode_width_unknown_width                // 'P'
    .byte mode_width_bytes_1                      // 'Q'
    .byte mode_width_unknown_width                // 'R'
    .byte mode_width_bytes_4                      // 'S'
    .byte mode_width_bytes_16                     // 'T'

// cp_expr_infix at 0x134840. All 23 dispatch sites use this table.
//   0x134870, 0x134904, 0x134919, 0x134958, 0x13496a, 0x134a15, 0x134a4e, 0x134a91
//   0x134aab, 0x134aee, 0x134b08, 0x134b4e, 0x134b67, 0x134bad, 0x134bc6, 0x134bf1
//   0x134c22, 0x134c2b, 0x134ccb, 0x134d48, 0x134d55, 0x134dc2, 0x134dcf
.balign 4
infix_precedence_targets:  // 0x134dfc
    .long image_base + 0x134877  // 0: conditional
    .long image_base + 0x1348cf  // 1: logical OR
    .long image_base + 0x134920  // 2: logical AND
    .long image_base + 0x134971  // 3: bitwise OR
    .long image_base + 0x134997  // 4: bitwise XOR
    .long image_base + 0x1349bd  // 5: bitwise AND
    .long image_base + 0x1349e3  // 6: equality
    .long image_base + 0x134a55  // 7: relational
    .long image_base + 0x134bcd  // 8: shift
    .long image_base + 0x134c32  // 9: additive
    .long image_base + 0x134c78  // 10: multiplicative

// cp_next_ at 0x1355a0, dispatch at 0x1355e0.
// Identifier and digit classification precedes this dispatch.
.balign 4
c_token_targets:  // 0x135c94
    case_target c_token_targets, c_token_end_input, 0x135adc
    case_target c_token_targets, c_token_whitespace, 0x135604
    case_target c_token_targets, c_token_newline, 0x1355e7
    case_target c_token_targets, c_token_bang, 0x13587d
    case_target c_token_targets, c_token_quote, 0x13577b
    case_target c_token_targets, c_token_parameter, 0x135a15
    case_target c_token_targets, c_token_ampersand, 0x1357db
    case_target c_token_targets, c_token_minus, 0x1359c4
    case_target c_token_targets, c_token_slash, 0x135610
    case_target c_token_targets, c_token_less, 0x1358ce
    case_target c_token_targets, c_token_equal, 0x13582c
    case_target c_token_targets, c_token_greater, 0x135949
    case_target c_token_targets, c_token_pipe, 0x13578a
    case_target c_token_targets, c_token_single_char, 0x135ae7
c_token_indices:  // 0x135ccc
    .byte c_token_end_input                       // NUL
    .fill 8, 1, c_token_single_char               // 0x1 through 0x8
    .byte c_token_whitespace                      // TAB
    .byte c_token_newline                         // LF
    .fill 2, 1, c_token_whitespace                // VT through FF
    .byte c_token_newline                         // CR
    .fill 18, 1, c_token_single_char              // 0xe through 0x1f
    .byte c_token_whitespace                      // space
    .byte c_token_bang                            // '!'
    .byte c_token_quote                           // '"'
    .byte c_token_single_char                     // '#'
    .byte c_token_parameter                       // '$'
    .byte c_token_single_char                     // '%'
    .byte c_token_ampersand                       // '&'
    .byte c_token_quote                           // single quote
    .fill 5, 1, c_token_single_char               // '(' through ','
    .byte c_token_minus                           // '-'
    .byte c_token_single_char                     // '.'
    .byte c_token_slash                           // '/'
    .fill 12, 1, c_token_single_char              // '0' through ';'
    .byte c_token_less                            // '<'
    .byte c_token_equal                           // '='
    .byte c_token_greater                         // '>'
    .fill 61, 1, c_token_single_char              // '?' through '{'
    .byte c_token_pipe                            // '|'

// cp_push_type at 0x135ed0, dispatch at 0x135efe.
.balign 4
decl_type_targets:  // 0x135ffc
    .long image_base + 0x135f05  // 1: CT_STRUCT
    .long image_base + 0x135fd5  // 2: CT_PTR
    .long image_base + 0x135f6b  // 3: CT_ARRAY
    .long image_base + 0x135fd5  // 4: CT_VOID
    .long image_base + 0x135f05  // 5: CT_ENUM
    .long image_base + 0x135fb7  // 6: CT_FUNC
    .long image_base + 0x135fd5  // 7: CT_TYPEDEF
    .long image_base + 0x135f33  // 8: CT_ATTRIB

// cp_string at 0x136020, dispatch at 0x136089.
.balign 4
c_escape_targets:  // 0x136294
    case_target c_escape_targets, c_escape_end_input, 0x136279
    case_target c_escape_targets, c_escape_bell, 0x136090
    case_target c_escape_targets, c_escape_backspace, 0x1360e2
    case_target c_escape_targets, c_escape_escape, 0x13610c
    case_target c_escape_targets, c_escape_form_feed, 0x1360e9
    case_target c_escape_targets, c_escape_newline, 0x1360f0
    case_target c_escape_targets, c_escape_carriage_return, 0x1360f7
    case_target c_escape_targets, c_escape_tab, 0x1360fe
    case_target c_escape_targets, c_escape_vertical_tab, 0x136105
    case_target c_escape_targets, c_escape_hex, 0x136113
    case_target c_escape_targets, c_escape_octal_or_literal, 0x136160
c_escape_indices:  // 0x1362c0
    .byte c_escape_end_input                      // NUL
    .fill 96, 1, c_escape_octal_or_literal        // 0x1 through '`'
    .byte c_escape_bell                           // 'a'
    .byte c_escape_backspace                      // 'b'
    .fill 2, 1, c_escape_octal_or_literal         // 'c' through 'd'
    .byte c_escape_escape                         // 'e'
    .byte c_escape_form_feed                      // 'f'
    .fill 7, 1, c_escape_octal_or_literal         // 'g' through 'm'
    .byte c_escape_newline                        // 'n'
    .fill 3, 1, c_escape_octal_or_literal         // 'o' through 'q'
    .byte c_escape_carriage_return                // 'r'
    .byte c_escape_octal_or_literal               // 's'
    .byte c_escape_tab                            // 't'
    .byte c_escape_octal_or_literal               // 'u'
    .byte c_escape_vertical_tab                   // 'v'
    .byte c_escape_octal_or_literal               // 'w'
    .byte c_escape_hex                            // 'x'
