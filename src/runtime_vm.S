/* Independently reconstructed supplied ARM glibc-2.11.2 wrappers.
 * ioctl 0x961c0; mmap/mmap64 0x98fc0/0x99010;
 * munmap/mprotect 0x99070/0x99090; brk/sbrk 0x960d0/0x9613c.
 * SVC and the fixed ARM kuser TLS entry are runtime/kernel boundaries.
 */
.syntax unified
.arch armv7-a
.text
.arm
.align 2

/* This TLS relocation is shared with the reconstructed syscall foundation. */
.extern runtime_syscall_errno_offset
.type .Lvm_error, %function
.Lvm_error:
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
.size .Lvm_error, .-.Lvm_error

.macro simple name, number
    .align 2
    .weak \name
    .type \name, %function
\name:
    push {r7}
    mov r7, #\number
    svc #0
    pop {r7}
    cmn r0, #4096
    bxcc lr
    b .Lvm_error
    .size \name, .-\name
.endm
simple ioctl, 54
simple munmap, 91
simple mprotect, 125

.align 2
.weak mmap
.type mmap, %function
mmap:
    push {r5}
    ldr r5, [sp, #8]
    push {r4}
    ldr r4, [sp, #8]
    lsls ip, r5, #20
    bne .Lmmap_unaligned
    lsr r5, r5, #12
    push {r7}
    mov r7, #192
    svc #0
    pop {r7}
.Lmmap_restore:
    pop {r4}
    pop {r5}
    cmn r0, #4096
    bxcc lr
    b .Lvm_error
.Lmmap_unaligned:
    mvn r0, #21
    b .Lmmap_restore
.size mmap, .-mmap

.align 2
.weak mmap64
.type mmap64, %function
mmap64:
    /* AAPCS places the 64-bit offset at caller SP+8, after one padding word. */
    ldr ip, [sp, #8]
    push {r5}
    ldr r5, [sp, #16]
    push {r4}
    lsls r4, ip, #20
    lsr ip, ip, #12
    lsrseq r4, r5, #12
    bne .Lmmap64_invalid
    ldr r4, [sp, #8]
    orr r5, ip, r5, lsl #20
    push {r7}
    mov r7, #192
    svc #0
    pop {r7}
    cmn r0, #4096
    pop {r4, r5}
    bxcc lr
    b .Lvm_error
.Lmmap64_invalid:
    mvn r0, #21
    pop {r4, r5}
    b .Lvm_error
.size mmap64, .-mmap64
.ltorg

.thumb
.align 2
.type .Lvm_raw, %function
.thumb_func
.Lvm_raw:
    push {r7, lr}
    mov r7, ip
    svc #0
    pop {r7, pc}
.size .Lvm_raw, .-.Lvm_raw

.align 2
.weak brk
.type brk, %function
.thumb_func
brk:
    push {r4, lr}
    mov r2, r0
    ldr r3, =__curbrk
    mov.w ip, #45
    bl .Lvm_raw
    cmn.w r0, #4096
    bhi .Lbrk_raw_error
    ldr r3, =__curbrk
    str r0, [r3]
    cmp r2, r0
    bhi .Lbrk_short
    movs r0, #0
    pop {r4, pc}
.Lbrk_short:
    mrc p15, #0, ip, c13, c0, #3
    movs r1, #12
    ldr r2, =runtime_syscall_errno_offset
    ldr r2, [r2]
    str r1, [ip, r2]
    mov.w r0, #-1
    pop {r4, pc}
.Lbrk_raw_error:
    /* Unlike the other wrappers, this supplied branch returns zero while
     * retaining errno and setting the cached break to (void *)-1. */
    rsbs r4, r0, #0
    mrc p15, #0, ip, c13, c0, #3
    ldr r2, =runtime_syscall_errno_offset
    ldr r2, [r2]
    str r4, [ip, r2]
    ldr r3, =__curbrk
    movs r0, #0
    mov.w r2, #-1
    str r2, [r3]
    pop {r4, pc}
.size brk, .-brk

.align 2
.weak sbrk
.global __sbrk
.type sbrk, %function
.thumb_func
sbrk:
    push {r4, r5, r6, lr}
    mov r5, r0
    ldr r6, =__curbrk
    ldr r4, [r6]
    cbz r4, .Lsbrk_query
    ldr r3, =runtime_vm_query_break
    ldr r3, [r3]
    cbnz r3, .Lsbrk_query
.Lsbrk_increment:
    cmp r5, #0
    beq .Lsbrk_return
    bmi .Lsbrk_negative
    adds r0, r4, r5
    bcs .Lsbrk_failure
.Lsbrk_change:
    bl brk
    cmp r0, #0
    bmi .Lsbrk_failure
.Lsbrk_return:
    mov r0, r4
    pop {r4, r5, r6, pc}
.Lsbrk_query:
    movs r0, #0
    bl brk
    cmp r0, #0
    bmi .Lsbrk_failure
    ldr r4, [r6]
    b .Lsbrk_increment
.Lsbrk_negative:
    rsbs r0, r5, #0
    cmp r4, r0
    blo .Lsbrk_failure
    adds r0, r4, r5
    b .Lsbrk_change
.Lsbrk_failure:
    mov.w r4, #-1
    b .Lsbrk_return
.size sbrk, .-sbrk
.type __sbrk, %function
.thumb_set __sbrk, sbrk
.ltorg

.bss
.align 2
.global __curbrk
.type __curbrk, %object
__curbrk:
    .space 4
.size __curbrk, 4
.data
.align 2
/* Supplied word 0xf1180 is initially 1; a nonzero value forces a fresh
 * brk(0) query on each sbrk call. Loader policy that changes it is not rebuilt. */
.global runtime_vm_query_break
.type runtime_vm_query_break, %object
runtime_vm_query_break:
    .word 1
.size runtime_vm_query_break, 4
.section .note.GNU-stack,"",%progbits
