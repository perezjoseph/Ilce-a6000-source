/* Independent supplied libc-2.11.2 descriptor-I/O reconstruction.
 * ARM open/read/write/close: 0x91270/0x91620/0x916b0/0x91590;
 * Thumb open64/lseek64: 0x912e0/0x9b760; ARM lseek: 0x91720.
 * Cancellation transitions: 0xa59e4/0xa5a64. Actual unwind delivery remains
 * an explicit nonreturning boundary; this file does not reconstruct unwinding.
 */
.syntax unified
.arch armv7-a
.extern runtime_syscall_errno_offset
.extern runtime_io_cancel_unwind
.text
.arm
.align 2
.Lio_error:
    rsb r1, r0, #0
    mov ip, lr
    mvn r0, #0xf000
    mov lr, pc
    sub pc, r0, #31
    ldr r2, =runtime_syscall_errno_offset
    ldr r2, [r2]
    str r1, [r0, r2]
    mvn r0, #0
    bx ip

.macro cancellable name, number, close_only=0
    .align 2
    .weak \name
    .type \name, %function
\name:
    ldr ip, =runtime_io_multiple_threads
    ldr ip, [ip]
    teq ip, #0
    push {r7}
    bne .Lslow\@
    mov r7, #\number
    svc #0
    pop {r7}
    cmn r0, #4096
    bxcc lr
    b .Lio_error
.Lslow\@:
    .if \close_only
        push {r0, r1, lr}
    .else
        push {r0-r3, lr}
    .endif
    blx runtime_io_enable_asynccancel
    mov ip, r0
    .if \close_only
        ldr r0, [sp], #8
    .else
        pop {r0-r3}
    .endif
    mov r7, #\number
    svc #0
    mov r7, r0
    mov r0, ip
    blx runtime_io_disable_asynccancel
    mov r0, r7
    pop {lr}
    pop {r7}
    cmn r0, #4096
    bxcc lr
    b .Lio_error
    .size \name, .-\name
    .weak __\name
    .type __\name, %function
    .set __\name, \name
.endm
cancellable open, 5
cancellable close, 6, 1
cancellable read, 3
cancellable write, 4

.align 2
.weak lseek, __lseek
.type lseek, %function
lseek:
    push {r7}
    mov r7, #19
    svc #0
    pop {r7}
    cmn r0, #4096
    bxcc lr
    b .Lio_error
.size lseek, .-lseek
.type __lseek, %function
.set __lseek, lseek
.ltorg

.thumb
.align 2
.Lio_raw:
    push {r7, lr}
    mov r7, ip
    svc #0
    pop {r7, pc}

