ALIGN_ENTRY
__alloca_probe:
__chkstk:
    push   ecx
    lea    ecx, [esp + 4]
    sub    ecx, eax
    sbb    eax, eax
    not    eax
    and    ecx, eax
    mov    eax, esp
    and    eax, -4096
probe_page:
    cmp    ecx, eax
    jb     touch_page
    mov    eax, ecx
    pop    ecx
    xchg   eax, esp
    mov    eax, [eax]
    mov    [esp], eax
    ret
touch_page:
    sub    eax, 4096
    test   [eax], eax
    jmp    probe_page

ALIGN_ENTRY
__allmul:
    mov    eax, [esp + 8]
    mov    ecx, [esp + 16]
    or     ecx, eax
    mov    ecx, [esp + 12]
    jnz    multiply_both_halves
    mov    eax, [esp + 4]
    mul    ecx
    ret    16
multiply_both_halves:
    push   ebx
    mul    ecx
    mov    ebx, eax
    mov    eax, [esp + 8]
    mul    dword ptr [esp + 20]
    add    ebx, eax
    mov    eax, [esp + 8]
    mul    ecx
    add    edx, ebx
    pop    ebx
    ret    16

ALIGN_ENTRY
__allshl:
    cmp    cl, 64
    jnb    left_shift_zero
    cmp    cl, 32
    jnb    left_shift_high_word
    shld   edx, eax, cl
    shl    eax, cl
    ret
left_shift_high_word:
    mov    edx, eax
    xor    eax, eax
    and    cl, 31
    shl    edx, cl
    ret
left_shift_zero:
    xor    eax, eax
    xor    edx, edx
    ret

ALIGN_ENTRY
__aullshr:
    cmp    cl, 64
    jnb    unsigned_shift_zero
    cmp    cl, 32
    jnb    unsigned_shift_low_word
    shrd   eax, edx, cl
    shr    edx, cl
    ret
unsigned_shift_low_word:
    mov    eax, edx
    xor    edx, edx
    and    cl, 31
    shr    eax, cl
    ret
unsigned_shift_zero:
    xor    eax, eax
    xor    edx, edx
    ret

ALIGN_ENTRY
__alldiv:
    push   edi
    push   esi
    push   ebx
    xor    edi, edi
    mov    eax, [esp + 20]
    or     eax, eax
    jge    signed_div_abs_divisor
    inc    edi
    mov    edx, [esp + 16]
    neg    eax
    neg    edx
    sbb    eax, 0
    mov    [esp + 20], eax
    mov    [esp + 16], edx
signed_div_abs_divisor:
    mov    eax, [esp + 28]
    or     eax, eax
    jge    signed_div_magnitudes
    inc    edi
    mov    edx, [esp + 24]
    neg    eax
    neg    edx
    sbb    eax, 0
    mov    [esp + 28], eax
    mov    [esp + 24], edx
signed_div_magnitudes:
    or     eax, eax
    jnz    signed_div_wide
    mov    ecx, [esp + 24]
    mov    eax, [esp + 20]
    xor    edx, edx
    div    ecx
    mov    ebx, eax
    mov    eax, [esp + 16]
    div    ecx
    mov    edx, ebx
    jmp    signed_div_apply_sign
signed_div_wide:
    mov    ebx, eax
    mov    ecx, [esp + 24]
    mov    edx, [esp + 20]
    mov    eax, [esp + 16]
signed_div_normalize:
    shr    ebx, 1
    rcr    ecx, 1
    shr    edx, 1
    rcr    eax, 1
    or     ebx, ebx
    jnz    signed_div_normalize
    div    ecx
    mov    esi, eax
    mul    dword ptr [esp + 28]
    mov    ecx, eax
    mov    eax, [esp + 24]
    mul    esi
    add    edx, ecx
    jb     signed_div_correct
    cmp    edx, [esp + 20]
    ja     signed_div_correct
    jb     signed_div_estimate_ready
    cmp    eax, [esp + 16]
    jbe    signed_div_estimate_ready
signed_div_correct:
    dec    esi
signed_div_estimate_ready:
    xor    edx, edx
    mov    eax, esi
signed_div_apply_sign:
    dec    edi
    jnz    signed_div_return
    neg    edx
    neg    eax
    sbb    edx, 0
signed_div_return:
    pop    ebx
    pop    esi
    pop    edi
    ret    16

ALIGN_ENTRY
__allrem:
    push   ebx
    push   edi
    xor    edi, edi
    mov    eax, [esp + 16]
    or     eax, eax
    jge    signed_rem_abs_divisor
    inc    edi
    mov    edx, [esp + 12]
    neg    eax
    neg    edx
    sbb    eax, 0
    mov    [esp + 16], eax
    mov    [esp + 12], edx
signed_rem_abs_divisor:
    mov    eax, [esp + 24]
    or     eax, eax
    jge    signed_rem_magnitudes
    mov    edx, [esp + 20]
    neg    eax
    neg    edx
    sbb    eax, 0
    mov    [esp + 24], eax
    mov    [esp + 20], edx
