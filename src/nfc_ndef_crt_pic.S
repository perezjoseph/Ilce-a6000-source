/* Mutually exclusive PIC alternative to nfc_ndef_crt.S.
 * The supplied ARM leaf passes its own zero-initialized cookie's address and
 * tail-calls the strong external __cxa_finalize provider. No unwind claim.
 */
.syntax unified
.arch armv7-a
.arm
.extern __cxa_finalize
.type __cxa_finalize,%function

.section .text.nfc_ndef_finalize,"ax",%progbits
.p2align 2
.global nfc_ndef_finalize
.hidden nfc_ndef_finalize
.type nfc_ndef_finalize,%function
nfc_ndef_finalize:
.fnstart
    ldr r0, .Lcookie_delta
.Lcookie_pc:
    add r0, pc, r0
    b __cxa_finalize
.p2align 2
.Lcookie_delta:
    .word .Lcookie - (.Lcookie_pc + 8)
.cantunwind
.fnend
.size nfc_ndef_finalize, .-nfc_ndef_finalize

/* Public symbols intentionally retain the supplied zero-size NOTYPE metadata.
 * The cookie contains zero, unlike OSAL's self-referential DSO state word. */
.section .bss.__dso_handle,"aw",%nobits
.p2align 4
.global __dso_handle
__dso_handle:
.Lcookie:
    .space 16

.section .init_array,"aw",%init_array
.p2align 2
.global __INIT_ARRAY__
__INIT_ARRAY__:
    .word -1, 0

.section .fini_array,"aw",%fini_array
.p2align 2
.global __FINI_ARRAY__
__FINI_ARRAY__:
    .word -1, nfc_ndef_finalize, 0

.section .note.GNU-stack,"",%progbits
