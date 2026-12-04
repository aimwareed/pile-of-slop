// Original x86 case tables for the graphics codecs and color converter.
// Target words use the preferred PE image base. The labels identify the
// individual ranges recorded in meta/function_fragments.tsv.
.section .gfxtbl,"dr"
.set image_base, 0x10000000

// A..V and a..v have identical selectors. W through the backtick all take
// the fallback in both path switches. Z/z are handled outside the path table.
.macro svg_letters a, c, h, l, m, q, s, t, v, fallback
    .byte \a, \fallback, \c
    .fill 4, 1, \fallback       // D..G
    .byte \h
    .fill 3, 1, \fallback       // I..K
    .byte \l, \m
    .fill 3, 1, \fallback       // N..P
    .byte \q, \fallback, \s, \t, \fallback, \v
.endm

.macro svg_selectors a, c, h, l, m, q, s, t, v, fallback
    svg_letters \a, \c, \h, \l, \m, \q, \s, \t, \v, \fallback
    .fill 10, 1, \fallback
    svg_letters \a, \c, \h, \l, \m, \q, \s, \t, \v, \fallback
.endm

// nsvg__convertToPixels at 0x165f50, dispatch at 0x165f6b.
.balign 4
svg_unit_targets:  // 0x16600c
    .long image_base + 0x166004  // user
    .long image_base + 0x166004  // px
    .long image_base + 0x165f72  // pt
    .long image_base + 0x165f83  // pc
    .long image_base + 0x165f94  // mm
    .long image_base + 0x165fa5  // cm
    .long image_base + 0x165fb6  // inches
    .long image_base + 0x165fdf  // percent
    .long image_base + 0x165fc1  // em
    .long image_base + 0x165fcd  // ex

// nsvg__getArgsPerElement at 0x1682e0, dispatch at 0x1682f4.
.balign 4
svg_arg_targets:  // 0x16831c
    .long image_base + 0x168313  // seven
    .long image_base + 0x16830d  // six
    .long image_base + 0x1682fb  // one
    .long image_base + 0x168301  // two
    .long image_base + 0x168307  // four
    .long image_base + 0x168319  // zero
svg_arg_indices:  // 0x168334
    svg_selectors 0, 1, 2, 3, 3, 4, 4, 3, 2, 5

// nsvg__parsePath at 0x16b7d0, dispatch at 0x16b940.
.balign 4
svg_path_targets:  // 0x16c198
    .long image_base + 0x16c003  // arc
    .long image_base + 0x16bb5d  // cubic
    .long image_base + 0x16ba99  // horizontal
    .long image_base + 0x16ba1c  // line
    .long image_base + 0x16b947  // move
    .long image_base + 0x16bd97  // quadratic
    .long image_base + 0x16bc5c  // smooth cubic
    .long image_base + 0x16bed3  // smooth quadratic
    .long image_base + 0x16bafb  // vertical
    .long image_base + 0x16c04d  // other
svg_path_indices:  // 0x16c1c0
    svg_selectors 0, 1, 2, 3, 4, 5, 6, 7, 8, 9

// Jpeg::Decoder::_Decode at 0x171df0, dispatch at 0x171e98.
.balign 4
jpeg_marker_targets:  // 0x17208c
    .long image_base + 0x171e9f  // baseline frame
    .long image_base + 0x171eab  // huffman table
    .long image_base + 0x171fe7  // start scan
    .long image_base + 0x171eb7  // quantization table
    .long image_base + 0x171f98  // restart interval
    .long image_base + 0x171ff0  // comment
    .long image_base + 0x171ff9  // check app marker
jpeg_marker_indices:  // 0x1720a8
    .byte 0  // 0xc0, baseline frame
    .fill 3, 1, 6  // 0xc1..0xc3, check app marker
    .byte 1  // 0xc4, huffman table
    .fill 21, 1, 6  // 0xc5..0xd9, check app marker
    .byte 2  // 0xda, start scan
    .byte 3  // 0xdb, quantization table
    .byte 6  // 0xdc, check app marker
    .byte 4  // 0xdd, restart interval
    .fill 32, 1, 6  // 0xde..0xfd, check app marker
    .byte 5  // 0xfe, comment

