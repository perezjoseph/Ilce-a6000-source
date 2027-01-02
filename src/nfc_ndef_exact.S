/* Original-layout executable stream, independently expressed as typed ARM/
 * Thumb instructions. This profile is separate from the C and PIC sources.
 * The sole encoding macro handles ADD-immediate's explicit rotation field.
 */
.syntax unified
.arch armv7-a
#include "nfc_ndef_exact_add.inc"
.section .nfc_ndef_exact,"ax",%progbits
.balign 4

.equ ndef_got, 0x10ec
.equ ndef_dso, 0x1100
.equ ndef_tnf, 0x9c8
.equ ndef_origin, 0x478
.global ndef_got, ndef_dso, ndef_tnf
.global ndef_plt_start, ndef_plt_entry, ndef_finalizer, ndef_finalizer_literal
.global ndef_get_length, ndef_generate, ndef_extract, ndef_parse
.global ndef_parse_literal, ndef_get_records, ndef_code_end

.macro ndef_at address
    /* Branch relaxation defers exact positions; the linker asserts them. */
    .global ndef_at_\address
ndef_at_\address:
.endm

.arm
ndef_plt_start:
    str lr, [sp, #-4]!
    ldr lr, .Lplt_delta
.Lplt_pc:
    add lr, pc, lr
    ldr pc, [lr, #8]!
.Lplt_delta:
    .word ndef_got - (ndef_origin + (.Lplt_pc - ndef_plt_start) + 8)
ndef_at 0x48c
ndef_plt_entry:
    ndef_add_immediate 14, 12, 15, 0, 12
    add r12, r12, #0, 20
    ldr pc, [r12, #0xc64]!

ndef_at 0x498
ndef_finalizer:
    add r0, pc, #4
    ldr r0, [r0]
    b ndef_plt_entry
ndef_finalizer_literal:
    .word ndef_dso

/* Encoded length: TNF controls type/payload presence; flag bits select widths. */
ndef_at 0x4a8
.thumb
.thumb_func
ndef_get_length:
    ldrb r2, [r0, #1]
    mov r3, r0
    and r1, r2, #7
    ands r2, r2, #7
    it ne
    movne r2, #1
    cmp r1, #5
    ite eq
    moveq r0, #0
    andne r0, r2, #1
    cbz r0, .Llength_base
    cmp r1, #6
    beq.n .Llength_base
    ldrb r1, [r3, #2]
    adds r0, r1, #2
    b.n .Llength_width
.Llength_base:
    movs r0, #2
.Llength_width:
    ldrb r1, [r3]
    tst.w r1, #0x10
    beq.n .Llength_long
    adds r0, #1
    b.n .Llength_payload
.Llength_long:
    adds r0, #4
.Llength_payload:
    cbz r2, .Llength_id
    ldr r2, [r3, #16]
    adds r0, r0, r2
.Llength_id:
    lsls r2, r1, #28
    bpl.n .Llength_return
    ldrb r1, [r3, #8]
    adds r3, r1, #1
    adds r0, r0, r3
.Llength_return:
    bx lr

/* Generation retains live field reloads and forward byte-copy ordering. */
ndef_at 0x4f0
.thumb_func
ndef_generate:
    push.w {r4, r5, r6, r7, r8, lr}
    mov r8, r3
    rsbs.w r3, r0, #1
    it lo
    movlo r3, #0
    mov r4, r0
    cmp r1, #0
    it eq
    orreq r3, r3, #1
    mov r5, r1
    mov r6, r2
    cmp r3, #0
    bne.w .Lgenerate_invalid
    rsbs.w r7, r2, #1
    it lo
    movlo r7, #0
    cmp.w r8, #0
    it eq
    orreq r7, r7, #1
    cmp r7, #0
    bne.n .Lgenerate_invalid
    ldrb r1, [r0, #1]
    cmp r1, #7
    it eq
    movweq r0, #0x221c
    beq.n .Lgenerate_return
    mov r0, r4
    bl ndef_get_length
    cmp r0, r6
    it hi
    movwhi r0, #0x2203
    bhi.n .Lgenerate_return
    str.w r0, [r8]
    ldrb.w lr, [r4, #1]
    ldrb.w r12, [r4]
    and r2, lr, #7
    bic r3, r12, #7
    orrs r2, r3
    mov r3, r5
    strb r2, [r3], #1
    ldrb r0, [r4, #1]
    ands r0, r0, #7
    ittt eq
    strbeq r0, [r5, #1]
    strbeq r0, [r3, #1]
    strbeq r0, [r3, #2]
    beq.n .Lgenerate_return
    cmp r0, #7
    beq.n .Lgenerate_invalid
    subs r2, r0, #5
    uxtb r0, r2
    add.w r2, r3, #1
    cmp r0, #1
    ittee ls
    movls r3, r7
    strbls r3, [r5, #1]
    ldrbhi r3, [r4, #2]
    strbhi r3, [r5, #1]
    it hi
    movhi r7, #1
    ldrb r1, [r4]
    add.w r3, r2, #1
    tst.w r1, #0x10
    ldr r1, [r4, #16]
    it ne
    strbne r1, [r2]
    bne.n .Lgenerate_id_width
    lsrs r1, r1, #24
    strb r1, [r2]
    ldrb.w lr, [r4, #18]
    adds r0, r3, #1
    strb.w lr, [r2, #1]
    ldrb.w r12, [r4, #17]
    strb.w r12, [r3, #1]
    ldr r3, [r4, #16]
    strb r3, [r0, #1]
    adds r3, r0, #2
ndef_at 0x5ba
.Lgenerate_id_width:
    ldrb r2, [r4]
    lsls r1, r2, #28
    itt mi
    ldrbmi r2, [r4, #8]
    strbmi r2, [r3], #1
    ldr r1, [r4, #4]
    cbz r7, .Lgenerate_id_copy
    movs r2, #0
    b.n .Lgenerate_type_test
.Lgenerate_type_loop:
    ldrb r5, [r1, r2]
    strb r5, [r3, r2]
    adds r2, #1
.Lgenerate_type_test:
    ldrb r5, [r4, #2]
    uxtb r0, r2
    cmp r5, r0
    bhi.n .Lgenerate_type_loop
    adds r3, r3, r2
.Lgenerate_id_copy:
    ldrb.w r12, [r4]
    ldr r1, [r4, #12]
    lsls.w r2, r12, #28
    bpl.n .Lgenerate_payload_copy
    movs r2, #0
    b.n .Lgenerate_id_test
.Lgenerate_id_loop:
    ldrb.w lr, [r1, r2]
    strb.w lr, [r3, r2]
    adds r2, #1
.Lgenerate_id_test:
    ldrb r5, [r4, #8]
    uxtb r0, r2
    cmp r5, r0
    bhi.n .Lgenerate_id_loop
    adds r3, r3, r2
.Lgenerate_payload_copy:
    ldr r1, [r4, #20]
    movs r2, #0
    b.n .Lgenerate_payload_test
.Lgenerate_payload_loop:
    ldrb.w r12, [r1, r2]
    strb.w r12, [r3, r2]
    adds r2, #1
.Lgenerate_payload_test:
    ldr r0, [r4, #16]
    cmp r2, r0
    blo.n .Lgenerate_payload_loop
    movs r0, #0
    b.n .Lgenerate_return
ndef_at 0x61c
.Lgenerate_invalid:
    movw r0, #0x2201
.Lgenerate_return:
    pop.w {r4, r5, r6, r7, r8, pc}

/* Private wire-field decoder; output widths and lengths are distinct. */
ndef_at 0x624
.thumb_func
ndef_extract:
    push {r4, r5, r6, r7, lr}
    ldrb r7, [r0]
    ldr r6, [sp, #20]
    and r7, r7, #7
    ldr r5, [sp, #24]
    cmp r7, #7
    ldr r4, [sp, #28]
    beq.n .Lextract_format
    cmp r7, #0
    bne.n .Lextract_nonempty
    ldrb r7, [r0, #1]
    strb r7, [r1]
    ldrb r1, [r0, #1]
    cmp r1, #0
    bne.n .Lextract_format
    adds r1, #1
    strb r1, [r2]
    ldrb r7, [r0]
    tst.w r7, #0x10
    beq.n .Lextract_empty_long
    strb r1, [r3]
    ldrb r1, [r2]
    adds r1, r0, r1
    ldrb r1, [r1, #1]
    b.n .Lextract_empty_length
.Lextract_empty_long:
    movs r1, #4
    strb r1, [r3]
    ldrb r7, [r0, #3]
    ldrb.w r12, [r0, #2]
    lsls r1, r7, #16
    ldrb r7, [r0, #5]
    add.w r1, r1, r12, lsl #24
    adds r1, r1, r7
    ldrb r7, [r0, #4]
    add.w r1, r1, r7, lsl #8
.Lextract_empty_length:
    str r1, [r6]
    cmp r1, #0
    bne.n .Lextract_format
    ldrb.w r12, [r0]
    ands r1, r12, #8
    beq.n .Lextract_no_id
    movs r1, #1
    strb r1, [r5]
    ldrb r2, [r2]
    ldrb r3, [r3]
    adds r1, r0, r2
    adds r0, r1, r3
    ldrb r0, [r0, #1]
    strb r0, [r4]
    cmp r0, #0
    beq.n .Lextract_return
    b.n .Lextract_format
ndef_at 0x69a
.Lextract_nonempty:
    subs r7, #5
    cmp r7, #1
    ldrb r7, [r0, #1]
    bhi.n .Lextract_type_store
    cmp r7, #0
    bne.n .Lextract_format
.Lextract_type_store:
    strb r7, [r1]
    movs r1, #1
    strb r1, [r2]
    ldrb.w r12, [r0]
    lsls.w r1, r12, #27
    bpl.n .Lextract_long
    movs r1, #1
    strb r1, [r3]
    ldrb r1, [r2]
    adds r1, r0, r1
    ldrb r1, [r1, #1]
    b.n .Lextract_length_store
.Lextract_long:
    movs r1, #4
    strb r1, [r3]
    ldrb r7, [r0, #3]
    ldrb.w r12, [r0, #2]
    lsls r1, r7, #16
    ldrb r7, [r0, #5]
    add.w r1, r1, r12, lsl #24
    adds r1, r1, r7
    ldrb r7, [r0, #4]
    add.w r1, r1, r7, lsl #8
.Lextract_length_store:
    str r1, [r6]
    ldrb.w r12, [r0]
    ands r1, r12, #8
    beq.n .Lextract_no_id
    movs r1, #1
    strb r1, [r5]
    ldrb r2, [r2]
    ldrb r3, [r3]
    adds r1, r0, r2
    adds r0, r1, r3
    ldrb r3, [r0, #1]
    movs r0, #0
    strb r3, [r4]
    b.n .Lextract_return
.Lextract_no_id:
    strb r1, [r5]
    mov r0, r1
    strb r1, [r4]
    b.n .Lextract_return
.Lextract_format:
    movw r0, #0x221c
.Lextract_return:
    pop {r4, r5, r6, r7, pc}
    nop.n

/* Record parse: derive flags, call decoder, then retain partial output writes. */
ndef_at 0x70c
.thumb_func
ndef_parse:
    rsbs.w r3, r0, #1
    it lo
    movlo r3, #0
    cmp r1, #0
    it eq
    orreq r3, r3, #1
    push {r4, r5, r6, lr}
    mov r4, r0
    sub sp, #32
    mov r5, r1
    cmp r3, #0
    bne.n .Lparse_invalid
    strb.w r3, [sp, #31]
    strb.w r3, [sp, #30]
    strb.w r3, [sp, #29]
    strb.w r3, [sp, #28]
    strb.w r3, [sp, #27]
    str r3, [sp, #20]
    ldrb r2, [r1]
    lsls r1, r2, #25
    and r3, r2, #0x80
    bpl.n .Lparse_chunk_flag
    cmp r3, #0
    ite ne
    movne r3, #0xc0
    moveq r3, #0x40
.Lparse_chunk_flag:
    lsls r0, r2, #26
    it mi
    orrmi r3, r3, #0x20
    lsls r1, r2, #27
    it mi
    orrmi r3, r3, #0x10
    lsls r2, r2, #28
    it mi
    orrmi r3, r3, #8
    strb r3, [r4]
    ldr.n r3, .Lparse_literal
    ldrb r0, [r5]
.Lparse_pc:
    add r3, pc
    and r2, r0, #7
    ldrb r3, [r3, r2]
    cmp r3, #255
    beq.n .Lparse_invalid
    strb r3, [r4, #1]
    add r1, sp, #20
    add r2, sp, #28
    str r1, [sp]
    str r2, [sp, #4]
    add.w r0, sp, #27
    add.w r1, sp, #29
    str r0, [sp, #8]
    add.w r2, sp, #30
    mov r0, r5
    add.w r3, sp, #31
    bl ndef_extract
    ldr r3, [sp, #20]
    ldrb.w r6, [sp, #31]
    ldrb.w r1, [sp, #28]
    ldrb.w r2, [sp, #29]
    adds r1, r6, r1
    ldrb.w r6, [sp, #30]
    str r3, [r4, #16]
    adds r1, #1
    ldrb.w r3, [sp, #27]
    adds r1, r1, r6
    adds r5, r5, r1
    strb r2, [r4, #2]
    str r5, [r4, #4]
    adds r5, r5, r2
    strb r3, [r4, #8]
    cbz r3, .Lparse_payload_pointer
    str r5, [r4, #12]
.Lparse_payload_pointer:
    adds r3, r5, r3
    str r3, [r4, #20]
    b.n .Lparse_return
.Lparse_invalid:
    movw r0, #0x2201
.Lparse_return:
    add sp, #32
    pop {r4, r5, r6, pc}
    nop.n
ndef_at 0x7d8
ndef_parse_literal:
.Lparse_literal:
    .word ndef_tnf - (ndef_origin + (.Lparse_pc - ndef_plt_start) + 4)

/* Remaining record-sequence body follows at its original label. */
ndef_at 0x7dc
.thumb_func
ndef_get_records:
    push.w {r4, r5, r6, r7, r8, r9, r10, r11, lr}
    mov r7, r3
    sub sp, #60
    rsbs.w r3, r0, #1
    it lo
    movlo r3, #0
    cmp r1, #0
    it eq
    orreq r3, r3, #1
    mov r5, r0
    mov r11, r1
    mov r10, r2
    ldr r6, [sp, #96]
    cmp r3, #0
    bne.w .Lrecords_invalid
    cmp r6, #0
    beq.w .Lrecords_invalid
    strb.w r3, [sp, #55]
    strb.w r3, [sp, #54]
    strb.w r3, [sp, #53]
    strb.w r3, [sp, #52]
    strb.w r3, [sp, #51]
    str r3, [sp, #44]
    ldr r3, [r6]
    cbz r3, .Lrecords_counting
    cmp r7, #0
    beq.w .Lrecords_invalid
.Lrecords_counting:
    mov.w r8, #1
    cmp.w r10, #0
    beq.n .Lrecords_first_header
    rsbs.w r8, r3, #1
    it lo
    movlo.w r8, #0
.Lrecords_first_header:
    ldrb r2, [r5]
    lsls r0, r2, #24
    bpl.n .Lrecords_bad_first
    and r3, r2, #7
    cmp r3, #7
    beq.n .Lrecords_bad_first
    and r2, r2, #6
    cmp r2, #6
    bne.n .Lrecords_first_type
.Lrecords_bad_first:
    movs r3, #0
    b.n .Lrecords_bad_first_store
.Lrecords_first_type:
    cmp r3, #5
    beq.w .Lrecords_initialize
    cmp r3, #0
    beq.w .Lrecords_initialize
    ldrb r3, [r5, #1]
    cmp r3, #0
    bne.w .Lrecords_initialize
.Lrecords_bad_first_store:
    str r3, [r6]
    movw r0, #0x221c
    b.n .Lrecords_return
ndef_at 0x872
.Lrecords_loop:
    cmp r5, #0
    beq.w .Lrecords_done
    ldrb r0, [r5]
    and r3, r0, #0x60
    cmp r3, #0x60
    beq.w .Lrecords_format
    cbnz r6, .Lrecords_decode
    ldr.w r1, [r8]
    cmp r4, r1
    bhs.w .Lrecords_done
    cmp.w r10, #0
    bne.n .Lrecords_store_pointer
    /* Contradictory branch retained exactly; no optimizer removes it. */
    mov r6, r8
    movw r0, #0x2201
    b.n .Lrecords_store_count
.Lrecords_store_pointer:
    str.w r5, [r10, r4, lsl #2]
.Lrecords_decode:
    ldr r0, [sp, #28]
    mov r1, r12
    ldr r3, [sp, #32]
    ldr r2, [sp, #36]
    str r0, [sp]
    mov r0, r5
    str r3, [sp, #4]
    str r2, [sp, #8]
    ldr r3, [sp, #24]
    ldr r2, [sp, #20]
    str.w r12, [sp, #16]
    bl ndef_extract
    ldr.w r12, [sp, #16]
    cmp r0, #0
    bne.n .Lrecords_keep_status
    cbnz r6, .Lrecords_previous
    ldrb.w lr, [r5]
    lsls.w r1, lr, #26
    itee pl
    strbpl r6, [r7, r4]
    movmi.w lr, #1
    strbmi.w lr, [r7, r4]
.Lrecords_previous:
    cbz r4, .Lrecords_size
    ldrb r3, [r5]
    and r1, r3, #0x28
    cmp r1, #0x28
    bne.n .Lrecords_check_begin
    and r2, r3, #7
    cmp r2, #6
    beq.n .Lrecords_format
.Lrecords_check_begin:
    lsls r2, r3, #24
    bmi.n .Lrecords_format
    cbnz r6, .Lrecords_size
    adds r1, r7, r4
    ldrb r2, [r1, #-1]
    cmp r2, #1
    bne.n .Lrecords_previous_plain
    and r3, r3, #7
    cmp r3, #6
    beq.n .Lrecords_previous_chunk
    b.n .Lrecords_format
.Lrecords_previous_plain:
    cbnz r2, .Lrecords_size
    and lr, r3, #7
    cmp.w lr, #6
    bne.n .Lrecords_size
    b.n .Lrecords_format
.Lrecords_previous_chunk:
    ldrb r2, [r7, r4]
    cbnz r2, .Lrecords_size
    ldrb.w r1, [sp, #53]
    cmp r1, #0
    bne.n .Lrecords_format
    ldrb.w r3, [sp, #51]
    cmp r3, #0
    bne.n .Lrecords_format
ndef_at 0x92c
.Lrecords_size:
    ldr r3, [sp, #44]
    ldrb.w r2, [sp, #55]
    adds r1, r3, #1
    adds r3, r1, r2
    ldrb.w r2, [sp, #52]
    adds r1, r3, r2
    ldrb.w r2, [sp, #53]
    adds r3, r1, r2
    ldrb.w r2, [sp, #51]
    adds r1, r3, r2
    ldrb.w r2, [sp, #54]
    adds r3, r1, r2
    add r9, r3
    cmp r9, r11
    bne.n .Lrecords_not_equal_end
    ldrb.w r12, [r5]
    mov r6, r8
    lsls.w r3, r12, #25
    bpl.n .Lrecords_format_status
    adds r4, #1
    b.n .Lrecords_store_count
.Lrecords_not_equal_end:
    bhi.n .Lrecords_format
    ldrb.w lr, [r5]
    add.w r4, r4, #1
    tst.w lr, #0x40
    bne.n .Lrecords_keep_status
    adds r5, r5, r3
    b.n .Lrecords_test
ndef_at 0x978
.Lrecords_initialize:
    add.w r0, sp, #55
    mov.w r9, #0
    str r0, [sp, #24]
    mov r0, r6
    mov r4, r9
    mov r6, r8
    add.w r12, sp, #53
    mov r8, r0
    add.w r1, sp, #54
    add r3, sp, #44
    str r1, [sp, #20]
    add r2, sp, #52
    add.w r1, sp, #51
    str r3, [sp, #28]
    str r2, [sp, #32]
    str r1, [sp, #36]
.Lrecords_test:
    cmp r9, r11
    blo.w .Lrecords_loop
.Lrecords_done:
    mov r6, r8
    movs r0, #0
    b.n .Lrecords_store_count
.Lrecords_format:
    mov r6, r8
.Lrecords_format_status:
    movw r0, #0x221c
    b.n .Lrecords_store_count
.Lrecords_keep_status:
    mov r6, r8
.Lrecords_store_count:
    str r4, [r6]
    b.n .Lrecords_return
.Lrecords_invalid:
    movw r0, #0x2201
.Lrecords_return:
    add sp, #60
    pop.w {r4, r5, r6, r7, r8, r9, r10, r11, pc}
    nop.n
ndef_at 0x9c8
ndef_code_end:

.section .note.GNU-stack,"",%progbits
