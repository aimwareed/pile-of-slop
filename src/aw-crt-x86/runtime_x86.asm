; MSVC assembler entry for the common Intel-syntax instruction bodies.
.386
_TEXT SEGMENT PARA PUBLIC USE32 'CODE'
ALIGN_ENTRY MACRO
    ALIGN 16
ENDM

PUBLIC __chkstk
PUBLIC __alloca_probe
PUBLIC __allmul
PUBLIC __allshl
PUBLIC __aullshr
PUBLIC __alldiv
PUBLIC __allrem
PUBLIC __allshr
PUBLIC __aulldiv
PUBLIC __aullrem

include aw-crt-x86/runtime_x86.inc
_TEXT ENDS
END
