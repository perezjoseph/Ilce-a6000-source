/* Minimal ARM finalizer leaf observed at stock0x498; no runtime provider body. */
.syntax unified
.arch armv7-a
.arm
.section .text.nfc_ndef_finalize,"ax",%progbits
.balign 4
.global nfc_ndef_finalize
.type nfc_ndef_finalize,%function
nfc_ndef_finalize:
    ldr r0, .Lndef_dso
    b __cxa_finalize
.Lndef_dso:
    .word __dso_handle
.size nfc_ndef_finalize, .-nfc_ndef_finalize

.section .bss.__dso_handle,"aw",%nobits
.balign 4
.global __dso_handle
.type __dso_handle,%object
__dso_handle:
    .space 4
.size __dso_handle, .-__dso_handle

.section .init_array,"aw",%init_array
.global __INIT_ARRAY__
__INIT_ARRAY__:
    .word -1, 0
.section .fini_array,"aw",%fini_array
.global __FINI_ARRAY__
__FINI_ARRAY__:
    .word -1, nfc_ndef_finalize, 0
.section .note.GNU-stack,"",%progbits
