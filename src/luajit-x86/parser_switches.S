// Fixed-layout x86 tables from lib_string.obj, lj_lex.obj and lj_parse.obj.
// The C implementations are in third_party/luajit/src. Input numbers use
// the token and opcode values from lj_lex.h and lj_bc.h.
.section .luapars,"dr"
.set image_base, 0x10000000

.macro case_target table, selector, rva
    .set \selector, (. - \table) / 4
    .long image_base + \rva
.endm

// add_value at 0x115440, dispatch at 0x11546d.
.balign 4
replacement_type_targets:  // 0x1155dc
    .long image_base + 0x115474  // number
    .long image_base + 0x115474  // string
    .long image_base + 0x115561  // table
    .long image_base + 0x115543  // function

// match at 0x115780, dispatch at 0x1157b6.
.balign 4
pattern_item_targets:  // 0x115ba8
    case_target pattern_item_targets, pattern_item_end_pattern, 0x11592f
    case_target pattern_item_targets, pattern_item_end_anchor, 0x11593a
    case_target pattern_item_targets, pattern_item_escaped, 0x1157bd
    case_target pattern_item_targets, pattern_item_start_capture, 0x115a0e
    case_target pattern_item_targets, pattern_item_end_capture, 0x115a3d
    case_target pattern_item_targets, pattern_item_item, 0x115944
pattern_item_indices:  // 0x115bc0
    .byte pattern_item_end_pattern                  // NUL
    .fill 35, 1, pattern_item_item                  // 0x1 through '#'
    .byte pattern_item_end_anchor                   // '$'
    .byte pattern_item_escaped                      // '%'
    .fill 2, 1, pattern_item_item                   // '&' through single quote
    .byte pattern_item_start_capture                // '('
    .byte pattern_item_end_capture                  // ')'

// match at 0x115780, dispatch at 0x1159bb.
.balign 4
pattern_suffix_targets:  // 0x115bec
    case_target pattern_suffix_targets, pattern_suffix_zero_or_more, 0x115a9d
    case_target pattern_suffix_targets, pattern_suffix_one_or_more, 0x115ab4
    case_target pattern_suffix_targets, pattern_suffix_shortest, 0x115ad6
    case_target pattern_suffix_targets, pattern_suffix_optional, 0x1159c2
    case_target pattern_suffix_targets, pattern_suffix_once, 0x1159e8
pattern_suffix_indices:  // 0x115c00
    .byte pattern_suffix_zero_or_more               // '*'
    .byte pattern_suffix_one_or_more                // '+'
    .byte pattern_suffix_once                       // ','
    .byte pattern_suffix_shortest                   // '-'
    .fill 17, 1, pattern_suffix_once                // '.' through '>'
    .byte pattern_suffix_optional                   // '?'

// lex_longstring at 0x124d10, dispatch at 0x124d8b.
.balign 4
long_string_targets:  // 0x124ed0
    case_target long_string_targets, long_string_unfinished, 0x124eb3
    case_target long_string_targets, long_string_newline, 0x124de0
    case_target long_string_targets, long_string_closing_bracket, 0x124d92
    case_target long_string_targets, long_string_save_char, 0x124e21
long_string_indices:  // 0x124ee0
    .byte long_string_unfinished                    // LEX_EOF
    .fill 10, 1, long_string_save_char              // NUL through TAB
    .byte long_string_newline                       // LF
    .fill 2, 1, long_string_save_char               // VT through FF
    .byte long_string_newline                       // CR
    .fill 79, 1, long_string_save_char              // 0xe through backslash
    .byte long_string_closing_bracket               // ']'

