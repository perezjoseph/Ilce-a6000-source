.syntax unified
.arch armv7-a
.text
.arm
.global etc1_finalize
.type etc1_finalize,%function
etc1_finalize:
    ldr r0, =etc1_dso_handle
    b __cxa_finalize
.size etc1_finalize, .-etc1_finalize

.bss
.balign 16
.global etc1_dso_handle
.type etc1_dso_handle,%object
etc1_dso_handle:
    .space 16
.size etc1_dso_handle, 16
.section .note.GNU-stack,"",%progbits
