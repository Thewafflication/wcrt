/* Microsoft x86 register-call math entry points. */
    .text

    .globl _CIfmod
_CIfmod:
    /* ST(0) is the divisor, ST(1) the dividend. Consume both operands
       and leave the ordinary C double result in ST(0). */
    subl $16, %esp
    fstpl 8(%esp)
    fstpl (%esp)
    call __wcrt_ms_x86_fmod
    addl $16, %esp
    ret

    .globl _libm_sse2_atan_precise
_libm_sse2_atan_precise:
    movl $atan, %eax
    jmp 1f

    .globl _libm_sse2_cos_precise
_libm_sse2_cos_precise:
    movl $__wcrt_ms_x86_cos, %eax
    jmp 1f

    .globl _libm_sse2_exp_precise
_libm_sse2_exp_precise:
    movl $__wcrt_ms_x86_exp, %eax
    jmp 1f

    .globl _libm_sse2_log_precise
_libm_sse2_log_precise:
    movl $__wcrt_ms_x86_log, %eax
    jmp 1f

    .globl _libm_sse2_log10_precise
_libm_sse2_log10_precise:
    movl $__wcrt_ms_x86_log10, %eax
    jmp 1f

    .globl _libm_sse2_pow_precise
_libm_sse2_pow_precise:
    movl $__wcrt_ms_x86_pow, %eax
    jmp 1f

    .globl _libm_sse2_sin_precise
_libm_sse2_sin_precise:
    movl $__wcrt_ms_x86_sin, %eax
    jmp 1f

    .globl _libm_sse2_sqrt_precise
_libm_sse2_sqrt_precise:
    xorpd %xmm1, %xmm1
    ucomisd %xmm1, %xmm0
    jp 2f
    jae 2f
    sqrtsd %xmm0, %xmm1
    movl $__wcrt_ms_x86_sqrt, %eax
    jmp 1f
2:
    sqrtsd %xmm0, %xmm0
    ret

    .globl _libm_sse2_tan_precise
_libm_sse2_tan_precise:
    movl $__wcrt_ms_x86_tan, %eax
1:
    /* The SSE ABI uses XMM0 and XMM1 for arguments and XMM0 for the
       result. Unary C callees ignore the unused second argument. */
    subl $24, %esp
    movsd %xmm0, (%esp)
    movsd %xmm1, 8(%esp)

    /* WCRT's x86 math uses the x87. Use double precision and the SSE
       rounding direction, then restore the caller's x87 control word. */
    stmxcsr 16(%esp)
    fnstcw 20(%esp)
    movzwl 20(%esp), %ecx
    andl $0xf0ff, %ecx
    orl $0x0200, %ecx
    movl 16(%esp), %edx
    shrl $3, %edx
    andl $0x0c00, %edx
    orl %edx, %ecx
    movw %cx, 22(%esp)
    fldcw 22(%esp)
    call *%eax
    fstpl (%esp)
    fldcw 20(%esp)
    movsd (%esp), %xmm0
    addl $24, %esp
    ret