// lex_scan at 0x125240, dispatch at 0x125286.
.balign 4
token_start_targets:  // 0x1257ec
    case_target token_start_targets, token_start_end_input, 0x1256e2
    case_target token_start_targets, token_start_whitespace, 0x1252a1
    case_target token_start_targets, token_start_newline, 0x12528d
    case_target token_start_targets, token_start_quoted, 0x125601
    case_target token_start_targets, token_start_minus, 0x1252d1
    case_target token_start_targets, token_start_dot, 0x125618
    case_target token_start_targets, token_start_colon, 0x12559b
    case_target token_start_targets, token_start_less, 0x125469
    case_target token_start_targets, token_start_equal, 0x125403
    case_target token_start_targets, token_start_greater, 0x1254cf
    case_target token_start_targets, token_start_bracket, 0x1253cb
    case_target token_start_targets, token_start_tilde, 0x125535
    case_target token_start_targets, token_start_single_char, 0x1256ec
token_start_indices:  // 0x125820
    .byte token_start_end_input                     // LEX_EOF
    .fill 9, 1, token_start_single_char             // NUL through 0x8
    .byte token_start_whitespace                    // TAB
    .byte token_start_newline                       // LF
    .fill 2, 1, token_start_whitespace              // VT through FF
    .byte token_start_newline                       // CR
    .fill 18, 1, token_start_single_char            // 0xe through 0x1f
    .byte token_start_whitespace                    // SPACE
    .byte token_start_single_char                   // '!'
    .byte token_start_quoted                        // double quote
    .fill 4, 1, token_start_single_char             // '#' through '&'
    .byte token_start_quoted                        // single quote
    .fill 5, 1, token_start_single_char             // '(' through ','
    .byte token_start_minus                         // '-'
    .byte token_start_dot                           // '.'
    .fill 11, 1, token_start_single_char            // '/' through '9'
    .byte token_start_colon                         // ':'
    .byte token_start_single_char                   // ';'
    .byte token_start_less                          // '<'
    .byte token_start_equal                         // '='
    .byte token_start_greater                       // '>'
    .fill 28, 1, token_start_single_char            // '?' through 'Z'
    .byte token_start_bracket                       // '['
    .fill 34, 1, token_start_single_char            // backslash through '}'
    .byte token_start_tilde                         // '~'

// lex_string at 0x125920, dispatch at 0x125993.
.balign 4
quoted_char_targets:  // 0x125ebc
    case_target quoted_char_targets, quoted_char_unfinished_eof, 0x125e9b
    case_target quoted_char_targets, quoted_char_unfinished_line, 0x125eab
    case_target quoted_char_targets, quoted_char_escape, 0x12599a
    case_target quoted_char_targets, quoted_char_save_char, 0x125dcf
quoted_char_indices:  // 0x125ecc
    .byte quoted_char_unfinished_eof                // LEX_EOF
    .fill 10, 1, quoted_char_save_char              // NUL through TAB
    .byte quoted_char_unfinished_line               // LF
    .fill 2, 1, quoted_char_save_char               // VT through FF
    .byte quoted_char_unfinished_line               // CR
    .fill 78, 1, quoted_char_save_char              // 0xe through '['
    .byte quoted_char_escape                        // backslash

// lex_string at 0x125920, dispatch at 0x1259cc.
.balign 4
escape_targets:  // 0x125f2c
    case_target escape_targets, escape_end_input, 0x125e12
    case_target escape_targets, escape_newline, 0x125cd9
    case_target escape_targets, escape_literal, 0x1259d8
    case_target escape_targets, escape_bell, 0x1259d3
    case_target escape_targets, escape_backspace, 0x125a14
    case_target escape_targets, escape_formfeed, 0x125a1b
    case_target escape_targets, escape_linefeed, 0x125a22
    case_target escape_targets, escape_carriage_return, 0x125a29
    case_target escape_targets, escape_tab, 0x125a30
    case_target escape_targets, escape_unicode, 0x125ac1
    case_target escape_targets, escape_vertical_tab, 0x125a37
    case_target escape_targets, escape_hex, 0x125a3e
    case_target escape_targets, escape_skip_space, 0x125c65
    case_target escape_targets, escape_decimal_or_error, 0x125d0c
