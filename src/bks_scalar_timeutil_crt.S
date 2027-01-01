/* Independent finalizer and own DSO identity for the supplied time adapter. */
.syntax unified
.arch armv7-a
.arm
.text
.balign 4
.global bks_scalar_timeutil_finalize
.type bks_scalar_timeutil_finalize,%function
bks_scalar_timeutil_finalize:
    add r0, pc, #4
    ldr r0, [r0]
    b __cxa_finalize
    .word bks_scalar_timeutil_dso_handle
.size bks_scalar_timeutil_finalize, .-bks_scalar_timeutil_finalize

.bss
.balign 16
.global bks_scalar_timeutil_dso_handle
.type bks_scalar_timeutil_dso_handle,%object
bks_scalar_timeutil_dso_handle:
    .space 16
.size bks_scalar_timeutil_dso_handle, .-bks_scalar_timeutil_dso_handle
.section .note.GNU-stack,"",%progbits
