// Fixed-layout switch data emitted for fmt v9, including template instances
// in the Vector3 and EulerAngles formatters. See third_party/fmt/include/fmt.
.section .fmttbl,"dr"
.set image_base, 0x10000000

.macro float_presentation_indices
    .byte 0          // none
    .fill 6, 1, 8    // dec through bin_upper
    .byte 1          // hexfloat_lower
    .byte 2          // hexfloat_upper
    .byte 3          // exp_lower
    .byte 4          // exp_upper
    .byte 5          // fixed_lower
    .byte 6          // fixed_upper
    .byte 0          // general_lower
    .byte 7          // general_upper
.endm

.macro presentation_letter_indices
    .byte 0          // '?'
    .byte 18         // '@'
    .byte 1          // 'A'
    .byte 2          // 'B'
    .fill 2, 1, 18   // 'C' through 'D'
    .byte 3          // 'E'
    .byte 4          // 'F'
    .byte 5          // 'G'
    .fill 16, 1, 18  // 'H' through 'W'
    .byte 6          // 'X'
    .fill 8, 1, 18   // 'Y' through '`'
    .byte 7          // 'a'
    .byte 8          // 'b'
    .byte 9          // 'c'
    .byte 10         // 'd'
    .byte 11         // 'e'
    .byte 12         // 'f'
    .byte 13         // 'g'
    .fill 7, 1, 18   // 'h' through 'n'
    .byte 14         // 'o'
    .byte 15         // 'p'
    .fill 2, 1, 18   // 'q' through 'r'
    .byte 16         // 's'
    .fill 4, 1, 18   // 't' through 'w'
    .byte 17         // 'x'
.endm

.macro escape_length_indices
    .fill 2, 1, 0    // tab through line feed
    .fill 2, 1, 1    // 0xb through 0xc
    .byte 0          // carriage return
    .fill 20, 1, 1   // 0xe through '!'
    .byte 0          // double quote
    .fill 4, 1, 1    // '#' through '&'
    .byte 0          // single quote
    .fill 52, 1, 1   // '(' through '['
    .byte 0          // backslash
.endm

.macro escape_writer_indices
    .byte 0          // tab
    .byte 1          // line feed
    .fill 2, 1, 4    // 0xb through 0xc
    .byte 2          // carriage return
    .fill 20, 1, 4   // 0xe through '!'
    .byte 3          // double quote
    .fill 4, 1, 4    // '#' through '&'
    .byte 3          // single quote
    .fill 52, 1, 4   // '(' through '['
    .byte 3          // backslash
.endm

.macro integer_presentation_indices
    .fill 2, 1, 0    // none through dec
    .byte 1          // oct
    .fill 2, 1, 2    // hex_lower through hex_upper
    .fill 2, 1, 3    // bin_lower through bin_upper
    .fill 8, 1, 5    // hexfloat_lower through general_upper
    .byte 4          // chr
.endm

// get_dynamic_spec at 0x37cc0, dispatch at 0x37cce.
.balign 4
appender_precision_targets:  // 0x37d6c
    .long image_base + 0x37cd5  // int
    .long image_base + 0x37cf1  // uint
    .long image_base + 0x37cf5  // long_long
    .long image_base + 0x37d1c  // ulong_long
    .rept 11  // int128 through custom
        .long image_base + 0x37d4c
    .endr

// get_dynamic_spec at 0x37db0, dispatch at 0x37dbe.
.balign 4
appender_width_targets:  // 0x37e5c
    .long image_base + 0x37dc5  // int
    .long image_base + 0x37de1  // uint
    .long image_base + 0x37de5  // long_long
    .long image_base + 0x37e0c  // ulong_long
    .rept 11  // int128 through custom
        .long image_base + 0x37e3c
    .endr