escape_indices:  // 0x125f64
    .byte escape_end_input                          // LEX_EOF
    .fill 10, 1, escape_decimal_or_error            // NUL through TAB
    .byte escape_newline                            // LF
    .fill 2, 1, escape_decimal_or_error             // VT through FF
    .byte escape_newline                            // CR
    .fill 20, 1, escape_decimal_or_error            // 0xe through '!'
    .byte escape_literal                            // double quote
    .fill 4, 1, escape_decimal_or_error             // '#' through '&'
    .byte escape_literal                            // single quote
    .fill 52, 1, escape_decimal_or_error            // '(' through '['
    .byte escape_literal                            // backslash
    .fill 4, 1, escape_decimal_or_error             // ']' through '`'
    .byte escape_bell                               // 'a'
    .byte escape_backspace                          // 'b'
    .fill 3, 1, escape_decimal_or_error             // 'c' through 'e'
    .byte escape_formfeed                           // 'f'
    .fill 7, 1, escape_decimal_or_error             // 'g' through 'm'
    .byte escape_linefeed                           // 'n'
    .fill 3, 1, escape_decimal_or_error             // 'o' through 'q'
    .byte escape_carriage_return                    // 'r'
    .byte escape_decimal_or_error                   // 's'
    .byte escape_tab                                // 't'
    .byte escape_unicode                            // 'u'
    .byte escape_vertical_tab                       // 'v'
    .byte escape_decimal_or_error                   // 'w'
    .byte escape_hex                                // 'x'
    .byte escape_decimal_or_error                   // 'y'
    .byte escape_skip_space                         // 'z'

// bcemit_comp at 0x129730, dispatch at 0x129859.
.balign 4
comparison_constant_targets:  // 0x129960
    .long image_base + 0x129860  // VKNIL
    .long image_base + 0x129860  // VKFALSE
    .long image_base + 0x129860  // VKTRUE
    .long image_base + 0x129878  // VKSTR
    .long image_base + 0x129899  // VKNUM

// expr_binop at 0x12a170, dispatch at 0x12a1b8.
.balign 4
binary_operator_targets:  // 0x12a590
    case_target binary_operator_targets, binary_operator_modulo, 0x12a1d8
    case_target binary_operator_targets, binary_operator_multiply, 0x12a1ca
    case_target binary_operator_targets, binary_operator_add, 0x12a1bf
    case_target binary_operator_targets, binary_operator_subtract, 0x12a1c3
    case_target binary_operator_targets, binary_operator_divide, 0x12a1d1
    case_target binary_operator_targets, binary_operator_less, 0x12a1fb
    case_target binary_operator_targets, binary_operator_greater, 0x12a209
    case_target binary_operator_targets, binary_operator_power, 0x12a1df
    case_target binary_operator_targets, binary_operator_logical_and, 0x12a217
    case_target binary_operator_targets, binary_operator_logical_or, 0x12a21e
    case_target binary_operator_targets, binary_operator_concatenate, 0x12a1e6
    case_target binary_operator_targets, binary_operator_equal, 0x12a1f4
    case_target binary_operator_targets, binary_operator_less_equal, 0x12a210
    case_target binary_operator_targets, binary_operator_greater_equal, 0x12a202
    case_target binary_operator_targets, binary_operator_not_equal, 0x12a1ed
    case_target binary_operator_targets, binary_operator_no_operator, 0x12a562
binary_operator_indices:  // 0x12a5d0
    .byte binary_operator_modulo                    // '%'
    .fill 4, 1, binary_operator_no_operator         // '&' through ')'
    .byte binary_operator_multiply                  // '*'
    .byte binary_operator_add                       // '+'
    .byte binary_operator_no_operator               // ','
    .byte binary_operator_subtract                  // '-'
    .byte binary_operator_no_operator               // '.'
    .byte binary_operator_divide                    // '/'
    .fill 12, 1, binary_operator_no_operator        // '0' through ';'
    .byte binary_operator_less                      // '<'
    .byte binary_operator_no_operator               // '='
    .byte binary_operator_greater                   // '>'
    .fill 31, 1, binary_operator_no_operator        // '?' through ']'
    .byte binary_operator_power                     // '^'
    .fill 162, 1, binary_operator_no_operator       // '_' through 0x100
    .byte binary_operator_logical_and               // TK_and
    .fill 14, 1, binary_operator_no_operator        // TK_break through TK_not
    .byte binary_operator_logical_or                // TK_or
    .fill 6, 1, binary_operator_no_operator         // TK_repeat through TK_while
    .byte binary_operator_concatenate               // TK_concat
    .byte binary_operator_no_operator               // TK_dots
    .byte binary_operator_equal                     // TK_eq
    .byte binary_operator_less_equal                // TK_ge
    .byte binary_operator_greater_equal             // TK_le
    .byte binary_operator_not_equal                 // TK_ne

