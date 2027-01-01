/* Static string-stream setup from supplied ARM libc-2.11.2.
 * _IO_setb 0x539ed, private setup 0x54805, public wrappers 0x54855/0x5485d.
 * Caller-owned objects and buffers only. The existing munmap implementation
 * handles release of a prior mapped buffer; no allocation is introduced.
 */
.syntax unified
.arch armv7-a
.thumb
.text
.extern munmap
.extern rawmemchr

.p2align 2
.global _IO_setb
.type _IO_setb, %function
.thumb_func
_IO_setb:
    push {r3, r4, r5, r6, r7, lr}
    mov r7, r3
    ldr r3, [r0, #0x1c]
    mov r4, r0
    mov r5, r1
    mov r6, r2
    cbz r3, .Lload_flags
    ldr r2, [r0]
    tst r2, #1
    beq .Lrelease_old
    /* This fast path keeps the TST flags through both bounds stores. */
    str r5, [r4, #0x1c]
    str r6, [r4, #0x20]
    cbnz r7, .Lowned
.Lborrowed:
    orr r3, r2, #1
    str r3, [r4]
    pop {r3, r4, r5, r6, r7, pc}
.Lrelease_old:
    ldr r1, [r0, #0x20]
    mov r0, r3
    /* Preserve the supplied modulo-32-bit round-up expression. */
    add.w r2, r1, #0xfe0
    adds r2, #31
    subs r3, r2, r3
    bic r1, r3, #0xfe0
    bic r1, r1, #31
    blx munmap
.Lload_flags:
    /* A successful or failed release may have changed the object. */
    ldr r2, [r4]
    str r5, [r4, #0x1c]
    str r6, [r4, #0x20]
    /* Keep CMP after the stores: their fault contexts precede this change. */
    cmp r7, #0
    beq .Lborrowed
.Lowned:
    bic r0, r2, #1
    str r0, [r4]
    pop {r3, r4, r5, r6, r7, pc}
.size _IO_setb, .-_IO_setb

.p2align 2
.global runtime_stdio_string_init
.hidden runtime_stdio_string_init
.type runtime_stdio_string_init, %function
.thumb_func
runtime_stdio_string_init:
    push {r3, r4, r5, r6, r7, lr}
    adds r7, r1, r2
    mov r4, r0
    mov r5, r1
    mov r6, r3
    cmp r1, r7
    blo .Lend_ready
    mov.w r7, #-1
.Lend_ready:
    cbnz r2, .Lset_buffer
    mov r0, r1
    movs r1, #0
    bl rawmemchr
    mov r7, r0
.Lset_buffer:
    mov r0, r4
    mov r1, r5
    mov r2, r7
    movs r3, #0
    bl _IO_setb
    str r5, [r4, #0x10]
    str r5, [r4, #0x0c]
    str r5, [r4, #0x04]
    cbz r6, .Lread_only_bounds
    movs r3, #0
    str r6, [r4, #0x14]
    str r7, [r4, #0x18]
    str r6, [r4, #0x08]
    str.w r3, [r4, #0xa0]
    pop {r3, r4, r5, r6, r7, pc}
.Lread_only_bounds:
    movs r3, #0
    str r5, [r4, #0x14]
    str r5, [r4, #0x18]
    str r7, [r4, #0x08]
    str.w r3, [r4, #0xa0]
    pop {r3, r4, r5, r6, r7, pc}
.size runtime_stdio_string_init, .-runtime_stdio_string_init

.p2align 2
.global _IO_str_init_static
.type _IO_str_init_static, %function
.thumb_func
_IO_str_init_static:
    orr.w r2, r2, r2, asr #31
    b runtime_stdio_string_init
.size _IO_str_init_static, .-_IO_str_init_static

.p2align 2
.global _IO_str_init_readonly
.type _IO_str_init_readonly, %function
.thumb_func
_IO_str_init_readonly:
    push {r4, lr}
    mov r4, r0
    movs r3, #0
    orr.w r2, r2, r2, asr #31
    bl runtime_stdio_string_init
    ldr r0, [r4]
    orr r3, r0, #8
    str r3, [r4]
    pop {r4, pc}
.size _IO_str_init_readonly, .-_IO_str_init_readonly

.section .note.GNU-stack,"",%progbits
