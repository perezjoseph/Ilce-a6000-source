/* Complete supplied private lock-wait body: Thumb 0xa598d..0xa59e1.
 * R0 addresses a 32-bit lock. State 2 records contention; a successful
 * transition from 0 to 2 acquires it. The initial state-2 path waits first.
 * Kuser compare/exchange at 0xffff0fc0 reports success in the carry flag.
 * Its implementation and futex scheduling remain runtime/kernel boundaries.
 * The observed return value is the input pointer; C callers may ignore it.
 */
.syntax unified
.arch armv7-a
.thumb
.text
.align 2
.global runtime_lock_wait_private
.type runtime_lock_wait_private, %function
.thumb_func
runtime_lock_wait_private:
    push {r4, r5, r6, lr}
    mov r6, r0
    ldr r5, [r0]
    cmp r5, #2
    beq .Lwait_initial_contended
.Lexchange_observed:
    movs r1, #2
    mov r2, r6
    mov r4, r5
.Lexchange_retry:
    ldr r3, [r2]
    cmp r3, r4
    bne .Lexchange_complete
    mov r0, r4
    movw r3, #0xfc0
    movt r3, #0xffff
    blx r3
    bcc .Lexchange_retry
    mov r3, r4
.Lexchange_complete:
    movs r1, #128
    movs r2, #2
    cmp r3, r5
    mov r0, r6
    mov.w ip, #240
    mov.w r3, #0
    bne .Lreload
    cbz r5, .Lacquired
    bl .Llock_raw_svc
.Lreload:
    ldr r5, [r6]
    b .Lexchange_observed
.Lacquired:
    pop {r4, r5, r6, pc}
.Lwait_initial_contended:
    movs r1, #128
    mov r2, r5
    movs r3, #0
    mov.w ip, #240
    bl .Llock_raw_svc
    b .Lreload
.size runtime_lock_wait_private, .-runtime_lock_wait_private

/* Explicit integration alias, not a name recovered from the stripped entry. */
.global runtime_environment_lock_wait
.type runtime_environment_lock_wait, %function
.thumb_set runtime_environment_lock_wait, runtime_lock_wait_private

/* Same complete raw Thumb leaf observed at 0x15721. It deliberately performs
 * no errno translation and preserves the caller's R7 and return address.
 */
.align 2
.type .Llock_raw_svc, %function
.thumb_func
.Llock_raw_svc:
    push {r7, lr}
    mov r7, ip
    svc #0
    pop {r7, pc}
.size .Llock_raw_svc, .-.Llock_raw_svc
.section .note.GNU-stack,"",%progbits