// expr_unop at 0x12b7c0, dispatch at 0x12b822.
.balign 4
simple_expression_targets:  // 0x12b9c4
    case_target simple_expression_targets, simple_expression_table_constructor, 0x12b97b
    case_target simple_expression_targets, simple_expression_false_literal, 0x12b8f1
    case_target simple_expression_targets, simple_expression_function_literal, 0x12b98c
    case_target simple_expression_targets, simple_expression_nil_literal, 0x12b899
    case_target simple_expression_targets, simple_expression_true_literal, 0x12b8c5
    case_target simple_expression_targets, simple_expression_vararg, 0x12b91d
    case_target simple_expression_targets, simple_expression_number_literal, 0x12b829
    case_target simple_expression_targets, simple_expression_string_literal, 0x12b868
    case_target simple_expression_targets, simple_expression_primary, 0x12b9a8
simple_expression_indices:  // 0x12b9e8
    .byte simple_expression_table_constructor       // '{'
    .fill 139, 1, simple_expression_primary         // '|' through TK_end
    .byte simple_expression_false_literal           // TK_false
    .byte simple_expression_primary                 // TK_for
    .byte simple_expression_function_literal        // TK_function
    .fill 4, 1, simple_expression_primary           // TK_goto through TK_local
    .byte simple_expression_nil_literal             // TK_nil
    .fill 5, 1, simple_expression_primary           // TK_not through TK_then
    .byte simple_expression_true_literal            // TK_true
    .fill 3, 1, simple_expression_primary           // TK_until through TK_concat
    .byte simple_expression_vararg                  // TK_dots
    .fill 5, 1, simple_expression_primary           // TK_eq through TK_label
    .byte simple_expression_number_literal          // TK_number
    .byte simple_expression_primary                 // TK_name
    .byte simple_expression_string_literal          // TK_string

// fs_finish at 0x12ba90, dispatch at 0x12bace.
.balign 4
final_opcode_targets:  // 0x12bdc4
    case_target final_opcode_targets, final_opcode_already_returns, 0x12bafa
    case_target final_opcode_targets, final_opcode_append_return, 0x12bad5
final_opcode_indices:  // 0x12bdcc
    .fill 2, 1, final_opcode_already_returns        // BC_CALLMT through BC_CALLT
    .fill 4, 1, final_opcode_append_return          // BC_ITERC through BC_ISNEXT
    .fill 4, 1, final_opcode_already_returns        // BC_RETM through BC_RET1

// fs_finish at 0x12ba90, dispatch at 0x12bb38.
.balign 4
return_fixup_targets:  // 0x12bdd8
    case_target return_fixup_targets, return_fixup_stop_at_function, 0x12bb7c
    case_target return_fixup_targets, return_fixup_rewrite_return, 0x12bb3f
    case_target return_fixup_targets, return_fixup_next_instruction, 0x12bb77
return_fixup_indices:  // 0x12bde4
    .byte return_fixup_stop_at_function             // BC_FNEW
    .fill 15, 1, return_fixup_next_instruction      // BC_TNEW through BC_CALL
    .fill 2, 1, return_fixup_rewrite_return         // BC_CALLMT through BC_CALLT
    .fill 4, 1, return_fixup_next_instruction       // BC_ITERC through BC_ISNEXT
    .fill 4, 1, return_fixup_rewrite_return         // BC_RETM through BC_RET1

