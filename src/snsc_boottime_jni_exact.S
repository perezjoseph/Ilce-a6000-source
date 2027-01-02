/* Independent original-layout JNI instruction profile. All code is typed;
 * the two address words and PLT displacements derive from named locations.
 */
.syntax unified
.arch armv7-a
#include "snsc_boottime_jni_exact_add.inc"
.section .snsc_boottime_jni_exact,"ax",%progbits
.balign 4

.equ boottime_jni_origin, 0x434
.equ boottime_jni_got, 0x10e4
.equ boottime_jni_dso, 0x1100
.global boottime_jni_got, boottime_jni_dso
.global boottime_jni_plt_start, boottime_jni_plt_write, boottime_jni_plt_finalize
.global boottime_jni_finalize, boottime_jni_finalize_literal
.global boottime_jni_native_write, boottime_jni_code_end

.arm
boottime_jni_plt_start:
    str lr, [sp, #-4]!
    ldr lr, .Lplt_delta
.Lplt_pc:
    add lr, pc, lr
    ldr pc, [lr, #8]!
.Lplt_delta:
    .word boottime_jni_got - (boottime_jni_origin + (.Lplt_pc - boottime_jni_plt_start) + 8)
boottime_jni_plt_write:
    boottime_jni_add_immediate 14, 12, 15, 0, 12
    add r12, r12, #0, 20
    ldr pc, [r12, #(boottime_jni_got + 12 - (boottime_jni_origin + (boottime_jni_plt_write - boottime_jni_plt_start) + 8))]!
boottime_jni_plt_finalize:
    boottime_jni_add_immediate 14, 12, 15, 0, 12
    add r12, r12, #0, 20
    ldr pc, [r12, #(boottime_jni_got + 16 - (boottime_jni_origin + (boottime_jni_plt_finalize - boottime_jni_plt_start) + 8))]!

boottime_jni_finalize:
    add r0, pc, #4
    ldr r0, [r0]
    b boottime_jni_plt_finalize
boottime_jni_finalize_literal:
    .word boottime_jni_dso

.thumb
.thumb_func
boottime_jni_native_write:
    push {r4, r5, r6, lr}
    ldr r1, [r0]
    mov r5, r2
    mov r4, r0
    ldr.w r6, [r1, #0x2a4]
    mov r1, r2
    movs r2, #0
    blx r6
    mov r6, r0
    blx boottime_jni_plt_write
    ldr r0, [r4]
    mov r1, r5
    mov r2, r6
    ldr.w r3, [r0, #0x2a8]
    mov r0, r4
    blx r3
    pop {r4, r5, r6, pc}
boottime_jni_code_end:
.section .note.GNU-stack,"",%progbits
