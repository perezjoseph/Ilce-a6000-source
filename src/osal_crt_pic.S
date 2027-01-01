/* Position-independent alternative to osal_crt.S. Never link both profiles.
 * The GOT_PREL sequence is derived from compiler output of our own minimal
 * state-address/callback source. Bodies preserve the supplied CRT semantics.
 * Five loader slot words and the DSO handle remain external to this unit.
 * Unwind reconstruction is a separate prerequisite.
 */
.syntax unified
.arch armv7-a
.thumb

.extern osal_crt_gmon_check
.extern osal_crt_gmon_call
.extern osal_crt_finalize_check
.extern osal_crt_finalize_call
.extern osal_crt_classes_hook
.extern osal_init_dso_handle

.section .text._init,"ax",%progbits
.p2align 2
.global _init
.type _init,%function
.thumb_func
_init:
    push {r3, lr}
    bl osal_crt_profile_init
    nop
    pop {r3, pc}
.size _init, .-_init

.section .text.osal_crt_profile_init,"ax",%progbits
.p2align 2
.global osal_crt_profile_init
.type osal_crt_profile_init,%function
.thumb_func
osal_crt_profile_init:
    ldr r3, .Lprofile_check
.Lprofile_check_pc:
    add r3, pc
    ldr r3, [r3]
    ldr r3, [r3]
    cbz r3, .Lprofile_return
    ldr ip, .Lprofile_call
.Lprofile_call_pc:
    add ip, pc
    ldr ip, [ip]
    ldr ip, [ip]
    bx ip
.Lprofile_return:
    bx lr
.p2align 2
.Lprofile_check:
    .word osal_crt_gmon_check(GOT_PREL)-(.Lprofile_check_pc+4-.Lprofile_check)
.Lprofile_call:
    .word osal_crt_gmon_call(GOT_PREL)-(.Lprofile_call_pc+4-.Lprofile_call)
.size osal_crt_profile_init, .-osal_crt_profile_init

.section .text.osal_crt_finalize_once,"ax",%progbits
.p2align 2
.global osal_crt_finalize_once
.type osal_crt_finalize_once,%function
.thumb_func
osal_crt_finalize_once:
    ldr r0, .Lfinalize_completed
.Lfinalize_completed_pc:
    add r0, pc
    ldr r0, [r0]
    push {r3, lr}
    ldrb r2, [r0]
    cbnz r2, .Lfinalize_return
    ldr r3, .Lfinalize_check
.Lfinalize_check_pc:
    add r3, pc
    ldr r3, [r3]
    ldr r3, [r3]
    cbz r3, .Lfinalize_store
    ldr r0, .Lfinalize_dso
.Lfinalize_dso_pc:
    add r0, pc
    ldr r0, [r0]
    ldr r0, [r0]
    ldr ip, .Lfinalize_call
.Lfinalize_call_pc:
    add ip, pc
    ldr ip, [ip]
    ldr ip, [ip]
    blx ip
.Lfinalize_store:
    ldr ip, .Lfinalize_completed_after
.Lfinalize_completed_after_pc:
    add ip, pc
    ldr ip, [ip]
    movs r2, #1
    strb r2, [ip]
.Lfinalize_return:
    pop {r3, pc}
.p2align 2
.Lfinalize_completed:
    .word osal_crt_completed(GOT_PREL)-(.Lfinalize_completed_pc+4-.Lfinalize_completed)
.Lfinalize_check:
    .word osal_crt_finalize_check(GOT_PREL)-(.Lfinalize_check_pc+4-.Lfinalize_check)
.Lfinalize_dso:
    .word osal_init_dso_handle(GOT_PREL)-(.Lfinalize_dso_pc+4-.Lfinalize_dso)
.Lfinalize_call:
    .word osal_crt_finalize_call(GOT_PREL)-(.Lfinalize_call_pc+4-.Lfinalize_call)
.Lfinalize_completed_after:
    .word osal_crt_completed(GOT_PREL)-(.Lfinalize_completed_after_pc+4-.Lfinalize_completed_after)
.size osal_crt_finalize_once, .-osal_crt_finalize_once

.section .text.osal_crt_register_classes,"ax",%progbits
.p2align 2
.global osal_crt_register_classes
.type osal_crt_register_classes,%function
.thumb_func
osal_crt_register_classes:
    ldr r0, .Lclasses_table
.Lclasses_table_pc:
    add r0, pc
    ldr r0, [r0]
    push {r3, lr}
    ldr r2, [r0]
    cbz r2, .Lclasses_return
    ldr r3, .Lclasses_hook
.Lclasses_hook_pc:
    add r3, pc
    ldr r3, [r3]
    ldr r3, [r3]
    cbz r3, .Lclasses_return
    blx r3
.Lclasses_return:
    pop {r3, pc}
.p2align 2
.Lclasses_table:
    .word osal_crt_class_table(GOT_PREL)-(.Lclasses_table_pc+4-.Lclasses_table)
.Lclasses_hook:
    .word osal_crt_classes_hook(GOT_PREL)-(.Lclasses_hook_pc+4-.Lclasses_hook)
.size osal_crt_register_classes, .-osal_crt_register_classes

.section .text._fini,"ax",%progbits
.p2align 2
.global _fini
.type _fini,%function
.thumb_func
_fini:
    push {r3, lr}
    nop
    pop {r3, pc}
.size _fini, .-_fini

.section .bss.osal_crt_completed,"aw",%nobits
.balign 4
.global osal_crt_completed
.type osal_crt_completed,%object
osal_crt_completed:
    .space 4
.size osal_crt_completed, .-osal_crt_completed

.section .data.osal_crt_class_table,"aw",%progbits
.balign 4
.global osal_crt_class_table
.type osal_crt_class_table,%object
osal_crt_class_table:
    .word 0
.size osal_crt_class_table, .-osal_crt_class_table

.section .note.GNU-stack,"",%progbits
