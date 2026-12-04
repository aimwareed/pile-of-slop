// PE32 headers retained by the IDA PE loader and the file's CodeView debug section.
// .pe_hdr begins at the PE signature, at file offset 0xf0.
.set image_stamp, 0x63f90897
.set debug_rva,   0x2a2000
.set debug_file,  0x29c000

.section .pe_hdr,"dr"
    .ascii "PE\0\0"
    .short 0x014c, (.Lsections_end - .Lsections) / 40
    .long image_stamp, 0, 0
    .short .Lsections - .Loptional, 0x2122

.Loptional:
    .short 0x10b
    .byte 14, 35                    // Linker version
    .long 0x1bee00, 0xdea00, 0       // Code, initialized data, uninitialized data
    .long 0x30550, 0x1000, 0x1c3000 // Entry point, code base, data base
    .long 0x10000000, 0x1000, 0x200 // Image base, section and file alignment
    .short 6, 0, 0, 0, 6, 0         // OS, image and subsystem versions
    .long 0, 0x2a3000, 0x400, 0     // Win32 version, image size, headers size, checksum
    .short 2, 0x0140                // Windows GUI, dynamic base and NX compatible
    .long 0x100000, 0x1000          // Stack reserve and commit
    .long 0x100000, 0x1000          // Heap reserve and commit
    .long 0, (.Lsections - .Ldirectories) / 8
.Ldirectories:
    .long 0, 0                      // Export
    .long 0x2912fc, 140             // Import
    .zero 3 * 8                     // Resource, exception, security
    .long 0x297000, 0xa21c          // Base relocations
    .long debug_rva, .Lcv - .Ldebug
    .zero 5 * 8                     // Architecture through bound import
    .long 0x1c3000, 640             // Import address table
    .zero 3 * 8                     // Delay import, CLR, reserved

// One IMAGE_SECTION_HEADER for each section, in original linker order.
.macro pe_section name, vsize, rva, rawsize, file, flags
1:  .ascii "\name"
    .zero 8 - (. - 1b)
    .long \vsize, \rva, \rawsize, \file
    .long 0, 0                      // Relocations and line numbers
    .short 0, 0
    .long \flags
.endm
.Lsections:
    pe_section .text,  0x18c14a, 0x001000, 0x18c200, 0x000400, 0x60000020
    pe_section .init,  0x02023a, 0x18e000, 0x020400, 0x18c600, 0x60000020
    pe_section .prot3, 0x010316, 0x1af000, 0x010400, 0x1aca00, 0x60000020
    pe_section .prot2, 0x000a2d, 0x1c0000, 0x000c00, 0x1bce00, 0x60000020
    pe_section .prot0, 0x000f41, 0x1c1000, 0x001000, 0x1bda00, 0x60000020
    pe_section .prot1, 0x000766, 0x1c2000, 0x000800, 0x1bea00, 0x60000020
    pe_section .rdata, 0x0cef60, 0x1c3000, 0x0cf000, 0x1bf200, 0x40000040
    pe_section .data,  0x003f3c, 0x292000, 0x003400, 0x28e200, 0xc0000040
    pe_section .ldr,   0x000498, 0x296000, 0x000600, 0x291600, 0xc0000040
    pe_section .reloc, 0x00a21c, 0x297000, 0x00a400, 0x291c00, 0x42000040
    pe_section .shit,  0x001000, 0x2a2000, 0x001000, 0x29c000, 0x40000040
.Lsections_end:

.section .pe_dbg,"dr"
.Ldebug:
    .long 0, image_stamp
    .short 0, 0
    .long 2, .Lcv_end - .Lcv        // IMAGE_DEBUG_TYPE_CODEVIEW
    .long debug_rva + (.Lcv - .Ldebug), debug_file + (.Lcv - .Ldebug)
.Lcv:
    .ascii "RSDS"
    .long 0xdebabf75
    .short 0xcb5d, 0xaa46
    .byte 0xa7, 0x92, 0xd6, 0xbf, 0x13, 0x5c, 0x9a, 0x1f
    .long 1                         // PDB age
    .asciz "C:\\Users\\cafeed28\\Reverse\\aw-v5.1.13\\csgo-x86.debug.pdb"
.Lcv_end:
    .zero 0x1000 - (. - .Ldebug)