// picoDecodePNG / PNG::unFilterScanline at 0x177ed0, dispatch at 0x177ef6.
.balign 4
png_filter_targets:  // 0x178380
    .long image_base + 0x177efd  // none
    .long image_base + 0x177f28  // sub
    .long image_base + 0x177f6e  // up
    .long image_base + 0x178108  // average
    .long image_base + 0x1781bc  // paeth

// hsv2rgb at 0x1783a0, dispatch at 0x17843b.
.balign 4
hsv_sector_targets:  // 0x178498
    .long image_base + 0x178442  // red to yellow
    .long image_base + 0x178448  // yellow to green
    .long image_base + 0x178454  // green to cyan
    .long image_base + 0x178460  // cyan to blue
    .long image_base + 0x17846c  // blue to magenta

// BitsPerPixel at 0x17b8b0, dispatch at 0x17b8cd.
.balign 4
dds_bpp_targets:  // 0x17b980
    .long image_base + 0x17b8e6  // bpp24
    .long image_base + 0x17b8e0  // bpp32
    .long image_base + 0x17b977  // bpp16
    .long image_base + 0x17b958  // bpp8
    .long image_base + 0x17b8da  // bpp64
    .long image_base + 0x17b8d4  // bpp128
    .long image_base + 0x17b8ec  // bpp1
    .long image_base + 0x17b932  // unknown
dds_bpp_indices:  // 0x17b9a0
    .set bpp24, 0
    .set bpp32, 1
    .set bpp16, 2
    .set bpp8, 3
    .set bpp64, 4
    .set bpp128, 5
    .set bpp1, 6
    .set unknown, 7
    .byte bpp24, bpp32, bpp32, bpp16, bpp16, bpp16, bpp16, bpp8  // formats 20..27
    .byte bpp8, bpp16, bpp16, bpp32, bpp32, bpp32, bpp32, bpp32  // formats 28..35
    .byte bpp64, unknown, unknown, unknown, bpp8, bpp8, unknown, unknown  // formats 36..43
    .byte unknown, unknown, unknown, unknown, unknown, unknown, bpp8, bpp16  // formats 44..51
    .byte bpp8, unknown, unknown, unknown, unknown, unknown, unknown, unknown  // formats 52..59
    .byte bpp16, bpp16, bpp32, bpp32, bpp32, unknown, unknown, bpp32  // formats 60..67
    .byte unknown, unknown, bpp16, bpp32, unknown, bpp16, unknown, bpp32  // formats 68..75
    .byte unknown, bpp32, unknown, bpp32, bpp16, bpp16, bpp32, bpp32  // formats 76..83
    .byte bpp32, bpp8, unknown, unknown, unknown, unknown, unknown, unknown  // formats 84..91
    .byte unknown, unknown, unknown, unknown, unknown, unknown, unknown, unknown  // formats 92..99
    .byte unknown, bpp16, bpp32, unknown, unknown, unknown, unknown, unknown  // formats 100..107
    .byte unknown, unknown, bpp64, bpp16, bpp32, bpp64, bpp32, bpp64  // formats 108..115
    .byte bpp128, bpp16, bpp1  // formats 116..118

// GetD3D9Format at 0x17c470, dispatch at 0x17c496.
.balign 4
dds_rgb_targets:  // 0x17ca50
    .long image_base + 0x17c73c  // rgb8
    .long image_base + 0x17c623  // rgb16
    .long image_base + 0x17c5eb  // rgb24
    .long image_base + 0x17c49d  // rgb32
    .long image_base + 0x17c714  // unknown
dds_rgb_indices:  // 0x17ca64
    .byte 0  // 0x8, rgb8
    .fill 7, 1, 4  // 0x9..0xf, unknown
    .byte 1  // 0x10, rgb16
    .fill 7, 1, 4  // 0x11..0x17, unknown
    .byte 2  // 0x18, rgb24
    .fill 7, 1, 4  // 0x19..0x1f, unknown
    .byte 3  // 0x20, rgb32

// GetD3D9Format at 0x17c470, dispatch at 0x17ca48.
.balign 4
dds_fourcc_targets:  // 0x17ca80
    .long image_base + 0x17c716  // keep format
    .long image_base + 0x17c714  // unknown
dds_fourcc_indices:  // 0x17ca88
    .byte 0  // 0x24, keep format
    .fill 73, 1, 1  // 0x25..0x6d, unknown
    .fill 8, 1, 0  // 0x6e..0x75, keep format