signed_rem_magnitudes:
    or     eax, eax
    jnz    signed_rem_wide
    mov    ecx, [esp + 20]
    mov    eax, [esp + 16]
    xor    edx, edx
    div    ecx
    mov    eax, [esp + 12]
    div    ecx
    mov    eax, edx
    xor    edx, edx
    dec    edi
    jns    signed_rem_negate
    jmp    signed_rem_return
signed_rem_wide:
    mov    ebx, eax
    mov    ecx, [esp + 20]
    mov    edx, [esp + 16]
    mov    eax, [esp + 12]
signed_rem_normalize:
    shr    ebx, 1
    rcr    ecx, 1
    shr    edx, 1
    rcr    eax, 1
    or     ebx, ebx
    jnz    signed_rem_normalize
    div    ecx
    mov    ecx, eax
    mul    dword ptr [esp + 24]
    xchg   eax, ecx
    mul    dword ptr [esp + 20]
    add    edx, ecx
    jb     signed_rem_correct
    cmp    edx, [esp + 16]
    ja     signed_rem_correct
    jb     signed_rem_subtract
    cmp    eax, [esp + 12]
    jbe    signed_rem_subtract
signed_rem_correct:
    sub    eax, [esp + 20]
    sbb    edx, [esp + 24]
signed_rem_subtract:
    sub    eax, [esp + 12]
    sbb    edx, [esp + 16]
    dec    edi
    jns    signed_rem_return
signed_rem_negate:
    neg    edx
    neg    eax
    sbb    edx, 0
signed_rem_return:
    pop    edi
    pop    ebx
    ret    16

ALIGN_ENTRY
__allshr:
    cmp    cl, 64
    jnb    signed_shift_sign_extend
    cmp    cl, 32
    jnb    signed_shift_low_word
    shrd   eax, edx, cl
    sar    edx, cl
    ret
signed_shift_low_word:
    mov    eax, edx
    sar    edx, 31
    and    cl, 31
    sar    eax, cl
    ret
signed_shift_sign_extend:
    sar    edx, 31
    mov    eax, edx
    ret

ALIGN_ENTRY
__aulldiv:
    push   ebx
    push   esi
    mov    eax, [esp + 24]
    or     eax, eax
    jnz    unsigned_div_wide
    mov    ecx, [esp + 20]
    mov    eax, [esp + 16]
    xor    edx, edx
    div    ecx
    mov    ebx, eax
    mov    eax, [esp + 12]
    div    ecx
    mov    edx, ebx
    jmp    unsigned_div_return
unsigned_div_wide:
    mov    ecx, eax
    mov    ebx, [esp + 20]
    mov    edx, [esp + 16]
    mov    eax, [esp + 12]
unsigned_div_normalize:
    shr    ecx, 1
    rcr    ebx, 1
    shr    edx, 1
    rcr    eax, 1
    or     ecx, ecx
    jnz    unsigned_div_normalize
    div    ebx
    mov    esi, eax
    mul    dword ptr [esp + 24]
    mov    ecx, eax
    mov    eax, [esp + 20]
    mul    esi
    add    edx, ecx
    jb     unsigned_div_correct
    cmp    edx, [esp + 16]
    ja     unsigned_div_correct
    jb     unsigned_div_estimate_ready
    cmp    eax, [esp + 12]
    jbe    unsigned_div_estimate_ready
unsigned_div_correct:
    dec    esi
unsigned_div_estimate_ready:
    xor    edx, edx
    mov    eax, esi
unsigned_div_return:
    pop    esi
    pop    ebx
    ret    16

ALIGN_ENTRY
__aullrem:
    push   ebx
    mov    eax, [esp + 20]
    or     eax, eax
    jnz    unsigned_rem_wide
    mov    ecx, [esp + 16]
    mov    eax, [esp + 12]
    xor    edx, edx
    div    ecx
    mov    eax, [esp + 8]
    div    ecx
    mov    eax, edx
    xor    edx, edx
    jmp    unsigned_rem_return
unsigned_rem_wide:
    mov    ecx, eax
    mov    ebx, [esp + 16]
    mov    edx, [esp + 12]
    mov    eax, [esp + 8]
unsigned_rem_normalize:
    shr    ecx, 1
    rcr    ebx, 1
    shr    edx, 1
    rcr    eax, 1
    or     ecx, ecx
    jnz    unsigned_rem_normalize
    div    ebx
    mov    ecx, eax
    mul    dword ptr [esp + 20]
    xchg   eax, ecx
    mul    dword ptr [esp + 16]
    add    edx, ecx
    jb     unsigned_rem_correct
    cmp    edx, [esp + 12]
    ja     unsigned_rem_correct
    jb     unsigned_rem_subtract
    cmp    eax, [esp + 8]
    jbe    unsigned_rem_subtract
unsigned_rem_correct:
    sub    eax, [esp + 16]
    sbb    edx, [esp + 20]
unsigned_rem_subtract:
    sub    eax, [esp + 8]
    sbb    edx, [esp + 12]
    neg    edx
    neg    eax
    sbb    edx, 0
unsigned_rem_return:
    pop    ebx
    ret    16