// parse_float_type_spec at 0x383b0, dispatch at 0x383e5.
.balign 4
float_type_targets:  // 0x38468
    .long image_base + 0x383f3  // general_lower or none
    .long image_base + 0x3843c  // hexfloat_lower
    .long image_base + 0x38435  // hexfloat_upper
    .long image_base + 0x38406  // exp_lower
    .long image_base + 0x38403  // exp_upper
    .long image_base + 0x3842e  // fixed_lower
    .long image_base + 0x3842b  // fixed_upper
    .long image_base + 0x383ec  // general_upper
    .long image_base + 0x3844c  // invalid type
float_type_indices:  // 0x3848c
    float_presentation_indices

// parse_presentation_type at 0x38c10, dispatch at 0x38c24.
.balign 4
presentation_char_targets:  // 0x38c64
    .long image_base + 0x38c5e  // debug
    .long image_base + 0x38c40  // hexfloat_upper
    .long image_base + 0x38c3a  // bin_upper
    .long image_base + 0x38c46  // exp_upper
    .long image_base + 0x38c4c  // fixed_upper
    .long image_base + 0x38c52  // general_upper
    .long image_base + 0x38c34  // hex_upper
    .long image_base + 0x38c3d  // hexfloat_lower
    .long image_base + 0x38c37  // bin_lower
    .long image_base + 0x38c55  // chr
    .long image_base + 0x38c2b  // dec
    .long image_base + 0x38c43  // exp_lower
    .long image_base + 0x38c49  // fixed_lower
    .long image_base + 0x38c4f  // general_lower
    .long image_base + 0x38c2e  // oct
    .long image_base + 0x38c5b  // pointer
    .long image_base + 0x38c58  // string
    .long image_base + 0x38c31  // hex_lower
    .long image_base + 0x38c61  // none
presentation_char_indices:  // 0x38cb0
    presentation_letter_indices

// visit_format_arg at 0x39110, dispatch at 0x3912b.
.balign 4
arg_formatter_targets:  // 0x39560
    .long image_base + 0x39132  // int
    .long image_base + 0x39191  // uint
    .long image_base + 0x391cd  // long_long
    .long image_base + 0x39252  // ulong_long
    .long image_base + 0x39550  // int128
    .long image_base + 0x39550  // uint128
    .long image_base + 0x39299  // bool
    .long image_base + 0x392bc  // char
    .long image_base + 0x39377  // float
    .long image_base + 0x393ab  // double
    .long image_base + 0x393e1  // long_double
    .long image_base + 0x39417  // cstring
    .long image_base + 0x394be  // string
    .long image_base + 0x3950d  // pointer
    .long image_base + 0x39550  // custom

// visit_format_arg at 0x395a0, dispatch at 0x395bb.
.balign 4
default_arg_formatter_targets:  // 0x39a9c
    .long image_base + 0x395c2  // int
    .long image_base + 0x396b5  // uint
    .long image_base + 0x396d0  // long_long
    .long image_base + 0x396ee  // ulong_long
    .long image_base + 0x39a8c  // int128
    .long image_base + 0x39a8c  // uint128
    .long image_base + 0x3970c  // bool
    .long image_base + 0x39767  // char
    .long image_base + 0x3979d  // float
    .long image_base + 0x39895  // double
    .long image_base + 0x39895  // long_double
    .long image_base + 0x39984  // cstring
    .long image_base + 0x399cf  // string
    .long image_base + 0x399ef  // pointer
    .long image_base + 0x39a38  // custom

// write at 0x39ae0, dispatch at 0x39be8.
.balign 4
appender_string_length_targets:  // 0x39d18
    .long image_base + 0x39c09  // two-character escape
    .long image_base + 0x39c0e  // compute encoded length
appender_string_length_indices:  // 0x39d20
    escape_length_indices

// write_escaped_cp at 0x3acb0, dispatch at 0x3acd0.
.balign 4
appender_escaped_cp_targets:  // 0x3adc0
    .long image_base + 0x3ad15  // tab
    .long image_base + 0x3acd7  // line feed
    .long image_base + 0x3acf6  // carriage return
    .long image_base + 0x3ad34  // quote or backslash
    .long image_base + 0x3ad83  // other code point
