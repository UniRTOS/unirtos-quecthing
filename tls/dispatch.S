/* The P4 library uses ordinary Thumb calls for these symbols. LR identifies
 * its call site. Tail branching keeps every argument and the original stack
 * intact, including stack arguments and callback return values. */
.syntax unified
.thumb

.macro QTH_ROUTE name, provider
    .section .text.__wrap_\name,"ax",%progbits
    .align 2
    .global __wrap_\name
    .type __wrap_\name,%function
    .thumb_func
__wrap_\name:
    ldr r12, =__qth_p4_begin
    cmp lr, r12
    blo 1f
    ldr r12, =__qth_p4_end
    cmp lr, r12
    bhs 1f
    b.w \provider
1:  b.w __real_\name
    .size __wrap_\name, .-__wrap_\name
    .ltorg
.endm

/* These APIs have no LG platform entry. A separately linked strong SDK
 * definition still takes precedence for a caller outside the P4 library. */
.macro QTH_FALLBACK name, provider
    .section .text.qth_fallback_\name,"ax",%progbits
    .weak \name
    .type \name,%function
    .thumb_func
\name:
    b.w \provider
    .size \name, .-\name
.endm
