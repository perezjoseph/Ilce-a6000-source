/* Supplied libc's bounded-string discard callback (0x50611) and public
 * __overflow dispatch (0x538d9), independently expressed as source.
 * No formatting or allocation is implemented here. Caller stream layout:
 * +0x14 write pointer, +0x18 write end, +0x1c buffer base, +0x98 vtable.
 */
.syntax unified
.arch armv7-a
.thumb
.text
.extern _IO_setb

.p2align 2
.global runtime_stdio_discard_overflow
.hidden runtime_stdio_discard_overflow
.type runtime_stdio_discard_overflow, %function
.thumb_func
runtime_stdio_discard_overflow:
    push {r3, r4, r5, r6, r7, lr}
    add.w r5, r0, #0xa8
    ldr r3, [r0, #0x1c]
    mov r4, r0
    mov r7, r1
    cmp r3, r5
    beq .Lempty_write_range
    ldr.w ip, [r0, #0x14]
    mov.w lr, #0
    add.w r6, r0, #0xe8
    mov r1, r5
    mov r2, r6
    mov r3, lr
    /* This termination precedes any old-buffer release in _IO_setb. */
    strb.w lr, [ip]
    bl _IO_setb
    str r5, [r4, #0x10]
    str r5, [r4, #0x0c]
    str r5, [r4, #0x04]
    str r6, [r4, #0x08]
.Lempty_write_range:
    str r5, [r4, #0x14]
    mov r0, r7
    str r5, [r4, #0x18]
    pop {r3, r4, r5, r6, r7, pc}
.size runtime_stdio_discard_overflow, .-runtime_stdio_discard_overflow

.p2align 2
.global __overflow
.type __overflow, %function
.thumb_func
__overflow:
    push {r3, lr}
    ldr r3, [r0, #0x6c]
    cbnz r3, .Ldispatch
    mov.w r2, #-1
    str r2, [r0, #0x6c]
.Ldispatch:
    ldr.w r2, [r0, #0x98]
    ldr r3, [r2, #0x0c]
    blx r3
    pop {r3, pc}
.size __overflow, .-__overflow

.section .note.GNU-stack,"",%progbits