appender_escaped_cp_indices:  // 0x3add4
    escape_writer_indices

// write_int at 0x3af60, dispatch at 0x3af89.
.balign 4
uint_presentation_targets:  // 0x3b194
    .long image_base + 0x3af90  // decimal
    .long image_base + 0x3b0e6  // octal
    .long image_base + 0x3afff  // hexadecimal
    .long image_base + 0x3b08e  // binary
    .long image_base + 0x3b158  // character
    .long image_base + 0x3b176  // invalid type
uint_presentation_indices:  // 0x3b1ac
    integer_presentation_indices

// write_int at 0x3b1c0, dispatch at 0x3b1e7.
.balign 4
ulong_long_presentation_targets:  // 0x3b424
    .long image_base + 0x3b1ee  // decimal
    .long image_base + 0x3b366  // octal
    .long image_base + 0x3b259  // hexadecimal
    .long image_base + 0x3b2e9  // binary
    .long image_base + 0x3b3eb  // character
    .long image_base + 0x3b406  // invalid type
ulong_long_presentation_indices:  // 0x3b43c
    integer_presentation_indices

// grisu_gen_digits at 0x472f0, dispatch at 0x47502.
.balign 4
grisu_integral_digits_targets:  // 0x477e0
    .long image_base + 0x47563  // exponent 1
    .long image_base + 0x47559  // exponent 2
    .long image_base + 0x4754f  // exponent 3
    .long image_base + 0x47545  // exponent 4
    .long image_base + 0x4753b  // exponent 5
    .long image_base + 0x47531  // exponent 6
    .long image_base + 0x47527  // exponent 7
    .long image_base + 0x4751d  // exponent 8
    .long image_base + 0x47513  // exponent 9
    .long image_base + 0x47509  // exponent 10

// get_dynamic_spec at 0x103ed0, dispatch at 0x103ede.
.balign 4
string_precision_targets:  // 0x103f7c
    .long image_base + 0x103ee5  // int
    .long image_base + 0x103f01  // uint
    .long image_base + 0x103f05  // long_long
    .long image_base + 0x103f2c  // ulong_long
    .rept 11  // int128 through custom
        .long image_base + 0x103f5c
    .endr

// get_dynamic_spec at 0x103fc0, dispatch at 0x103fce.
.balign 4
string_width_targets:  // 0x10406c
    .long image_base + 0x103fd5  // int
    .long image_base + 0x103ff1  // uint
    .long image_base + 0x103ff5  // long_long
    .long image_base + 0x10401c  // ulong_long
    .rept 11  // int128 through custom
        .long image_base + 0x10404c
    .endr

// write at 0x1040b0, dispatch at 0x1041ba.
.balign 4
string_escape_length_targets:  // 0x10429c
    .long image_base + 0x1041d3  // two-character escape
    .long image_base + 0x1041dc  // compute encoded length
string_escape_length_indices:  // 0x1042a4
    escape_length_indices

// write at 0x104300, dispatch at 0x104508.
.balign 4
vector3_escape_length_targets:  // 0x104758
    .long image_base + 0x104529  // two-character escape
    .long image_base + 0x10452e  // compute encoded length
vector3_escape_length_indices:  // 0x104760
    escape_length_indices

// write_escaped_string at 0x1047c0, dispatch at 0x104876.
.balign 4
escaped_string_targets:  // 0x10491c
    .long image_base + 0x1048a4  // tab
    .long image_base + 0x10488a  // line feed
    .long image_base + 0x104897  // carriage return
    .long image_base + 0x1048a6  // quote or backslash
    .long image_base + 0x1048b1  // other code point
escaped_string_indices:  // 0x104930
    escape_writer_indices

// write at 0x107270, dispatch at 0x107478.
.balign 4
euler_angles_escape_length_targets:  // 0x1076c8
    .long image_base + 0x107499  // two-character escape
    .long image_base + 0x10749e  // compute encoded length
euler_angles_escape_length_indices:  // 0x1076d0
    escape_length_indices

