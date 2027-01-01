/* Original-layout scalar-time code, expressed as ARM instructions and two
 * address words derived from named locations. Provider execution is external.
 */
.syntax unified
.arch armv7-a
#include "bks_scalar_timeutil_exact_add.inc"
.section .bks_scalar_timeutil_exact,"ax",%progbits
.balign 4

.equ bks_time_origin, 0x458
.equ bks_time_got, 0x10ec
.equ bks_time_dso, 0x1110
.equ bks_time_identifier, 0x0090013d
.global bks_time_got, bks_time_dso
.global bks_time_plt_start, bks_time_plt_direct, bks_time_plt_memcpy
.global bks_time_plt_finalize, bks_time_finalize, bks_time_finalize_literal
.global bks_time_get_local_time, bks_time_code_end

.arm
bks_time_plt_start:
    str lr, [sp, #-4]!
    ldr lr, .Lplt_delta
.Lplt_pc:
    add lr, pc, lr
    ldr pc, [lr, #8]!
.Lplt_delta:
    .word bks_time_got - (bks_time_origin + (.Lplt_pc - bks_time_plt_start) + 8)
bks_time_plt_direct:
    bks_time_add_immediate 14, 12, 15, 0, 12
    add r12, r12, #0, 20
    ldr pc, [r12, #(bks_time_got + 12 - (bks_time_origin + (bks_time_plt_direct - bks_time_plt_start) + 8))]!
bks_time_plt_memcpy:
    bks_time_add_immediate 14, 12, 15, 0, 12
    add r12, r12, #0, 20
    ldr pc, [r12, #(bks_time_got + 16 - (bks_time_origin + (bks_time_plt_memcpy - bks_time_plt_start) + 8))]!
bks_time_plt_finalize:
    bks_time_add_immediate 14, 12, 15, 0, 12
    add r12, r12, #0, 20
    ldr pc, [r12, #(bks_time_got + 20 - (bks_time_origin + (bks_time_plt_finalize - bks_time_plt_start) + 8))]!

bks_time_finalize:
    add r0, pc, #4
    ldr r0, [r0]
    b bks_time_plt_finalize
bks_time_finalize_literal:
    .word bks_time_dso

bks_time_get_local_time:
    push {r4, r5, r6, r7, r8, r9, r10, lr}
    sub sp, sp, #72
    add r3, sp, #4
    mov r4, r0
    movw r0, #(bks_time_identifier & 65535)
    mov r7, r1
    movt r0, #(bks_time_identifier >> 16)
    mov r1, sp
    mov r6, r2
    mov r2, #0
    str r2, [r3], #4
    mov lr, #40
    str r2, [r3], #4
    mov r12, #2
    str r2, [r3], #4
    str r2, [r3], #4
    str r2, [r3], #4
    str r2, [r3], #4
    str r2, [r3], #4
    str r2, [r3], #4
    str r2, [r3]
    str lr, [sp]
    strh r12, [sp, #16]
    bl bks_time_plt_direct
    cmp r0, #0
    bne .Lfailure
    add r12, sp, #20
    add r5, sp, #52
    mov r3, r5
    ldrsh r8, [sp, #18]
    ldm r12, {r0, r1, r2}
    stm r3!, {r0, r1}
    add r0, sp, #64
    strh r2, [r3]
    add r1, sp, #30
    mov r2, #6
    bl bks_time_plt_memcpy
    cmp r8, #0
    bne .Lfailure
    ldm r5, {r0, r1, r2}
    add r8, sp, #40
    ldrsh r5, [sp, #64]
    mov r2, #1
    ldrsh r12, [sp, #66]
    stm r8!, {r0, r1}
    ldrb lr, [sp, #42]
    ldrb r1, [sp, #43]
    ldrb r0, [sp, #44]
    ldrb r8, [sp, #45]
    ldrb r10, [sp, #46]
    ldrh r9, [sp, #40]
    str r5, [r7]
    str r10, [r4]
    str r9, [r4, #20]
    str r12, [r6]
    str r8, [r4, #4]
    str r0, [r4, #8]
    str r1, [r4, #12]
    str lr, [r4, #16]
.Lreturn:
    mov r0, r2
    add sp, sp, #72
    pop {r4, r5, r6, r7, r8, r9, r10, pc}
.Lfailure:
    mov r2, #0
    b .Lreturn
bks_time_code_end:
.section .note.GNU-stack,"",%progbits
