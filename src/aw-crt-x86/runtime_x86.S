// x86 compiler support. Shift counts arrive in CL, 64-bit results leave in EDX:EAX.
.text
.intel_syntax noprefix
.macro ALIGN_ENTRY
    .p2align 4
.endm

.globl __chkstk
.globl __alloca_probe
.globl __allmul
.globl __allshl
.globl __aullshr
.globl __alldiv
.globl __allrem
.globl __allshr
.globl __aulldiv
.globl __aullrem

#include "runtime_x86.inc"
