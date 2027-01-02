/* Original-layout bitmap wrappers, using mnemonic instructions and symbolic
 * table/address values. No supplied object or instruction blob is included.
 */
.syntax unified
.arch armv7-a
#include "jnigraphics_exact_add.inc"
.section .jnigraphics_exact,"ax",%progbits
.balign 4
.equ jnigraphics_origin, 0x50c
.equ jnigraphics_got, 0x10ec
.equ jnigraphics_dso, 0x1110
.equ jnigraphics_preferred_base, 0x1ee00000
.global jnigraphics_got, jnigraphics_dso, jnigraphics_preferred_base
.global jnigraphics_plt_start, jnigraphics_plt_lookup, jnigraphics_plt_unlock
.global jnigraphics_plt_lock, jnigraphics_plt_finalize
.global jnigraphics_finalize, jnigraphics_finalize_literal
.global jnigraphics_get_info, jnigraphics_info_tbb, jnigraphics_info_table
.global jnigraphics_info_table_end, jnigraphics_info_after_table
.global jnigraphics_info_fmt1, jnigraphics_info_fmt4, jnigraphics_info_fmt7
.global jnigraphics_info_fmt8, jnigraphics_info_default, jnigraphics_get_info_end
.global jnigraphics_unlock_pixels, jnigraphics_unlock_end
.global jnigraphics_lock_pixels, jnigraphics_code_end

.arm
jnigraphics_plt_start:
    str lr, [sp, #-4]!
    ldr lr, .Lplt_delta
.Lplt_pc:
    add lr, pc, lr
    ldr pc, [lr, #8]!
.Lplt_delta:
    .word jnigraphics_got - (jnigraphics_origin + (.Lplt_pc - jnigraphics_plt_start) + 8)
jnigraphics_plt_lookup:
    jnigraphics_add_immediate 14, 12, 15, 0, 12
    add r12, r12, #0, 20
    ldr pc, [r12, #(jnigraphics_got + 12 - (jnigraphics_origin + (jnigraphics_plt_lookup - jnigraphics_plt_start) + 8))]!
jnigraphics_plt_unlock:
    jnigraphics_add_immediate 14, 12, 15, 0, 12
    add r12, r12, #0, 20
    ldr pc, [r12, #(jnigraphics_got + 16 - (jnigraphics_origin + (jnigraphics_plt_unlock - jnigraphics_plt_start) + 8))]!
jnigraphics_plt_lock:
    jnigraphics_add_immediate 14, 12, 15, 0, 12
    add r12, r12, #0, 20
    ldr pc, [r12, #(jnigraphics_got + 20 - (jnigraphics_origin + (jnigraphics_plt_lock - jnigraphics_plt_start) + 8))]!
jnigraphics_plt_finalize:
    jnigraphics_add_immediate 14, 12, 15, 0, 12
    add r12, r12, #0, 20
    ldr pc, [r12, #(jnigraphics_got + 24 - (jnigraphics_origin + (jnigraphics_plt_finalize - jnigraphics_plt_start) + 8))]!

jnigraphics_finalize:
    add r0, pc, #4
    ldr r0, [r0]
    b jnigraphics_plt_finalize
jnigraphics_finalize_literal:
    .word jnigraphics_preferred_base + jnigraphics_dso

.thumb
jnigraphics_get_info:
    push {r4, r5, r6, lr}
    rsbs.w r5, r0, #1
    it lo
    movlo r5, #0
    cmp r1, #0
    it eq
    orreq r5, r5, #1
    mov r4, r2
    cbz r5, .Linfo_lookup
    mov.w r0, #-1
    b .Linfo_return
.Linfo_lookup:
    blx jnigraphics_plt_lookup
    cbnz r0, .Linfo_output
    mvn r0, #1
    b .Linfo_return
.Linfo_output:
    cbnz r4, .Linfo_fields
    mov r0, r4
    b .Linfo_return
.Linfo_fields:
    ldr r1, [r0, #28]
    str r1, [r4]
    ldr r3, [r0, #32]
    str r3, [r4, #4]
    ldr r2, [r0, #24]
    str r5, [r4, #16]
    str r2, [r4, #8]
    ldrb.w r1, [r0, #36]
    subs r3, r1, #2
    cmp r3, #4
    bhi .Linfo_default
jnigraphics_info_tbb:
    tbb [pc, r3]
jnigraphics_info_table:
    .byte (jnigraphics_info_fmt8 - jnigraphics_info_table) / 2
    .byte (jnigraphics_info_default - jnigraphics_info_table) / 2
    .byte (jnigraphics_info_fmt4 - jnigraphics_info_table) / 2
    .byte (jnigraphics_info_fmt7 - jnigraphics_info_table) / 2
    .byte (jnigraphics_info_fmt1 - jnigraphics_info_table) / 2
jnigraphics_info_table_end:
    .balign 2, 0
jnigraphics_info_after_table:
jnigraphics_info_fmt1:
    movs r3, #1
    b .Linfo_format
jnigraphics_info_fmt4:
    movs r3, #4
    b .Linfo_format
jnigraphics_info_fmt7:
    movs r3, #7
.Linfo_format:
    str r3, [r4, #12]
    movs r0, #0
    b .Linfo_return
jnigraphics_info_fmt8:
    movs r3, #8
    b .Linfo_format
.Linfo_default:
jnigraphics_info_default:
    movs r0, #0
    str r0, [r4, #12]
.Linfo_return:
    pop {r4, r5, r6, pc}
jnigraphics_get_info_end:
    nop

jnigraphics_unlock_pixels:
    push {r4, lr}
    rsbs.w r4, r0, #1
    it lo
    movlo r4, #0
    cmp r1, #0
    it eq
    orreq r4, r4, #1
    cbz r4, .Lunlock_lookup
    mov.w r0, #-1
    b .Lunlock_return
.Lunlock_lookup:
    blx jnigraphics_plt_lookup
    cbnz r0, .Lunlock_call
    mvn r0, #1
    b .Lunlock_return
.Lunlock_call:
    blx jnigraphics_plt_unlock
    mov r0, r4
.Lunlock_return:
    pop {r4, pc}
jnigraphics_unlock_end:
    nop

jnigraphics_lock_pixels:
    push {r4, r5, r6, lr}
    rsbs.w r5, r0, #1
    it lo
    movlo r5, #0
    cmp r1, #0
    it eq
    orreq r5, r5, #1
    mov r4, r2
    cbz r5, .Llock_lookup
    mov.w r0, #-1
    b .Llock_return
.Llock_lookup:
    blx jnigraphics_plt_lookup
    mov r6, r0
    mvn r0, #1
    cbz r6, .Llock_return
    mov r0, r6
    blx jnigraphics_plt_lock
    ldr r3, [r6, #16]
    cbnz r3, .Llock_output
    mov r0, r6
    blx jnigraphics_plt_unlock
    mvn r0, #2
    b .Llock_return
.Llock_output:
    mov r0, r4
    cbz r4, .Llock_return
    mov r0, r5
    str r3, [r4]
.Llock_return:
    pop {r4, r5, r6, pc}
jnigraphics_code_end:
.section .note.GNU-stack,"",%progbits
