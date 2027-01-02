/* Original-layout code profile, separate from the functional C/CRT package.
 * Every instruction and address literal is expressed from semantic fields.
 */
.syntax unified
.arch armv7-a
#include "snsc_boottime_exact_add.inc"
.section .snsc_boottime_exact,"ax",%progbits
.balign 4

.equ boottime_origin, 0x42c
.equ boottime_got, 0x10dc
.equ boottime_fd, 0x10f8
.equ boottime_dso, 0x1100
.equ boottime_path, 0x4c0
.global boottime_got, boottime_fd, boottime_dso, boottime_path
.global boottime_plt_start, boottime_plt_open, boottime_plt_strlen
.global boottime_plt_write, boottime_plt_finalize
.global boottime_finalize, boottime_finalize_literal, boottime_write_profile
.global boottime_writer_start
.global boottime_fd_literal, boottime_path_literal, boottime_fd_reload_literal
.global boottime_code_end

.arm
boottime_plt_start:
    str lr, [sp, #-4]!
    ldr lr, .Lplt_delta
.Lplt_pc:
    add lr, pc, lr
    ldr pc, [lr, #8]!
.Lplt_delta:
    .word boottime_got - (boottime_origin + (.Lplt_pc - boottime_plt_start) + 8)
boottime_plt_open:
    boottime_add_immediate 14, 12, 15, 0, 12
    add r12, r12, #0, 20
    ldr pc, [r12, #0xca0]!
boottime_plt_strlen:
    boottime_add_immediate 14, 12, 15, 0, 12
    add r12, r12, #0, 20
    ldr pc, [r12, #0xc98]!
boottime_plt_write:
    boottime_add_immediate 14, 12, 15, 0, 12
    add r12, r12, #0, 20
    ldr pc, [r12, #0xc90]!
boottime_plt_finalize:
    boottime_add_immediate 14, 12, 15, 0, 12
    add r12, r12, #0, 20
    ldr pc, [r12, #0xc88]!

boottime_finalize:
    add r0, pc, #4
    ldr r0, [r0]
    b boottime_plt_finalize
boottime_finalize_literal:
    .word boottime_dso

.thumb
boottime_writer_start:
.thumb_func
boottime_write_profile:
    push {r4, r5, r6, lr}
    ldr.n r4, .Lfd_literal
    mov r5, r0
.Lfd_pc:
    add r4, pc
    ldr r3, [r4]
    cmp r3, #0
    bge.n .Lhave_descriptor
    ldr.n r0, .Lpath_literal
    movs r1, #1
.Lpath_pc:
    add r0, pc
    blx boottime_plt_open
    cmp r0, #0
    str r0, [r4]
    blt.n .Ldone
.Lhave_descriptor:
    mov r0, r5
    blx boottime_plt_strlen
    mov r1, r5
    mov r2, r0
    ldr.n r0, .Lfd_reload_literal
.Lfd_reload_pc:
    add r0, pc
    ldr r0, [r0]
    blx boottime_plt_write
.Ldone:
    pop {r4, r5, r6, pc}
boottime_fd_literal:
.Lfd_literal:
    .word boottime_fd - (boottime_origin + (.Lfd_pc - boottime_plt_start) + 4)
boottime_path_literal:
.Lpath_literal:
    .word boottime_path - (boottime_origin + (.Lpath_pc - boottime_plt_start) + 4)
boottime_fd_reload_literal:
.Lfd_reload_literal:
    .word boottime_fd - (boottime_origin + (.Lfd_reload_pc - boottime_plt_start) + 4)
boottime_code_end:
.section .note.GNU-stack,"",%progbits
