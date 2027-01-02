/* The supplied 16-byte ARM finalizer, independent of the Thumb writer. */
.syntax unified
.arch armv7-a
.arm
.text
.balign 4
.global snsc_boottime_finalize
.type snsc_boottime_finalize,%function
snsc_boottime_finalize:
    add r0, pc, #4
    ldr r0, [r0]
    b __cxa_finalize
    .word snsc_boottime_dso_handle
.size snsc_boottime_finalize, .-snsc_boottime_finalize

.bss
.balign 16
.global snsc_boottime_dso_handle
.type snsc_boottime_dso_handle,%object
snsc_boottime_dso_handle:
    .space 16
.size snsc_boottime_dso_handle, .-snsc_boottime_dso_handle
.section .note.GNU-stack,"",%progbits