// parse_chunk at 0x12cfa0, dispatch at 0x12cfc8.
.balign 4
chunk_token_targets:  // 0x12d008
    case_target chunk_token_targets, chunk_token_end_chunk, 0x12cff5
    case_target chunk_token_targets, chunk_token_next_statement, 0x12cfcf
chunk_token_indices:  // 0x12d010
    .fill 3, 1, chunk_token_end_chunk               // TK_else through TK_end
    .fill 14, 1, chunk_token_next_statement         // TK_false through TK_true
    .byte chunk_token_end_chunk                     // TK_until
    .fill 11, 1, chunk_token_next_statement         // TK_while through TK_string
    .byte chunk_token_end_chunk                     // TK_eof

// parse_label at 0x12daa0, dispatch at 0x12db89.
.balign 4
label_follower_targets:  // 0x12dbf0
    case_target label_follower_targets, label_follower_block_end, 0x12db90
    case_target label_follower_targets, label_follower_other_token, 0x12dba9
label_follower_indices:  // 0x12dbf8
    .fill 3, 1, label_follower_block_end            // TK_else through TK_end
    .fill 14, 1, label_follower_other_token         // TK_false through TK_true
    .byte label_follower_block_end                  // TK_until
    .fill 11, 1, label_follower_other_token         // TK_while through TK_string
    .byte label_follower_block_end                  // TK_eof

// parse_stmt at 0x12e1e0, dispatch at 0x12e20d.
.balign 4
statement_targets:  // 0x12e6a0
    case_target statement_targets, statement_break_stmt, 0x12e51e
    case_target statement_targets, statement_do_stmt, 0x12e238
    case_target statement_targets, statement_for_stmt, 0x12e260
    case_target statement_targets, statement_function_stmt, 0x12e336
    case_target statement_targets, statement_goto_stmt, 0x12e549
    case_target statement_targets, statement_if_stmt, 0x12e214
    case_target statement_targets, statement_local_stmt, 0x12e3ef
    case_target statement_targets, statement_repeat_stmt, 0x12e324
    case_target statement_targets, statement_return_stmt, 0x12e406
    case_target statement_targets, statement_while_stmt, 0x12e226
    case_target statement_targets, statement_label_stmt, 0x12e538
    case_target statement_targets, statement_call_or_assignment, 0x12e5fa
statement_indices:  // 0x12e6d0
    .byte statement_break_stmt                      // TK_break
    .byte statement_do_stmt                         // TK_do
    .fill 4, 1, statement_call_or_assignment        // TK_else through TK_false
    .byte statement_for_stmt                        // TK_for
    .byte statement_function_stmt                   // TK_function
    .byte statement_goto_stmt                       // TK_goto
    .byte statement_if_stmt                         // TK_if
    .byte statement_call_or_assignment              // TK_in
    .byte statement_local_stmt                      // TK_local
    .fill 3, 1, statement_call_or_assignment        // TK_nil through TK_or
    .byte statement_repeat_stmt                     // TK_repeat
    .byte statement_return_stmt                     // TK_return
    .fill 3, 1, statement_call_or_assignment        // TK_then through TK_until
    .byte statement_while_stmt                      // TK_while
    .fill 6, 1, statement_call_or_assignment        // TK_concat through TK_ne
    .byte statement_label_stmt                      // TK_label

// parse_stmt at 0x12e1e0, dispatch at 0x12e42e.
.balign 4
return_follower_targets:  // 0x12e6ec
    case_target return_follower_targets, return_follower_block_end, 0x12e4ec
    case_target return_follower_targets, return_follower_other_token, 0x12e435
return_follower_indices:  // 0x12e6f4
    .fill 3, 1, return_follower_block_end           // TK_else through TK_end
    .fill 14, 1, return_follower_other_token        // TK_false through TK_true
    .byte return_follower_block_end                 // TK_until
    .fill 11, 1, return_follower_other_token        // TK_while through TK_string
    .byte return_follower_block_end                 // TK_eof
