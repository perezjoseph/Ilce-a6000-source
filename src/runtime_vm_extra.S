/* Independent reconstruction of supplied ARM libc memory-service leaves.
 * madvise 0x99140; mremap 0x9bc20. Both use the inclusive -4096 error range.
 * SVC and the fixed-address TLS helper are explicit runtime boundaries.
 */
.syntax unified
.arch armv7-a
.text
.arm
.align 2
.extern runtime_syscall_errno_offset

.global madvise
.type madvise, %function
madvise:
    push {r7}
    mov r7, #220
    svc #0
    pop {r7}
    cmn r0, #4096
    bxcc lr
    b .Lextra_error
.size madvise, .-madvise

.align 2
.weak mremap
.type mremap, %function
mremap:
    push {r4, r7}
    /* The fifth word is transferred even when the flag does not request it. */
    ldr r4, [sp, #8]
    mov r7, #163
    svc #0
    pop {r4, r7}
    cmn r0, #4096
    bxcc lr
    b .Lextra_error
.size mremap, .-mremap

.type .Lextra_error, %function
.Lextra_error:
    rsb r1, r0, #0
    mov ip, lr
    mvn r0, #0xf000
    mov lr, pc
    sub pc, r0, #31
    ldr r2, =runtime_syscall_errno_offset
    ldr r2, [r2]
    str r1, [r0, r2]
    mvn r0, #0
    bx ip
.size .Lextra_error, .-.Lextra_error
.ltorg
