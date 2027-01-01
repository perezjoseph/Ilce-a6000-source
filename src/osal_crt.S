/* Supplied libosal_uipc.so CRT leaves, independently reconstructed.
 * _init 0x154c; profiling 0x19c8; finalize-once 0x19e0;
 * class registration 0x1a20; _fini 0x4fcc. All are Thumb entries.
 *
 * Loader-resolved GOT and PLT slots are external writable words. Profiling
 * and finalization each have separate weak-test and call slots in the stock
 * image; retain that distinction. No dynamic loader is implemented here.
 * Slots: gmon check/call 0xe290/0xe158, finalizer check/call 0xe2a4/0xe27c,
 * class registrar 0xe294. The completion word was 0xe2e0 and JCR 0xe010.
 * osal_init_dso_handle is the existing loader-owned word, not new storage.
 * No native .init_array/.fini_array is emitted by this reconstruction.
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
.global osal_crt_profile_init
.type osal_crt_profile_init,%function
.thumb_func
osal_crt_profile_init:
    ldr r3, =osal_crt_gmon_check
    ldr r3, [r3]
    cbz r3, 1f
    ldr ip, =osal_crt_gmon_call
    ldr ip, [ip]
    bx ip
1:  bx lr
.size osal_crt_profile_init, .-osal_crt_profile_init
.ltorg

.section .text.osal_crt_finalize_once,"ax",%progbits
.global osal_crt_finalize_once
.type osal_crt_finalize_once,%function
.thumb_func
osal_crt_finalize_once:
    ldr r0, =osal_crt_completed
    push {r3, lr}
    ldrb r2, [r0]
    cbnz r2, 2f
    ldr r3, =osal_crt_finalize_check
    ldr r3, [r3]
    cbz r3, 1f
    ldr r0, =osal_init_dso_handle
    ldr r0, [r0]
    ldr ip, =osal_crt_finalize_call
    ldr ip, [ip]
    blx ip
1:  ldr ip, =osal_crt_completed
    movs r2, #1
    strb r2, [ip]
2:  pop {r3, pc}
.size osal_crt_finalize_once, .-osal_crt_finalize_once
.ltorg

.section .text.osal_crt_register_classes,"ax",%progbits
.global osal_crt_register_classes
.type osal_crt_register_classes,%function
.thumb_func
osal_crt_register_classes:
    ldr r0, =osal_crt_class_table
    push {r3, lr}
    ldr r2, [r0]
    cbz r2, 1f
    ldr r3, =osal_crt_classes_hook
    ldr r3, [r3]
    cbz r3, 1f
    blx r3
1:  pop {r3, pc}
.size osal_crt_register_classes, .-osal_crt_register_classes
.ltorg

.section .text._fini,"ax",%progbits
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
