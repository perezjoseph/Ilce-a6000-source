/* Supplied Thumb 0x56745..0x56803: private locking free wrapper.
 * Input R0 is the user pointer, eight bytes beyond the chunk header.
 * The TP-relative arena word uses -1 to request the unlocked path.
 * Kuser CAS preserves R1/R2 and returns success in carry; kernel futex
 * effects remain explicit. Public free and initialization are separate.
 */
.syntax unified
.arch armv7-a
.thumb
.text
.align 2
.global runtime_allocator_free_locked
.type runtime_allocator_free_locked, %function
.thumb_func
runtime_allocator_free_locked:
    push {r4, r5, r6, lr}
    cmp r0, #0
    beq .Lfree_return
    sub.w r4, r0, #8
    ldr r1, [r4, #4]
    tst.w r1, #2
    bne .Lfree_mapped
    tst.w r1, #4
    bne .Lfree_nonmain
    ldr r5, =runtime_allocator_main_arena
    b .Lfree_tls
.Lfree_nonmain:
    lsr.w r2, r4, #20
    lsl.w r2, r2, #20
    ldr r5, [r2]
.Lfree_tls:
    mrc p15, #0, r2, c13, c0, #3
    ldr r3, =runtime_allocator_arena_tls_offset
    ldr r3, [r3]
    ldr r1, [r2, r3]
    cmp.w r1, #-1
    beq .Lfree_unlocked
.Lfree_acquire:
    mov r2, r5
    ldr r3, [r2]
    cbnz r3, .Lfree_wait
    movs r0, #0
    movs r1, #1
    movw r3, #0xfc0
    movt r3, #0xffff
    blx r3
    bcc .Lfree_acquire
    b .Lfree_acquired
.Lfree_wait:
    mov r0, r5
    bl runtime_lock_wait_private
.Lfree_acquired:
    mov r0, r5
    mov r1, r4
    bl runtime_allocator_free_core
.Lfree_release:
    ldr r6, [r5]
.Lfree_release_retry:
    ldr r3, [r5]
    cmp r3, r6
    bne .Lfree_release
    mov r0, r6
    movs r1, #0
    mov r2, r5
    movw r3, #0xfc0
    movt r3, #0xffff
    blx r3
    bcc .Lfree_release_retry
    cmp r6, #1
    ble .Lfree_return
    mov r0, r5
    movs r1, #129
    movs r2, #1
    movs r3, #0
    mov.w ip, #240
    bl .Lfree_raw_futex
.Lfree_return:
    pop {r4, r5, r6, pc}
.Lfree_mapped:
    mov r0, r4
    pop {r4, r5, r6, lr}
    b runtime_allocator_release_mapped
.Lfree_unlocked:
    mov r0, r5
    mov r1, r4
    pop {r4, r5, r6, lr}
    b runtime_allocator_free_core
.size runtime_allocator_free_locked, .-runtime_allocator_free_locked

/* Same raw SVC contract as supplied leaf 0x15721: no errno translation. */
.align 2
.type .Lfree_raw_futex, %function
.thumb_func
.Lfree_raw_futex:
    push {r7, lr}
    mov r7, ip
    svc #0
    pop {r7, pc}
.size .Lfree_raw_futex, .-.Lfree_raw_futex
.ltorg

.data
.align 2
.global runtime_allocator_arena_tls_offset
.type runtime_allocator_arena_tls_offset, %object
runtime_allocator_arena_tls_offset:
    .word 24
.size runtime_allocator_arena_tls_offset, 4
.section .note.GNU-stack,"",%progbits