.align 2
.weak open64
.type open64, %function
.thumb_func
open64:
    push {r1-r3}
    push {r4, lr}
    sub sp, #20
    mov r4, r0
    ldr r1, [sp, #28]
    ands r2, r1, #0x40
    itt ne
    addne r3, sp, #36
    strne r3, [sp, #12]
    it ne
    ldrne r2, [sp, #32]
    ldr r3, =runtime_io_multiple_threads
    ldr r3, [r3]
    cbnz r3, .Lopen64_slow
    orr r1, r1, #0x20000
    mov.w ip, #5
    bl .Lio_raw
    cmn.w r0, #4096
    bhi .Lopen64_fast_error
.Lopen64_keep:
    mov r4, r0
.Lopen64_return:
    mov r0, r4
    add sp, #20
    pop.w {r4, lr}
    add sp, #12
    bx lr
.Lopen64_fast_error:
    mrc p15, #0, r2, c13, c0, #3
    rsbs r1, r0, #0
    mov.w r0, #-1
    ldr r4, =runtime_syscall_errno_offset
    ldr r4, [r4]
    str r1, [r2, r4]
    b .Lopen64_keep
.Lopen64_slow:
    stm sp, {r1, r2}
    bl runtime_io_enable_asynccancel
    ldr r1, [sp]
    mov.w ip, #5
    ldr r2, [sp, #4]
    orr r1, r1, #0x20000
    mov r3, r0
    mov r0, r4
    bl .Lio_raw
    cmn.w r0, #4096
    mov r4, r0
    bhi .Lopen64_slow_error
.Lopen64_disable:
    mov r0, r3
    bl runtime_io_disable_asynccancel
    b .Lopen64_return
.Lopen64_slow_error:
    mrc p15, #0, ip, c13, c0, #3
    rsbs r0, r0, #0
    mov.w r4, #-1
    ldr r2, =runtime_syscall_errno_offset
    ldr r2, [r2]
    str r0, [ip, r2]
    b .Lopen64_disable
.size open64, .-open64
.weak __open64
.type __open64, %function
.thumb_set __open64, open64

.align 2
.weak lseek64
.type lseek64, %function
.thumb_func
lseek64:
    push {r4, lr}
    sub sp, #8
    mov r1, r3
    mov.w ip, #140
    ldr r4, [sp, #16]
    mov r3, sp
    bl .Lio_raw
    cmn.w r0, #4096
    bhi .Llseek64_error
    cbnz r0, .Llseek64_scalar
    ldrd r2, r3, [sp]
.Llseek64_return:
    mov r0, r2
    mov r1, r3
    add sp, #8
    pop {r4, pc}
.Llseek64_error:
    rsbs r1, r0, #0
    mrc p15, #0, r2, c13, c0, #3
    mov.w r0, #-1
    ldr r3, =runtime_syscall_errno_offset
    ldr r3, [r3]
    str r1, [r2, r3]
.Llseek64_scalar:
    mov r2, r0
    asrs r3, r0, #31
    b .Llseek64_return
.size lseek64, .-lseek64
.ltorg

/* These helpers cover the observed atomic transitions and futex wait.
 * Thread descriptor prerequisites: TP-0x43c cancel flags, TP-0x440 unwind
 * pointer, TP-0x2a0 cancellation result. The kuser CAS uses C=success.
 */
.align 2
.global runtime_io_enable_asynccancel
.type runtime_io_enable_asynccancel, %function
.thumb_func
runtime_io_enable_asynccancel:
    push.w {r4-r8, lr}
    mrc p15, #0, r8, c13, c0, #3
    sub.w r8, r8, #0x4c0
    mov r6, r8
    ldr r5, [r6, #132]!
.Lenable_again:
    orr r7, r5, #2
    cmp r7, r5
    beq .Lenable_return
    mov r1, r7
    mov r2, r6
    mov r4, r5
.Lenable_cas:
    ldr r3, [r2]
    cmp r3, r4
    bne .Lenable_observed
    mov r0, r4
    ldr r3, =0xffff0fc0
    blx r3
    bcc .Lenable_cas
    mov r3, r4
.Lenable_observed:
    cmp r5, r3
    bne .Lenable_update
    bic r7, r7, #0x44
    cmp r7, #10
    beq .Lenable_deliver
.Lenable_return:
    mov r0, r5
    pop.w {r4-r8, pc}
.Lenable_update:
    mov r5, r3
    b .Lenable_again
.Lenable_deliver:
    mov.w r3, #-1
    str r3, [r8, #0x220]
.Ldeliver_retry:
    ldr r4, [r8, #0x84]
    mov r2, r6
    orr r1, r4, #16
.Ldeliver_cas:
    ldr r3, [r2]
    cmp r3, r4
    bne .Ldeliver_observed
    mov r0, r4
    ldr r3, =0xffff0fc0
    blx r3
    bcc .Ldeliver_cas
    mov r3, r4
.Ldeliver_observed:
    cmp r4, r3
    bne .Ldeliver_retry
    ldr r0, [r8, #0x80]
    bl runtime_io_cancel_unwind
    udf #0 /* the unwind delivery boundary is nonreturning */
.size runtime_io_enable_asynccancel, .-runtime_io_enable_asynccancel

.align 2
.global runtime_io_disable_asynccancel
.type runtime_io_disable_asynccancel, %function
.thumb_func
runtime_io_disable_asynccancel:
    tst r0, #2
    push.w {r4-r8, lr}
    bne .Ldisable_return
    mrc p15, #0, r8, c13, c0, #3
    sub.w r8, r8, #0x4c0
    mov r6, r8
    ldr r5, [r6, #132]!
.Ldisable_again:
    bic r7, r5, #2
    mov r2, r6
    mov r1, r7
    mov r4, r5
.Ldisable_cas:
    ldr r3, [r2]
    cmp r3, r4
    bne .Ldisable_observed
    mov r0, r4
    ldr r3, =0xffff0fc0
    blx r3
    bcc .Ldisable_cas
    mov r3, r4
.Ldisable_observed:
    cmp r5, r3
    bne .Ldisable_update
    and r5, r5, #12
    cmp r5, #4
    beq .Ldisable_wait
.Ldisable_return:
    pop.w {r4-r8, pc}
.Ldisable_update:
    mov r5, r3
    b .Ldisable_again
.Ldisable_wait:
    mov r0, r6
    movs r1, #128
    mov r2, r7
    movs r3, #0
    mov.w ip, #240
    bl .Lio_raw
    ldr r7, [r8, #0x84]
    and r3, r7, #12
    cmp r3, #4
    beq .Ldisable_wait
    b .Ldisable_return
.size runtime_io_disable_asynccancel, .-runtime_io_disable_asynccancel
.ltorg

.bss
.align 2
/* Supplied global word 0xf4374 starts at zero. Thread startup that changes
 * the selector is outside this slice; either path is callable and verified. */
.global runtime_io_multiple_threads
.type runtime_io_multiple_threads, %object
runtime_io_multiple_threads:
    .space 4
.size runtime_io_multiple_threads, 4
.section .note.GNU-stack,"",%progbits
