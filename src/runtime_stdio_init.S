/* Independent stream initialization from supplied ARM libc-2.11.2.
 * Private entries 0x53cb9/0x53cf1 and public _IO_init 0x53d29.
 * The assembly preserves the observed memory-access order, including the
 * late fifth-argument load and partial state when a supplied pointer faults.
 * These helpers initialize fields only; they do not allocate or own streams.
 */
.syntax unified
.arch armv7-a
.thumb
.text

.equ STREAM_FLAGS, 0x00
.equ STREAM_LOCK, 0x48
.equ STREAM_WIDE, 0x5c
.equ STREAM_AUX, 0x60
.equ STREAM_MODE, 0x6c

.p2align 2
.global runtime_stdio_init_base
.hidden runtime_stdio_init_base
.type runtime_stdio_init_base, %function
.thumb_func
runtime_stdio_init_base:
    /* Preserve the scratch-register and NZCV prefix even when the first
     * lock-pointer read faults, before publishing any stream field. */
    orr.w r2, r1, #0xfb000000
    movs r3, #0
    orr.w r1, r2, #0x00ad0000
    ldr r2, [r0, #STREAM_LOCK]
    str r1, [r0, #STREAM_FLAGS]
    str r3, [r0, #0x3c]
    str r3, [r0, #0x1c]
    str r3, [r0, #0x20]
    str r3, [r0, #0x0c]
    str r3, [r0, #0x04]
    str r3, [r0, #0x08]
    str r3, [r0, #0x10]
    str r3, [r0, #0x14]
    str r3, [r0, #0x18]
    str r3, [r0, #0x34]
    str r3, [r0, #0x24]
    str r3, [r0, #0x28]
    str r3, [r0, #0x2c]
    str r3, [r0, #0x30]
    strh r3, [r0, #0x44]
    cbz r2, .Lbase_return
    str r3, [r2]
    str r3, [r2, #4]
    str r3, [r2, #8]
.Lbase_return:
    bx lr
.size runtime_stdio_init_base, .-runtime_stdio_init_base

.p2align 2
.global runtime_stdio_init_mode
.hidden runtime_stdio_init_mode
.type runtime_stdio_init_mode, %function
.thumb_func
runtime_stdio_init_mode:
    push {r4, r5, r6, lr}
    mov r4, r0
    mov r5, r2
    mov r6, r3
    bl runtime_stdio_init_base
    cmp r5, #0
    str r5, [r4, #STREAM_MODE]
    blt .Lmode_finish
    /* The fifth argument is deliberately read only after STREAM_MODE. */
    ldr r2, [sp, #16]
    movs r3, #0
    str r6, [r4, #STREAM_WIDE]
    str r3, [r6, #0x18]
    str.w r2, [r6, #0xb8]
    str r3, [r6, #0x1c]
    str r3, [r6, #0x08]
    str r3, [r6, #0x00]
    str r3, [r6, #0x04]
    str r3, [r6, #0x0c]
    str r3, [r6, #0x10]
    str r3, [r6, #0x14]
    str r3, [r6, #0x20]
    str r3, [r6, #0x24]
    str r3, [r6, #0x28]
.Lmode_finish:
    movs r0, #0
    str r0, [r4, #STREAM_AUX]
    pop {r4, r5, r6, pc}
.size runtime_stdio_init_mode, .-runtime_stdio_init_mode

.p2align 2
.global _IO_init
.type _IO_init, %function
.thumb_func
_IO_init:
    push {r4, lr}
    movs r4, #0
    sub sp, sp, #8
    mvn r2, #0
    mov r3, r4
    str r4, [sp]
    bl runtime_stdio_init_mode
    add sp, sp, #8
    pop {r4, pc}
.size _IO_init, .-_IO_init

.section .note.GNU-stack,"",%progbits
