/* Independently reconstructed from supplied ARM glibc-2.11.2.
 * syscall 0x98e80, error path 0x15540, errno 0x15740,
 * raw Thumb SVC 0x15720, identity wrappers 0x76b18..0x76bac.
 * Linux/kernel execution is supplied by the runtime. This file itself neither
 * selects real host syscalls nor supplies a kernel or process environment.
 */
.syntax unified
.arch armv7-a
.text
.align 2
.arm
.global syscall
.type syscall, %function
syscall:
    /* Seven argument words are transferred, including four caller-stack words. */
    mov ip, sp
    push {r4-r7}
    mov r7, r0
    mov r0, r1
    mov r1, r2
    mov r2, r3
    ldmia ip, {r3-r6}
    svc #0
    pop {r4-r7}
    /* The supplied routine includes -4096 in its unsigned error interval. */
    cmn r0, #4096
    bxcc lr
    b .Lsyscall_error
.size syscall, .-syscall

.type .Lsyscall_error, %function
.Lsyscall_error:
    rsb r1, r0, #0
    mov ip, lr
    /* ARM kuser TLS entry at 0xffff0fe0. Preserve the observed helper ABI. */
    mvn r0, #0xf000
    mov lr, pc
    sub pc, r0, #31
    ldr r2, =runtime_syscall_errno_offset
    ldr r2, [r2]
    str r1, [r0, r2]
    mvn r0, #0
    bx ip
.size .Lsyscall_error, .-.Lsyscall_error

.align 2
.weak getppid
.type getppid, %function
getppid:
    push {r7}
    mov r7, #64
    svc #0
    pop {r7}
    bx lr
.size getppid, .-getppid

.thumb
.align 2
.global __errno_location
.type __errno_location, %function
.thumb_func
__errno_location:
    mrc p15, #0, r0, c13, c0, #3
    ldr r3, =runtime_syscall_errno_offset
    ldr r3, [r3]
    adds r0, r0, r3
    bx lr
.size __errno_location, .-__errno_location

.align 2
.type .Lraw_svc, %function
.thumb_func
.Lraw_svc:
    push {r7, lr}
    mov r7, ip
    svc #0
    pop {r7, pc}
.size .Lraw_svc, .-.Lraw_svc

.align 2
.global getpid
.type getpid, %function
.thumb_func
getpid:
    mrc p15, #0, r2, c13, c0, #3
    sub.w r2, r2, #0x4c0
    push {lr}
    ldr r3, [r2, #0x6c]
    cmp r3, #0
    bgt .Lpid_return
    bne .Lpid_kernel
    ldr r1, [r2, #0x68]
    cbz r1, .Lpid_kernel
    mov r3, r1
    b .Lpid_return
.Lpid_kernel:
    mov.w ip, #20
    bl .Lraw_svc
    cbnz r3, .Lpid_uncached
    str r0, [r2, #0x68]
.Lpid_uncached:
    mov r3, r0
.Lpid_return:
    mov r0, r3
    pop {pc}
.size getpid, .-getpid
.global __getpid
.type __getpid, %function
.thumb_set __getpid, getpid

.macro identity name, number
    .align 2
    .weak \name
    .type \name, %function
    .thumb_func
\name:
    push {lr}
    mov.w ip, #\number
    bl .Lraw_svc
    pop {pc}
    .size \name, .-\name
.endm
identity getuid, 199
identity geteuid, 201
identity getgid, 200
identity getegid, 202

.data
.align 2
/* The dynamic loader's TLS relocation resolves to eight in this artifact.
 * Exposed for loaders/tests which provide a different static TLS placement. */
.global runtime_syscall_errno_offset
.type runtime_syscall_errno_offset, %object
runtime_syscall_errno_offset:
    .word 8
.size runtime_syscall_errno_offset, 4
.section .note.GNU-stack,"",%progbits
