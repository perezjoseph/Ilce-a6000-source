/* Supplied unsigned division leaves: Thumb 0xc4199 and 0xc43f5, with
 * divide-by-zero handler 0xc4725. No symbol names survive for these entries
 * in the supplied ELF. Compiler helper names below are explicit integration
 * aliases for the observed ABI.
 * The stock unrolled conditional-subtract body is represented as a bounded
 * shift/subtract loop. Signed and 64-bit division are outside this unit.
 */
.syntax unified
.arch armv7-a
.thumb
.text
.align 2
.extern raise

.global runtime_unsigned_divide
.type runtime_unsigned_divide, %function
.thumb_func
runtime_unsigned_divide:
    subs r2, r1, #1
    beq .Lquotient_return
    blo .Ldivide_zero
    cmp r0, r1
    bls .Lsmall
    tst r1, r2
    beq .Lpower_two
    clz r3, r1
    clz r2, r0
    sub r3, r3, r2
    movs r2, #0
.Lsubtract:
    lsl.w ip, r1, r3
    cmp r0, ip
    adc.w r2, r2, r2
    it hs
    subhs.w r0, r0, ip
    subs r3, r3, #1
    bpl .Lsubtract
    mov r0, r2
.Lquotient_return:
    bx lr
.Lsmall:
    ite eq
    moveq r0, #1
    movne r0, #0
    bx lr
.Lpower_two:
    clz r2, r1
    rsb r2, r2, #31
    lsr.w r0, r0, r2
    bx lr
.Ldivide_zero:
    cbz r0, .Lzero_handler
    mov.w r0, #-1
.Lzero_handler:
    b runtime_unsigned_divzero
.size runtime_unsigned_divide, .-runtime_unsigned_divide

.global __aeabi_uidiv
.type __aeabi_uidiv, %function
.thumb_set __aeabi_uidiv, runtime_unsigned_divide
.global __udivsi3
.type __udivsi3, %function
.thumb_set __udivsi3, runtime_unsigned_divide

.align 2
.global runtime_unsigned_divmod
.type runtime_unsigned_divmod, %function
.thumb_func
runtime_unsigned_divmod:
    cmp r1, #0
    beq .Ldivide_zero
    /* This twelve-byte internal frame follows the supplied leaf wrapper. */
    push {r0, r1, lr}
    bl runtime_unsigned_divide
    pop {r1, r2, lr}
    mul r3, r2, r0
    sub r1, r1, r3
    bx lr
.size runtime_unsigned_divmod, .-runtime_unsigned_divmod
.global __aeabi_uidivmod
.type __aeabi_uidivmod, %function
.thumb_set __aeabi_uidivmod, runtime_unsigned_divmod

.align 2
.global runtime_unsigned_divzero
.type runtime_unsigned_divzero, %function
.thumb_func
runtime_unsigned_divzero:
    push {r1, lr}
    movs r0, #8
    bl raise
    pop {r1, pc}
.size runtime_unsigned_divzero, .-runtime_unsigned_divzero
.section .note.GNU-stack,"",%progbits
