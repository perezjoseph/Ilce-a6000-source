/* Original-layout ETC1 instructions, independently reconstructed and
 * functionally checked in the companion C sources. No code bytes are imported. */
.syntax unified
.arch armv7-a
.section .etc1_code,"ax",%progbits
.global etc1_code_origin
.equ etc1_code_origin, 0x5a4
.global etc1_rodata
.equ etc1_rodata, 0x1224
.global etc1_delta_map
.equ etc1_delta_map, 0x1224
.global etc1_modifiers
.equ etc1_modifiers, 0x1244
.global etc1_pkm_signature
.equ etc1_pkm_signature, 0x12c4
.global etc1_height_masks
.equ etc1_height_masks, 0x12cc
.global etc1_width_masks
.equ etc1_width_masks, 0x12d8
.global etc1_guard_got
.equ etc1_guard_got, 0x20dc
.global etc1_pltgot
.equ etc1_pltgot, 0x20e0
.global etc1_dso_handle
.equ etc1_dso_handle, 0x2100
.global etc1_preferred_base
.equ etc1_preferred_base, 0x1fb00000
.macro etc1_add_immediate condition, destination, base, immediate, rotation
.if (\condition < 0) || (\condition > 14)
.error "ADD condition outside bound"
.endif
.if (\destination < 0) || (\destination > 14)
.error "ADD destination outside bound"
.endif
.if (\base < 0) || (\base > 15)
.error "ADD base outside bound"
.endif
.if (\immediate < 0) || (\immediate > 255)
.error "ADD immediate outside bound"
.endif
.if (\rotation < 0) || (\rotation > 30) || ((\rotation % 2) != 0)
.error "ADD rotation must be an even value 0..30"
.endif
.word ((\condition << 28) | (1 << 25) | (4 << 21) | (\base << 16) | (\destination << 12) | ((\rotation / 2) << 8) | \immediate)
.endm
.global etc1_code_start
.global etc1_plt_start
etc1_code_start:
.Letc1_start:
etc1_plt_start:
.arm
.global etc1_at_05a4
.Letc1_05a4:
etc1_at_05a4:
    str	lr, [sp, #-0x4]!
.global etc1_at_05a8
.Letc1_05a8:
etc1_at_05a8:
    ldr	lr, .Letc1_05b4
.global etc1_at_05ac
.Letc1_05ac:
etc1_at_05ac:
    add	lr, pc, lr
.global etc1_at_05b0
.Letc1_05b0:
etc1_at_05b0:
    ldr	pc, [lr, #0x8]!
.global etc1_at_05b4
.Letc1_05b4:
etc1_at_05b4:
    .word etc1_pltgot - (etc1_code_origin + (.Letc1_05b4 - .Letc1_start))

.global etc1_memcpy_plt
.type etc1_memcpy_plt, %function
etc1_memcpy_plt:
.global etc1_at_05b8
.Letc1_05b8:
etc1_at_05b8:
    etc1_add_immediate 14, 12, 15, 0, 12
.global etc1_at_05bc
.Letc1_05bc:
etc1_at_05bc:
    add	r12, r12, #4096
.global etc1_at_05c0
.Letc1_05c0:
etc1_at_05c0:
    ldr	pc, [r12, #0xb2c]!

.global etc1_memcmp_plt
.type etc1_memcmp_plt, %function
etc1_memcmp_plt:
.global etc1_at_05c4
.Letc1_05c4:
etc1_at_05c4:
    etc1_add_immediate 14, 12, 15, 0, 12
.global etc1_at_05c8
.Letc1_05c8:
etc1_at_05c8:
    add	r12, r12, #4096
.global etc1_at_05cc
.Letc1_05cc:
etc1_at_05cc:
    ldr	pc, [r12, #0xb24]!

.global etc1_failure_plt
.type etc1_failure_plt, %function
etc1_failure_plt:
.global etc1_at_05d0
.Letc1_05d0:
etc1_at_05d0:
    etc1_add_immediate 14, 12, 15, 0, 12
.global etc1_at_05d4
.Letc1_05d4:
etc1_at_05d4:
    add	r12, r12, #4096
.global etc1_at_05d8
.Letc1_05d8:
etc1_at_05d8:
    ldr	pc, [r12, #0xb1c]!

.global etc1_finalize_plt
.type etc1_finalize_plt, %function
etc1_finalize_plt:
.global etc1_at_05dc
.Letc1_05dc:
etc1_at_05dc:
    etc1_add_immediate 14, 12, 15, 0, 12
.global etc1_at_05e0
.Letc1_05e0:
etc1_at_05e0:
    add	r12, r12, #4096
.global etc1_at_05e4
.Letc1_05e4:
etc1_at_05e4:
    ldr	pc, [r12, #0xb14]!

.global etc1_finalizer
.type etc1_finalizer, %function
etc1_finalizer:
.global etc1_at_05e8
.Letc1_05e8:
etc1_at_05e8:
    add	r0, pc, #4
.global etc1_at_05ec
.Letc1_05ec:
etc1_at_05ec:
    ldr	r0, [r0]
.global etc1_at_05f0
.Letc1_05f0:
etc1_at_05f0:
    b	.Letc1_05dc
.global etc1_finalizer_literal
etc1_finalizer_literal:
.global etc1_at_05f4
.Letc1_05f4:
etc1_at_05f4:
    .word etc1_preferred_base + etc1_dso_handle
.thumb

.global etc1_decode_half
.type etc1_decode_half, %function
.thumb_func
etc1_decode_half:
.global etc1_at_05f8
.Letc1_05f8:
etc1_at_05f8:
    push.w	{r0, r1, r2, r4, r5, r6, r7, r8, r9, r10, r11, lr}
.global etc1_at_05fc
.Letc1_05fc:
etc1_at_05fc:
    ldrb.w	r6, [sp, #0x38]
.global etc1_at_0600
.Letc1_0600:
etc1_at_0600:
    ldr.w	r11, [sp, #0x34]
.global etc1_at_0604
.Letc1_0604:
etc1_at_0604:
    ldrb.w	r12, [sp, #0x3c]
.global etc1_at_0608
.Letc1_0608:
etc1_at_0608:
    mov.n	r7, r6
.global etc1_at_060a
.Letc1_060a:
etc1_at_060a:
    cbz	r6, .Letc1_061c
.global etc1_at_060c
.Letc1_060c:
etc1_at_060c:
    cmp.w	r12, #0x0
.global etc1_at_0610
.Letc1_0610:
etc1_at_0610:
    ite	eq
.global etc1_at_0612
.Letc1_0612:
etc1_at_0612:
    moveq.n	r6, r12
.global etc1_at_0614
.Letc1_0614:
etc1_at_0614:
    movne.n	r6, #0x2
.global etc1_at_0616
.Letc1_0616:
etc1_at_0616:
    ite	ne
.global etc1_at_0618
.Letc1_0618:
etc1_at_0618:
    movne.n	r7, #0x0
.global etc1_at_061a
.Letc1_061a:
etc1_at_061a:
    moveq.n	r7, #0x2
.global etc1_at_061c
.Letc1_061c:
etc1_at_061c:
    movs.n	r4, #0x0
.global etc1_at_061e
.Letc1_061e:
etc1_at_061e:
    str.n	r3, [sp, #0x4]
.global etc1_at_0620
.Letc1_0620:
etc1_at_0620:
    add.w	r5, r7, r4, asr #1
.global etc1_at_0624
.Letc1_0624:
etc1_at_0624:
    and	r8, r4, #0x1
.global etc1_at_0628
.Letc1_0628:
etc1_at_0628:
    cmp.w	r12, #0x0
.global etc1_at_062c
.Letc1_062c:
etc1_at_062c:
    bne.n	.Letc1_0636
.global etc1_at_062e
.Letc1_062e:
etc1_at_062e:
    add.w	r5, r7, r4, asr #2
.global etc1_at_0632
.Letc1_0632:
etc1_at_0632:
    and	r8, r4, #0x3
.global etc1_at_0636
.Letc1_0636:
etc1_at_0636:
    add.n	r8, r6
.global etc1_at_0638
.Letc1_0638:
etc1_at_0638:
    add.w	r10, r8, r5, lsl #2
.global etc1_at_063c
.Letc1_063c:
etc1_at_063c:
    add.w	r3, r10, #0xf
.global etc1_at_0640
.Letc1_0640:
etc1_at_0640:
    add.w	r5, r5, r8, lsl #2
.global etc1_at_0644
.Letc1_0644:
etc1_at_0644:
    lsr.w	r9, r11, r3
.global etc1_at_0648
.Letc1_0648:
etc1_at_0648:
    lsr.w	r3, r11, r10
.global etc1_at_064c
.Letc1_064c:
etc1_at_064c:
    and	r10, r3, #0x1
.global etc1_at_0650
.Letc1_0650:
etc1_at_0650:
    and	r9, r9, #0x2
.global etc1_at_0654
.Letc1_0654:
etc1_at_0654:
    ldr.n	r3, [sp, #0x30]
.global etc1_at_0656
.Letc1_0656:
etc1_at_0656:
    orr.w	r9, r9, r10
.global etc1_at_065a
.Letc1_065a:
etc1_at_065a:
    ldr.w	r9, [r3, r9, lsl #2]
.global etc1_at_065e
.Letc1_065e:
etc1_at_065e:
    movs.n	r3, #0x3
.global etc1_at_0660
.Letc1_0660:
etc1_at_0660:
    mul	r5, r3, r5
.global etc1_at_0664
.Letc1_0664:
etc1_at_0664:
    adds.w	r8, r9, r1
.global etc1_at_0668
.Letc1_0668:
etc1_at_0668:
    it	mi
.global etc1_at_066a
.Letc1_066a:
etc1_at_066a:
    movmi.w	r8, #0x0
.global etc1_at_066e
.Letc1_066e:
etc1_at_066e:
    add.w	r10, r0, r5
.global etc1_at_0672
.Letc1_0672:
etc1_at_0672:
    bmi.n	.Letc1_0682
.global etc1_at_0674
.Letc1_0674:
etc1_at_0674:
    cmp.w	r8, #0xff
.global etc1_at_0678
.Letc1_0678:
etc1_at_0678:
    it	ge
.global etc1_at_067a
.Letc1_067a:
etc1_at_067a:
    movge.w	r8, #0xff
.global etc1_at_067e
.Letc1_067e:
etc1_at_067e:
    uxtb.w	r8, r8
.global etc1_at_0682
.Letc1_0682:
etc1_at_0682:
    strb.w	r8, [r0, r5]
.global etc1_at_0686
.Letc1_0686:
etc1_at_0686:
    adds.w	r5, r9, r2
.global etc1_at_068a
.Letc1_068a:
etc1_at_068a:
    add.w	r8, r10, #0x1
.global etc1_at_068e
.Letc1_068e:
etc1_at_068e:
    bpl.n	.Letc1_0694
.global etc1_at_0690
.Letc1_0690:
etc1_at_0690:
    movs.n	r5, #0x0
.global etc1_at_0692
.Letc1_0692:
etc1_at_0692:
    b.n	.Letc1_069c
.global etc1_at_0694
.Letc1_0694:
etc1_at_0694:
    cmp.n	r5, #0xff
.global etc1_at_0696
.Letc1_0696:
etc1_at_0696:
    it	ge
.global etc1_at_0698
.Letc1_0698:
etc1_at_0698:
    movge.n	r5, #0xff
.global etc1_at_069a
.Letc1_069a:
etc1_at_069a:
    uxtb.n	r5, r5
.global etc1_at_069c
.Letc1_069c:
etc1_at_069c:
    strb.w	r5, [r10, #0x1]
.global etc1_at_06a0
.Letc1_06a0:
etc1_at_06a0:
    ldr.n	r3, [sp, #0x4]
.global etc1_at_06a2
.Letc1_06a2:
etc1_at_06a2:
    adds.w	r9, r9, r3
.global etc1_at_06a6
.Letc1_06a6:
etc1_at_06a6:
    it	mi
.global etc1_at_06a8
.Letc1_06a8:
etc1_at_06a8:
    movmi.w	r9, #0x0
.global etc1_at_06ac
.Letc1_06ac:
etc1_at_06ac:
    bmi.n	.Letc1_06bc
.global etc1_at_06ae
.Letc1_06ae:
etc1_at_06ae:
    cmp.w	r9, #0xff
.global etc1_at_06b2
.Letc1_06b2:
etc1_at_06b2:
    it	ge
.global etc1_at_06b4
.Letc1_06b4:
etc1_at_06b4:
    movge.w	r9, #0xff
.global etc1_at_06b8
.Letc1_06b8:
etc1_at_06b8:
    uxtb.w	r9, r9
.global etc1_at_06bc
.Letc1_06bc:
etc1_at_06bc:
    adds.n	r4, #0x1
.global etc1_at_06be
.Letc1_06be:
etc1_at_06be:
    strb.w	r9, [r8, #0x1]
.global etc1_at_06c2
.Letc1_06c2:
etc1_at_06c2:
    cmp.n	r4, #0x8
.global etc1_at_06c4
.Letc1_06c4:
etc1_at_06c4:
    bne.n	.Letc1_0620
.global etc1_at_06c6
.Letc1_06c6:
etc1_at_06c6:
    pop.w	{r1, r2, r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
.global etc1_at_06ca
.Letc1_06ca:
etc1_at_06ca:
    nop.n

.global etc1_decode_block
.type etc1_decode_block, %function
.thumb_func
etc1_decode_block:
.global etc1_at_06cc
.Letc1_06cc:
etc1_at_06cc:
    push.w	{r4, r5, r6, r7, r8, r9, r10, r11, lr}
.global etc1_at_06d0
.Letc1_06d0:
etc1_at_06d0:
    ldrb.w	r12, [r0]
.global etc1_at_06d4
.Letc1_06d4:
etc1_at_06d4:
    ldrb.w	r11, [r0, #0x1]
.global etc1_at_06d8
.Letc1_06d8:
etc1_at_06d8:
    mov.n	r8, r1
.global etc1_at_06da
.Letc1_06da:
etc1_at_06da:
    ldrb.w	lr, [r0, #0x3]
.global etc1_at_06de
.Letc1_06de:
etc1_at_06de:
    sub.n	sp, #0x14
.global etc1_at_06e0
.Letc1_06e0:
etc1_at_06e0:
    ldrb.n	r7, [r0, #0x5]
.global etc1_at_06e2
.Letc1_06e2:
etc1_at_06e2:
    ldrb.w	r9, [r0, #0x2]
.global etc1_at_06e6
.Letc1_06e6:
etc1_at_06e6:
    orr.w	r10, lr, r12, lsl #24
.global etc1_at_06ea
.Letc1_06ea:
etc1_at_06ea:
    ldrb.n	r5, [r0, #0x4]
.global etc1_at_06ec
.Letc1_06ec:
etc1_at_06ec:
    orr.w	r4, r10, r11, lsl #16
.global etc1_at_06f0
.Letc1_06f0:
etc1_at_06f0:
    lsls.n	r2, r7, #0x10
.global etc1_at_06f2
.Letc1_06f2:
etc1_at_06f2:
    ldrb.n	r1, [r0, #0x7]
.global etc1_at_06f4
.Letc1_06f4:
etc1_at_06f4:
    orr.w	r4, r4, r9, lsl #8
.global etc1_at_06f8
.Letc1_06f8:
etc1_at_06f8:
    ldrb.n	r3, [r0, #0x6]
.global etc1_at_06fa
.Letc1_06fa:
etc1_at_06fa:
    orr.w	r6, r2, r5, lsl #24
.global etc1_at_06fe
.Letc1_06fe:
etc1_at_06fe:
    orrs.n	r6, r1
.global etc1_at_0700
.Letc1_0700:
etc1_at_0700:
    tst.w	r4, #0x2
.global etc1_at_0704
.Letc1_0704:
etc1_at_0704:
    orr.w	r6, r6, r3, lsl #8
.global etc1_at_0708
.Letc1_0708:
etc1_at_0708:
    lsr.w	r9, r4, #0x18
.global etc1_at_070c
.Letc1_070c:
etc1_at_070c:
    lsr.w	r10, r4, #0x10
.global etc1_at_0710
.Letc1_0710:
etc1_at_0710:
    lsr.w	r11, r4, #0x8
.global etc1_at_0714
.Letc1_0714:
etc1_at_0714:
    beq.n	.Letc1_077c
.global etc1_at_0716
.Letc1_0716:
etc1_at_0716:
    ldr.w	r12, .Letc1_07f0
.global etc1_at_071a
.Letc1_071a:
etc1_at_071a:
    and	r3, r9, #0x7
.global etc1_at_071e
.Letc1_071e:
etc1_at_071e:
    lsrs.n	r0, r4, #0x1b
.global etc1_at_0720
.Letc1_0720:
etc1_at_0720:
    and	r11, r11, #0x7
.global etc1_at_0724
.Letc1_0724:
etc1_at_0724:
    add.n	r12, pc
.global etc1_at_0726
.Letc1_0726:
etc1_at_0726:
    lsls.n	r1, r0, #0x3
.global etc1_at_0728
.Letc1_0728:
etc1_at_0728:
    ldr.w	r5, [r12, r3, lsl #2]
.global etc1_at_072c
.Letc1_072c:
etc1_at_072c:
    and	r3, r10, #0x7
.global etc1_at_0730
.Letc1_0730:
etc1_at_0730:
    orr.w	r1, r1, r0, lsr #2
.global etc1_at_0734
.Letc1_0734:
etc1_at_0734:
    adds.n	r7, r0, r5
.global etc1_at_0736
.Letc1_0736:
etc1_at_0736:
    ubfx	r0, r4, #0x13, #0x5
.global etc1_at_073a
.Letc1_073a:
etc1_at_073a:
    ldr.w	r5, [r12, r3, lsl #2]
.global etc1_at_073e
.Letc1_073e:
etc1_at_073e:
    and	lr, r7, #0x1f
.global etc1_at_0742
.Letc1_0742:
etc1_at_0742:
    lsls.n	r2, r0, #0x3
.global etc1_at_0744
.Letc1_0744:
etc1_at_0744:
    adds.n	r7, r0, r5
.global etc1_at_0746
.Letc1_0746:
etc1_at_0746:
    orr.w	r2, r2, r0, lsr #2
.global etc1_at_074a
.Letc1_074a:
etc1_at_074a:
    ubfx	r5, r4, #0xb, #0x5
.global etc1_at_074e
.Letc1_074e:
etc1_at_074e:
    ldr.w	r0, [r12, r11, lsl #2]
.global etc1_at_0752
.Letc1_0752:
etc1_at_0752:
    lsl.w	r9, lr, #0x3
.global etc1_at_0756
.Letc1_0756:
etc1_at_0756:
    lsls.n	r3, r5, #0x3
.global etc1_at_0758
.Letc1_0758:
etc1_at_0758:
    orr.w	r9, r9, lr, lsr #2
.global etc1_at_075c
.Letc1_075c:
etc1_at_075c:
    and	lr, r7, #0x1f
.global etc1_at_0760
.Letc1_0760:
etc1_at_0760:
    adds.n	r7, r5, r0
.global etc1_at_0762
.Letc1_0762:
etc1_at_0762:
    orr.w	r3, r3, r5, lsr #2
.global etc1_at_0766
.Letc1_0766:
etc1_at_0766:
    and	r5, r7, #0x1f
.global etc1_at_076a
.Letc1_076a:
etc1_at_076a:
    lsl.w	r10, lr, #0x3
.global etc1_at_076e
.Letc1_076e:
etc1_at_076e:
    lsl.w	r0, r5, #0x3
.global etc1_at_0772
.Letc1_0772:
etc1_at_0772:
    orr.w	r10, r10, lr, lsr #2
.global etc1_at_0776
.Letc1_0776:
etc1_at_0776:
    orr.w	r11, r0, r5, lsr #2
.global etc1_at_077a
.Letc1_077a:
etc1_at_077a:
    b.n	.Letc1_07aa
.global etc1_at_077c
.Letc1_077c:
etc1_at_077c:
    lsrs.n	r7, r4, #0x1c
.global etc1_at_077e
.Letc1_077e:
etc1_at_077e:
    and	r9, r9, #0xf
.global etc1_at_0782
.Letc1_0782:
etc1_at_0782:
    ubfx	r2, r4, #0x14, #0x4
.global etc1_at_0786
.Letc1_0786:
etc1_at_0786:
    and	r10, r10, #0xf
.global etc1_at_078a
.Letc1_078a:
etc1_at_078a:
    ubfx	lr, r4, #0xc, #0x4
.global etc1_at_078e
.Letc1_078e:
etc1_at_078e:
    and	r12, r11, #0xf
.global etc1_at_0792
.Letc1_0792:
etc1_at_0792:
    orr.w	r1, r7, r7, lsl #4
.global etc1_at_0796
.Letc1_0796:
etc1_at_0796:
    orr.w	r9, r9, r9, lsl #4
.global etc1_at_079a
.Letc1_079a:
etc1_at_079a:
    orr.w	r2, r2, r2, lsl #4
.global etc1_at_079e
.Letc1_079e:
etc1_at_079e:
    orr.w	r10, r10, r10, lsl #4
.global etc1_at_07a2
.Letc1_07a2:
etc1_at_07a2:
    orr.w	r3, lr, lr, lsl #4
.global etc1_at_07a6
.Letc1_07a6:
etc1_at_07a6:
    orr.w	r11, r12, r12, lsl #4
.global etc1_at_07aa
.Letc1_07aa:
etc1_at_07aa:
    ldr.n	r7, .Letc1_07f4
.global etc1_at_07ac
.Letc1_07ac:
etc1_at_07ac:
    ubfx	r12, r4, #0x5, #0x3
.global etc1_at_07b0
.Letc1_07b0:
etc1_at_07b0:
    and	r5, r4, #0x1
.global etc1_at_07b4
.Letc1_07b4:
etc1_at_07b4:
    ubfx	r4, r4, #0x2, #0x3
.global etc1_at_07b8
.Letc1_07b8:
etc1_at_07b8:
    add.n	r7, pc
.global etc1_at_07ba
.Letc1_07ba:
etc1_at_07ba:
    str.n	r6, [sp, #0x4]
.global etc1_at_07bc
.Letc1_07bc:
etc1_at_07bc:
    adds.n	r7, #0x20
.global etc1_at_07be
.Letc1_07be:
etc1_at_07be:
    str.n	r5, [sp, #0xc]
.global etc1_at_07c0
.Letc1_07c0:
etc1_at_07c0:
    add.w	r0, r7, r12, lsl #4
.global etc1_at_07c4
.Letc1_07c4:
etc1_at_07c4:
    str.n	r0, [sp]
.global etc1_at_07c6
.Letc1_07c6:
etc1_at_07c6:
    movs.n	r0, #0x0
.global etc1_at_07c8
.Letc1_07c8:
etc1_at_07c8:
    str.n	r0, [sp, #0x8]
.global etc1_at_07ca
.Letc1_07ca:
etc1_at_07ca:
    mov.n	r0, r8
.global etc1_at_07cc
.Letc1_07cc:
etc1_at_07cc:
    add.w	r7, r7, r4, lsl #4
.global etc1_at_07d0
.Letc1_07d0:
etc1_at_07d0:
    bl	.Letc1_05f8
.global etc1_at_07d4
.Letc1_07d4:
etc1_at_07d4:
    movs.n	r0, #0x1
.global etc1_at_07d6
.Letc1_07d6:
etc1_at_07d6:
    mov.n	r1, r9
.global etc1_at_07d8
.Letc1_07d8:
etc1_at_07d8:
    str.n	r0, [sp, #0x8]
.global etc1_at_07da
.Letc1_07da:
etc1_at_07da:
    mov.n	r2, r10
.global etc1_at_07dc
.Letc1_07dc:
etc1_at_07dc:
    mov.n	r0, r8
.global etc1_at_07de
.Letc1_07de:
etc1_at_07de:
    mov.n	r3, r11
.global etc1_at_07e0
.Letc1_07e0:
etc1_at_07e0:
    str.n	r7, [sp]
.global etc1_at_07e2
.Letc1_07e2:
etc1_at_07e2:
    str.n	r6, [sp, #0x4]
.global etc1_at_07e4
.Letc1_07e4:
etc1_at_07e4:
    str.n	r5, [sp, #0xc]
.global etc1_at_07e6
.Letc1_07e6:
etc1_at_07e6:
    bl	.Letc1_05f8
.global etc1_at_07ea
.Letc1_07ea:
etc1_at_07ea:
    add.n	sp, #0x14
.global etc1_at_07ec
.Letc1_07ec:
etc1_at_07ec:
    pop.w	{r4, r5, r6, r7, r8, r9, r10, r11, pc}
.global etc1_at_07f0
.Letc1_07f0:
etc1_at_07f0:
    .word etc1_delta_map - ((etc1_code_origin + (.Letc1_0724 - .Letc1_start)) + 4)
.global etc1_at_07f4
.Letc1_07f4:
etc1_at_07f4:
    .word etc1_delta_map - ((etc1_code_origin + (.Letc1_07b8 - .Letc1_start)) + 4)

.global etc1_average_half
.type etc1_average_half, %function
.thumb_func
etc1_average_half:
.global etc1_at_07f8
.Letc1_07f8:
etc1_at_07f8:
    push.w	{r4, r5, r6, r7, r8, r9, r10, r11, lr}
.global etc1_at_07fc
.Letc1_07fc:
etc1_at_07fc:
    ldrb.w	r8, [sp, #0x24]
.global etc1_at_0800
.Letc1_0800:
etc1_at_0800:
    cmp.n	r3, #0x0
.global etc1_at_0802
.Letc1_0802:
etc1_at_0802:
    beq.n	.Letc1_0866
.global etc1_at_0804
.Letc1_0804:
etc1_at_0804:
    movs.n	r6, #0x0
.global etc1_at_0806
.Letc1_0806:
etc1_at_0806:
    cmp.w	r8, #0x0
.global etc1_at_080a
.Letc1_080a:
etc1_at_080a:
    ite	ne
.global etc1_at_080c
.Letc1_080c:
etc1_at_080c:
    movne.n	r3, #0x18
.global etc1_at_080e
.Letc1_080e:
etc1_at_080e:
    moveq.n	r3, #0x0
.global etc1_at_0810
.Letc1_0810:
etc1_at_0810:
    adds.n	r0, r0, r3
.global etc1_at_0812
.Letc1_0812:
etc1_at_0812:
    mov.n	r4, r6
.global etc1_at_0814
.Letc1_0814:
etc1_at_0814:
    mov.n	r3, r6
.global etc1_at_0816
.Letc1_0816:
etc1_at_0816:
    mov.n	r5, r6
.global etc1_at_0818
.Letc1_0818:
etc1_at_0818:
    cmp.n	r8, r6
.global etc1_at_081a
.Letc1_081a:
etc1_at_081a:
    ite	ne
.global etc1_at_081c
.Letc1_081c:
etc1_at_081c:
    movne.w	r8, #0x8
.global etc1_at_0820
.Letc1_0820:
etc1_at_0820:
    moveq.n	r8, r6
.global etc1_at_0822
.Letc1_0822:
etc1_at_0822:
    mov.w	r11, #0x1
.global etc1_at_0826
.Letc1_0826:
etc1_at_0826:
    mov.n	r7, r0
.global etc1_at_0828
.Letc1_0828:
etc1_at_0828:
    mov.w	r12, #0x0
.global etc1_at_082c
.Letc1_082c:
etc1_at_082c:
    add.w	r9, r6, r8
.global etc1_at_0830
.Letc1_0830:
etc1_at_0830:
    add.w	r10, r12, r9
.global etc1_at_0834
.Letc1_0834:
etc1_at_0834:
    lsl.w	r10, r11, r10
.global etc1_at_0838
.Letc1_0838:
etc1_at_0838:
    tst.w	r10, r1
.global etc1_at_083c
.Letc1_083c:
etc1_at_083c:
    beq.n	.Letc1_0850
.global etc1_at_083e
.Letc1_083e:
etc1_at_083e:
    ldrb.w	r10, [r7]
.global etc1_at_0842
.Letc1_0842:
etc1_at_0842:
    add.n	r5, r10
.global etc1_at_0844
.Letc1_0844:
etc1_at_0844:
    ldrb.w	r10, [r7, #0x1]
.global etc1_at_0848
.Letc1_0848:
etc1_at_0848:
    add.n	r4, r10
.global etc1_at_084a
.Letc1_084a:
etc1_at_084a:
    ldrb.w	r10, [r7, #0x2]
.global etc1_at_084e
.Letc1_084e:
etc1_at_084e:
    add.n	r3, r10
.global etc1_at_0850
.Letc1_0850:
etc1_at_0850:
    add.w	r12, r12, #0x1
.global etc1_at_0854
.Letc1_0854:
etc1_at_0854:
    adds.n	r7, #0x3
.global etc1_at_0856
.Letc1_0856:
etc1_at_0856:
    cmp.w	r12, #0x4
.global etc1_at_085a
.Letc1_085a:
etc1_at_085a:
    bne.n	.Letc1_0830
.global etc1_at_085c
.Letc1_085c:
etc1_at_085c:
    adds.n	r6, #0x4
.global etc1_at_085e
.Letc1_085e:
etc1_at_085e:
    adds.n	r0, #0xc
.global etc1_at_0860
.Letc1_0860:
etc1_at_0860:
    cmp.n	r6, #0x8
.global etc1_at_0862
.Letc1_0862:
etc1_at_0862:
    bne.n	.Letc1_0826
.global etc1_at_0864
.Letc1_0864:
etc1_at_0864:
    b.n	.Letc1_08dc
.global etc1_at_0866
.Letc1_0866:
etc1_at_0866:
    cmp.w	r8, #0x0
.global etc1_at_086a
.Letc1_086a:
etc1_at_086a:
    ite	ne
.global etc1_at_086c
.Letc1_086c:
etc1_at_086c:
    movne.w	r8, #0x2
.global etc1_at_0870
.Letc1_0870:
etc1_at_0870:
    moveq.w	r8, #0x0
.global etc1_at_0874
.Letc1_0874:
etc1_at_0874:
    movs.n	r4, #0x3
.global etc1_at_0876
.Letc1_0876:
etc1_at_0876:
    cmp.w	r8, #0x0
.global etc1_at_087a
.Letc1_087a:
etc1_at_087a:
    ite	ne
.global etc1_at_087c
.Letc1_087c:
etc1_at_087c:
    movne.n	r6, #0xa
.global etc1_at_087e
.Letc1_087e:
etc1_at_087e:
    moveq.n	r6, #0x4
.global etc1_at_0880
.Letc1_0880:
etc1_at_0880:
    add.w	r12, r8, #0x10
.global etc1_at_0884
.Letc1_0884:
etc1_at_0884:
    adds.n	r6, r0, r6
.global etc1_at_0886
.Letc1_0886:
etc1_at_0886:
    mov.n	r5, r3
.global etc1_at_0888
.Letc1_0888:
etc1_at_0888:
    mla	r0, r4, r8, r0
.global etc1_at_088c
.Letc1_088c:
etc1_at_088c:
    movs.n	r7, #0x1
.global etc1_at_088e
.Letc1_088e:
etc1_at_088e:
    mov.n	r4, r3
.global etc1_at_0890
.Letc1_0890:
etc1_at_0890:
    b.n	.Letc1_08b0
.global etc1_at_0892
.Letc1_0892:
etc1_at_0892:
    ldrb	r9, [r6, #-1]
.global etc1_at_0896
.Letc1_0896:
etc1_at_0896:
    add.n	r5, r9
.global etc1_at_0898
.Letc1_0898:
etc1_at_0898:
    ldrb.w	r9, [r6]
.global etc1_at_089c
.Letc1_089c:
etc1_at_089c:
    add.n	r4, r9
.global etc1_at_089e
.Letc1_089e:
etc1_at_089e:
    ldrb.w	r9, [r6, #0x1]
.global etc1_at_08a2
.Letc1_08a2:
etc1_at_08a2:
    add.n	r3, r9
.global etc1_at_08a4
.Letc1_08a4:
etc1_at_08a4:
    add.w	r8, r8, #0x4
.global etc1_at_08a8
.Letc1_08a8:
etc1_at_08a8:
    adds.n	r6, #0xc
.global etc1_at_08aa
.Letc1_08aa:
etc1_at_08aa:
    adds.n	r0, #0xc
.global etc1_at_08ac
.Letc1_08ac:
etc1_at_08ac:
    cmp.n	r8, r12
.global etc1_at_08ae
.Letc1_08ae:
etc1_at_08ae:
    beq.n	.Letc1_08dc
.global etc1_at_08b0
.Letc1_08b0:
etc1_at_08b0:
    lsl.w	r9, r7, r8
.global etc1_at_08b4
.Letc1_08b4:
etc1_at_08b4:
    tst.w	r9, r1
.global etc1_at_08b8
.Letc1_08b8:
etc1_at_08b8:
    beq.n	.Letc1_08cc
.global etc1_at_08ba
.Letc1_08ba:
etc1_at_08ba:
    ldrb.w	r9, [r0]
.global etc1_at_08be
.Letc1_08be:
etc1_at_08be:
    add.n	r5, r9
.global etc1_at_08c0
.Letc1_08c0:
etc1_at_08c0:
    ldrb.w	r9, [r0, #0x1]
.global etc1_at_08c4
.Letc1_08c4:
etc1_at_08c4:
    add.n	r4, r9
.global etc1_at_08c6
.Letc1_08c6:
etc1_at_08c6:
    ldrb.w	r9, [r0, #0x2]
.global etc1_at_08ca
.Letc1_08ca:
etc1_at_08ca:
    add.n	r3, r9
.global etc1_at_08cc
.Letc1_08cc:
etc1_at_08cc:
    add.w	r9, r8, #0x1
.global etc1_at_08d0
.Letc1_08d0:
etc1_at_08d0:
    lsl.w	r9, r7, r9
.global etc1_at_08d4
.Letc1_08d4:
etc1_at_08d4:
    tst.w	r9, r1
.global etc1_at_08d8
.Letc1_08d8:
etc1_at_08d8:
    bne.n	.Letc1_0892
.global etc1_at_08da
.Letc1_08da:
etc1_at_08da:
    b.n	.Letc1_08a4
.global etc1_at_08dc
.Letc1_08dc:
etc1_at_08dc:
    adds.n	r5, #0x4
.global etc1_at_08de
.Letc1_08de:
etc1_at_08de:
    adds.n	r4, #0x4
.global etc1_at_08e0
.Letc1_08e0:
etc1_at_08e0:
    adds.n	r1, r3, #0x4
.global etc1_at_08e2
.Letc1_08e2:
etc1_at_08e2:
    asrs.n	r5, r5, #0x3
.global etc1_at_08e4
.Letc1_08e4:
etc1_at_08e4:
    asrs.n	r4, r4, #0x3
.global etc1_at_08e6
.Letc1_08e6:
etc1_at_08e6:
    asrs.n	r0, r1, #0x3
.global etc1_at_08e8
.Letc1_08e8:
etc1_at_08e8:
    strb.n	r5, [r2]
.global etc1_at_08ea
.Letc1_08ea:
etc1_at_08ea:
    strb.n	r4, [r2, #0x1]
.global etc1_at_08ec
.Letc1_08ec:
etc1_at_08ec:
    strb.n	r0, [r2, #0x2]
.global etc1_at_08ee
.Letc1_08ee:
etc1_at_08ee:
    pop.w	{r4, r5, r6, r7, r8, r9, r10, r11, pc}
.global etc1_at_08f2
.Letc1_08f2:
etc1_at_08f2:
    nop.n

.global etc1_score_pixel
.type etc1_score_pixel, %function
.thumb_func
etc1_score_pixel:
.global etc1_at_08f4
.Letc1_08f4:
etc1_at_08f4:
    push.w	{r4, r5, r6, r7, r8, r9, r10, r11, lr}
.global etc1_at_08f8
.Letc1_08f8:
etc1_at_08f8:
    ldrb.w	r10, [r1]
.global etc1_at_08fc
.Letc1_08fc:
etc1_at_08fc:
    ldrb.w	r9, [r1, #0x1]
.global etc1_at_0900
.Letc1_0900:
etc1_at_0900:
    sub.n	sp, #0x14
.global etc1_at_0902
.Letc1_0902:
etc1_at_0902:
    ldrb.w	r8, [r1, #0x2]
.global etc1_at_0906
.Letc1_0906:
etc1_at_0906:
    movs.n	r5, #0x0
.global etc1_at_0908
.Letc1_0908:
etc1_at_0908:
    ldrb.n	r1, [r0]
.global etc1_at_090a
.Letc1_090a:
etc1_at_090a:
    mov.w	r11, #0x6
.global etc1_at_090e
.Letc1_090e:
etc1_at_090e:
    str.n	r1, [sp, #0xc]
.global etc1_at_0910
.Letc1_0910:
etc1_at_0910:
    ldrb.n	r4, [r0, #0x1]
.global etc1_at_0912
.Letc1_0912:
etc1_at_0912:
    str.n	r4, [sp, #0x8]
.global etc1_at_0914
.Letc1_0914:
etc1_at_0914:
    mov.n	r4, r5
.global etc1_at_0916
.Letc1_0916:
etc1_at_0916:
    ldrb.n	r6, [r0, #0x2]
.global etc1_at_0918
.Letc1_0918:
etc1_at_0918:
    mov.w	r0, #0xffffffff
.global etc1_at_091c
.Letc1_091c:
etc1_at_091c:
    str.n	r3, [sp, #0x4]
.global etc1_at_091e
.Letc1_091e:
etc1_at_091e:
    ldr.n	r7, [sp, #0x38]
.global etc1_at_0920
.Letc1_0920:
etc1_at_0920:
    ldr.n	r3, [sp, #0x8]
.global etc1_at_0922
.Letc1_0922:
etc1_at_0922:
    ldr.w	r1, [r7, r4, lsl #2]
.global etc1_at_0926
.Letc1_0926:
etc1_at_0926:
    adds.w	r12, r3, r1
.global etc1_at_092a
.Letc1_092a:
etc1_at_092a:
    it	mi
.global etc1_at_092c
.Letc1_092c:
etc1_at_092c:
    movmi.w	r12, #0x0
.global etc1_at_0930
.Letc1_0930:
etc1_at_0930:
    bmi.n	.Letc1_0940
.global etc1_at_0932
.Letc1_0932:
etc1_at_0932:
    cmp.w	r12, #0xff
.global etc1_at_0936
.Letc1_0936:
etc1_at_0936:
    it	ge
.global etc1_at_0938
.Letc1_0938:
etc1_at_0938:
    movge.w	r12, #0xff
.global etc1_at_093c
.Letc1_093c:
etc1_at_093c:
    uxtb.w	r12, r12
.global etc1_at_0940
.Letc1_0940:
etc1_at_0940:
    rsb	r3, r9, r12
.global etc1_at_0944
.Letc1_0944:
etc1_at_0944:
    mul	r12, r3, r3
.global etc1_at_0948
.Letc1_0948:
etc1_at_0948:
    mul	r12, r11, r12
.global etc1_at_094c
.Letc1_094c:
etc1_at_094c:
    cmp.n	r12, r0
.global etc1_at_094e
.Letc1_094e:
etc1_at_094e:
    bhs.n	.Letc1_099e
.global etc1_at_0950
.Letc1_0950:
etc1_at_0950:
    ldr.n	r3, [sp, #0xc]
.global etc1_at_0952
.Letc1_0952:
etc1_at_0952:
    adds.n	r7, r3, r1
.global etc1_at_0954
.Letc1_0954:
etc1_at_0954:
    bpl.n	.Letc1_095a
.global etc1_at_0956
.Letc1_0956:
etc1_at_0956:
    movs.n	r7, #0x0
.global etc1_at_0958
.Letc1_0958:
etc1_at_0958:
    b.n	.Letc1_0962
.global etc1_at_095a
.Letc1_095a:
etc1_at_095a:
    cmp.n	r7, #0xff
.global etc1_at_095c
.Letc1_095c:
etc1_at_095c:
    it	ge
.global etc1_at_095e
.Letc1_095e:
etc1_at_095e:
    movge.n	r7, #0xff
.global etc1_at_0960
.Letc1_0960:
etc1_at_0960:
    uxtb.n	r7, r7
.global etc1_at_0962
.Letc1_0962:
etc1_at_0962:
    rsb	r7, r10, r7
.global etc1_at_0966
.Letc1_0966:
etc1_at_0966:
    movs.n	r3, #0x3
.global etc1_at_0968
.Letc1_0968:
etc1_at_0968:
    mul	r7, r7, r7
.global etc1_at_096c
.Letc1_096c:
etc1_at_096c:
    mla	r7, r3, r7, r12
.global etc1_at_0970
.Letc1_0970:
etc1_at_0970:
    cmp.n	r7, r0
.global etc1_at_0972
.Letc1_0972:
etc1_at_0972:
    bhs.n	.Letc1_099e
.global etc1_at_0974
.Letc1_0974:
etc1_at_0974:
    adds.w	r12, r6, r1
.global etc1_at_0978
.Letc1_0978:
etc1_at_0978:
    it	mi
.global etc1_at_097a
.Letc1_097a:
etc1_at_097a:
    movmi.w	r12, #0x0
.global etc1_at_097e
.Letc1_097e:
etc1_at_097e:
    bmi.n	.Letc1_098e
.global etc1_at_0980
.Letc1_0980:
etc1_at_0980:
    cmp.w	r12, #0xff
.global etc1_at_0984
.Letc1_0984:
etc1_at_0984:
    it	ge
.global etc1_at_0986
.Letc1_0986:
etc1_at_0986:
    movge.w	r12, #0xff
.global etc1_at_098a
.Letc1_098a:
etc1_at_098a:
    uxtb.w	r12, r12
.global etc1_at_098e
.Letc1_098e:
etc1_at_098e:
    rsb	r12, r8, r12
.global etc1_at_0992
.Letc1_0992:
etc1_at_0992:
    mla	r1, r12, r12, r7
.global etc1_at_0996
.Letc1_0996:
etc1_at_0996:
    cmp.n	r1, r0
.global etc1_at_0998
.Letc1_0998:
etc1_at_0998:
    itt	lo
.global etc1_at_099a
.Letc1_099a:
etc1_at_099a:
    movlo.n	r5, r4
.global etc1_at_099c
.Letc1_099c:
etc1_at_099c:
    movlo.n	r0, r1
.global etc1_at_099e
.Letc1_099e:
etc1_at_099e:
    adds.n	r4, #0x1
.global etc1_at_09a0
.Letc1_09a0:
etc1_at_09a0:
    cmp.n	r4, #0x4
.global etc1_at_09a2
.Letc1_09a2:
etc1_at_09a2:
    bne.n	.Letc1_091e
.global etc1_at_09a4
.Letc1_09a4:
etc1_at_09a4:
    asrs.n	r1, r5, #0x1
.global etc1_at_09a6
.Letc1_09a6:
etc1_at_09a6:
    and	r5, r5, #0x1
.global etc1_at_09aa
.Letc1_09aa:
etc1_at_09aa:
    ldr.n	r3, [sp, #0x4]
.global etc1_at_09ac
.Letc1_09ac:
etc1_at_09ac:
    orr.w	r5, r5, r1, lsl #16
.global etc1_at_09b0
.Letc1_09b0:
etc1_at_09b0:
    ldr.n	r1, [r2]
.global etc1_at_09b2
.Letc1_09b2:
etc1_at_09b2:
    lsls.w	r3, r5, r3
.global etc1_at_09b6
.Letc1_09b6:
etc1_at_09b6:
    orr.w	r3, r1, r3
.global etc1_at_09ba
.Letc1_09ba:
etc1_at_09ba:
    str.n	r3, [r2]
.global etc1_at_09bc
.Letc1_09bc:
etc1_at_09bc:
    add.n	sp, #0x14
.global etc1_at_09be
.Letc1_09be:
etc1_at_09be:
    pop.w	{r4, r5, r6, r7, r8, r9, r10, r11, pc}
.global etc1_at_09c2
.Letc1_09c2:
etc1_at_09c2:
    nop.n

.global etc1_score_half
.type etc1_score_half, %function
.thumb_func
etc1_score_half:
.global etc1_at_09c4
.Letc1_09c4:
etc1_at_09c4:
    push.w	{r4, r5, r6, r7, r8, r9, r10, r11, lr}
.global etc1_at_09c8
.Letc1_09c8:
etc1_at_09c8:
    sub.n	sp, #0x1c
.global etc1_at_09ca
.Letc1_09ca:
etc1_at_09ca:
    mov.n	r11, r2
.global etc1_at_09cc
.Letc1_09cc:
etc1_at_09cc:
    str.n	r1, [sp, #0x14]
.global etc1_at_09ce
.Letc1_09ce:
etc1_at_09ce:
    ldrb.w	r9, [sp, #0x40]
.global etc1_at_09d2
.Letc1_09d2:
etc1_at_09d2:
    ldr.n	r4, [r2, #0x8]
.global etc1_at_09d4
.Letc1_09d4:
etc1_at_09d4:
    cmp.n	r3, #0x0
.global etc1_at_09d6
.Letc1_09d6:
etc1_at_09d6:
    beq.n	.Letc1_0a56
.global etc1_at_09d8
.Letc1_09d8:
etc1_at_09d8:
    cmp.w	r9, #0x0
.global etc1_at_09dc
.Letc1_09dc:
etc1_at_09dc:
    ite	ne
.global etc1_at_09de
.Letc1_09de:
etc1_at_09de:
    movne.w	r12, #0x2
.global etc1_at_09e2
.Letc1_09e2:
etc1_at_09e2:
    moveq.w	r12, #0x0
.global etc1_at_09e6
.Letc1_09e6:
etc1_at_09e6:
    cmp.w	r9, #0x0
.global etc1_at_09ea
.Letc1_09ea:
etc1_at_09ea:
    ite	ne
.global etc1_at_09ec
.Letc1_09ec:
etc1_at_09ec:
    movne.w	r9, #0x18
.global etc1_at_09f0
.Letc1_09f0:
etc1_at_09f0:
    moveq.w	r9, #0x0
.global etc1_at_09f4
.Letc1_09f4:
etc1_at_09f4:
    mov.n	r7, r12
.global etc1_at_09f6
.Letc1_09f6:
etc1_at_09f6:
    add.n	r9, r0
.global etc1_at_09f8
.Letc1_09f8:
etc1_at_09f8:
    lsl.w	r10, r12, #0x2
.global etc1_at_09fc
.Letc1_09fc:
etc1_at_09fc:
    movs.n	r5, #0x0
.global etc1_at_09fe
.Letc1_09fe:
etc1_at_09fe:
    mov.n	r12, r11
.global etc1_at_0a00
.Letc1_0a00:
etc1_at_0a00:
    add.w	r2, r2, #0x4
.global etc1_at_0a04
.Letc1_0a04:
etc1_at_0a04:
    str.n	r2, [sp, #0x10]
.global etc1_at_0a06
.Letc1_0a06:
etc1_at_0a06:
    add.w	r8, r5, r7
.global etc1_at_0a0a
.Letc1_0a0a:
etc1_at_0a0a:
    mov.n	r11, r9
.global etc1_at_0a0c
.Letc1_0a0c:
etc1_at_0a0c:
    movs.n	r6, #0x0
.global etc1_at_0a0e
.Letc1_0a0e:
etc1_at_0a0e:
    movs.n	r2, #0x1
.global etc1_at_0a10
.Letc1_0a10:
etc1_at_0a10:
    add.w	r1, r6, r10
.global etc1_at_0a14
.Letc1_0a14:
etc1_at_0a14:
    ldr.n	r0, [sp, #0x14]
.global etc1_at_0a16
.Letc1_0a16:
etc1_at_0a16:
    lsls.w	r3, r2, r1
.global etc1_at_0a1a
.Letc1_0a1a:
etc1_at_0a1a:
    tst.n	r3, r0
.global etc1_at_0a1c
.Letc1_0a1c:
etc1_at_0a1c:
    beq.n	.Letc1_0a38
.global etc1_at_0a1e
.Letc1_0a1e:
etc1_at_0a1e:
    ldr.n	r0, [sp, #0x48]
.global etc1_at_0a20
.Letc1_0a20:
etc1_at_0a20:
    mov.n	r1, r11
.global etc1_at_0a22
.Letc1_0a22:
etc1_at_0a22:
    ldr.n	r2, [sp, #0x10]
.global etc1_at_0a24
.Letc1_0a24:
etc1_at_0a24:
    mov.n	r3, r8
.global etc1_at_0a26
.Letc1_0a26:
etc1_at_0a26:
    str.w	r12, [sp, #0xc]
.global etc1_at_0a2a
.Letc1_0a2a:
etc1_at_0a2a:
    str.n	r0, [sp]
.global etc1_at_0a2c
.Letc1_0a2c:
etc1_at_0a2c:
    ldr.n	r0, [sp, #0x44]
.global etc1_at_0a2e
.Letc1_0a2e:
etc1_at_0a2e:
    bl	.Letc1_08f4
.global etc1_at_0a32
.Letc1_0a32:
etc1_at_0a32:
    ldr.w	r12, [sp, #0xc]
.global etc1_at_0a36
.Letc1_0a36:
etc1_at_0a36:
    adds.n	r4, r0, r4
.global etc1_at_0a38
.Letc1_0a38:
etc1_at_0a38:
    adds.n	r6, #0x1
.global etc1_at_0a3a
.Letc1_0a3a:
etc1_at_0a3a:
    add.w	r11, r11, #0x3
.global etc1_at_0a3e
.Letc1_0a3e:
etc1_at_0a3e:
    cmp.n	r6, #0x4
.global etc1_at_0a40
.Letc1_0a40:
etc1_at_0a40:
    add.w	r8, r8, #0x4
.global etc1_at_0a44
.Letc1_0a44:
etc1_at_0a44:
    bne.n	.Letc1_0a0e
.global etc1_at_0a46
.Letc1_0a46:
etc1_at_0a46:
    adds.n	r5, #0x1
.global etc1_at_0a48
.Letc1_0a48:
etc1_at_0a48:
    add.w	r9, r9, #0xc
.global etc1_at_0a4c
.Letc1_0a4c:
etc1_at_0a4c:
    cmp.n	r5, #0x2
.global etc1_at_0a4e
.Letc1_0a4e:
etc1_at_0a4e:
    add.w	r10, r10, #0x4
.global etc1_at_0a52
.Letc1_0a52:
etc1_at_0a52:
    bne.n	.Letc1_0a06
.global etc1_at_0a54
.Letc1_0a54:
etc1_at_0a54:
    b.n	.Letc1_0ad4
.global etc1_at_0a56
.Letc1_0a56:
etc1_at_0a56:
    cmp.w	r9, #0x0
.global etc1_at_0a5a
.Letc1_0a5a:
etc1_at_0a5a:
    ite	ne
.global etc1_at_0a5c
.Letc1_0a5c:
etc1_at_0a5c:
    movne.n	r5, #0x2
.global etc1_at_0a5e
.Letc1_0a5e:
etc1_at_0a5e:
    moveq.n	r5, #0x0
.global etc1_at_0a60
.Letc1_0a60:
etc1_at_0a60:
    add.w	r6, r2, #0x4
.global etc1_at_0a64
.Letc1_0a64:
etc1_at_0a64:
    cmp.w	r9, #0x0
.global etc1_at_0a68
.Letc1_0a68:
etc1_at_0a68:
    ite	ne
.global etc1_at_0a6a
.Letc1_0a6a:
etc1_at_0a6a:
    movne.w	r8, #0x6
.global etc1_at_0a6e
.Letc1_0a6e:
etc1_at_0a6e:
    moveq.w	r8, #0x0
.global etc1_at_0a72
.Letc1_0a72:
etc1_at_0a72:
    add.w	r7, r5, #0x10
.global etc1_at_0a76
.Letc1_0a76:
etc1_at_0a76:
    add.w	r9, r0, r8
.global etc1_at_0a7a
.Letc1_0a7a:
etc1_at_0a7a:
    str.n	r7, [sp, #0x10]
.global etc1_at_0a7c
.Letc1_0a7c:
etc1_at_0a7c:
    lsl.w	r10, r5, #0x2
.global etc1_at_0a80
.Letc1_0a80:
etc1_at_0a80:
    mov.n	r7, r6
.global etc1_at_0a82
.Letc1_0a82:
etc1_at_0a82:
    mov.n	r12, r2
.global etc1_at_0a84
.Letc1_0a84:
etc1_at_0a84:
    b.n	.Letc1_0acc
.global etc1_at_0a86
.Letc1_0a86:
etc1_at_0a86:
    movs.n	r2, #0x1
.global etc1_at_0a88
.Letc1_0a88:
etc1_at_0a88:
    adds.n	r0, r6, r5
.global etc1_at_0a8a
.Letc1_0a8a:
etc1_at_0a8a:
    ldr.n	r1, [sp, #0x14]
.global etc1_at_0a8c
.Letc1_0a8c:
etc1_at_0a8c:
    lsls.w	r3, r2, r0
.global etc1_at_0a90
.Letc1_0a90:
etc1_at_0a90:
    tst.n	r3, r1
.global etc1_at_0a92
.Letc1_0a92:
etc1_at_0a92:
    beq.n	.Letc1_0aae
.global etc1_at_0a94
.Letc1_0a94:
etc1_at_0a94:
    ldr.n	r1, [sp, #0x48]
.global etc1_at_0a96
.Letc1_0a96:
etc1_at_0a96:
    mov.n	r2, r7
.global etc1_at_0a98
.Letc1_0a98:
etc1_at_0a98:
    ldr.n	r0, [sp, #0x44]
.global etc1_at_0a9a
.Letc1_0a9a:
etc1_at_0a9a:
    mov.n	r3, r8
.global etc1_at_0a9c
.Letc1_0a9c:
etc1_at_0a9c:
    str.w	r12, [sp, #0xc]
.global etc1_at_0aa0
.Letc1_0aa0:
etc1_at_0aa0:
    str.n	r1, [sp]
.global etc1_at_0aa2
.Letc1_0aa2:
etc1_at_0aa2:
    mov.n	r1, r11
.global etc1_at_0aa4
.Letc1_0aa4:
etc1_at_0aa4:
    bl	.Letc1_08f4
.global etc1_at_0aa8
.Letc1_0aa8:
etc1_at_0aa8:
    ldr.w	r12, [sp, #0xc]
.global etc1_at_0aac
.Letc1_0aac:
etc1_at_0aac:
    adds.n	r4, r0, r4
.global etc1_at_0aae
.Letc1_0aae:
etc1_at_0aae:
    adds.n	r6, #0x1
.global etc1_at_0ab0
.Letc1_0ab0:
etc1_at_0ab0:
    add.w	r11, r11, #0x3
.global etc1_at_0ab4
.Letc1_0ab4:
etc1_at_0ab4:
    cmp.n	r6, #0x2
.global etc1_at_0ab6
.Letc1_0ab6:
etc1_at_0ab6:
    add.w	r8, r8, #0x4
.global etc1_at_0aba
.Letc1_0aba:
etc1_at_0aba:
    bne.n	.Letc1_0a86
.global etc1_at_0abc
.Letc1_0abc:
etc1_at_0abc:
    ldr.n	r3, [sp, #0x10]
.global etc1_at_0abe
.Letc1_0abe:
etc1_at_0abe:
    adds.n	r5, #0x4
.global etc1_at_0ac0
.Letc1_0ac0:
etc1_at_0ac0:
    add.w	r9, r9, #0xc
.global etc1_at_0ac4
.Letc1_0ac4:
etc1_at_0ac4:
    add.w	r10, r10, #0x1
.global etc1_at_0ac8
.Letc1_0ac8:
etc1_at_0ac8:
    cmp.n	r5, r3
.global etc1_at_0aca
.Letc1_0aca:
etc1_at_0aca:
    beq.n	.Letc1_0ad4
.global etc1_at_0acc
.Letc1_0acc:
etc1_at_0acc:
    mov.n	r8, r10
.global etc1_at_0ace
.Letc1_0ace:
etc1_at_0ace:
    mov.n	r11, r9
.global etc1_at_0ad0
.Letc1_0ad0:
etc1_at_0ad0:
    movs.n	r6, #0x0
.global etc1_at_0ad2
.Letc1_0ad2:
etc1_at_0ad2:
    b.n	.Letc1_0a86
.global etc1_at_0ad4
.Letc1_0ad4:
etc1_at_0ad4:
    mov.n	r11, r12
.global etc1_at_0ad6
.Letc1_0ad6:
etc1_at_0ad6:
    str.w	r4, [r12, #0x8]
.global etc1_at_0ada
.Letc1_0ada:
etc1_at_0ada:
    add.n	sp, #0x1c
.global etc1_at_0adc
.Letc1_0adc:
etc1_at_0adc:
    pop.w	{r4, r5, r6, r7, r8, r9, r10, r11, pc}

.global etc1_choose_colors
.type etc1_choose_colors, %function
.thumb_func
etc1_choose_colors:
.global etc1_at_0ae0
.Letc1_0ae0:
etc1_at_0ae0:
    push.w	{r4, r5, r6, r7, r8, r9, r10, r11, lr}
.global etc1_at_0ae4
.Letc1_0ae4:
etc1_at_0ae4:
    ldrb.w	r9, [r1]
.global etc1_at_0ae8
.Letc1_0ae8:
etc1_at_0ae8:
    movs.n	r3, #0x1f
.global etc1_at_0aea
.Letc1_0aea:
etc1_at_0aea:
    ldrb.n	r7, [r1, #0x3]
.global etc1_at_0aec
.Letc1_0aec:
etc1_at_0aec:
    sub.n	sp, #0x14
.global etc1_at_0aee
.Letc1_0aee:
etc1_at_0aee:
    ldrb.w	r12, [r1, #0x2]
.global etc1_at_0af2
.Letc1_0af2:
etc1_at_0af2:
    mul	r10, r3, r9
.global etc1_at_0af6
.Letc1_0af6:
etc1_at_0af6:
    mul	r4, r3, r7
.global etc1_at_0afa
.Letc1_0afa:
etc1_at_0afa:
    add.w	r8, r10, #0x80
.global etc1_at_0afe
.Letc1_0afe:
etc1_at_0afe:
    add.w	r5, r8, r10, lsr #8
.global etc1_at_0b02
.Letc1_0b02:
etc1_at_0b02:
    ldrb.w	r8, [r1, #0x1]
.global etc1_at_0b06
.Letc1_0b06:
etc1_at_0b06:
    str.n	r7, [sp, #0x4]
.global etc1_at_0b08
.Letc1_0b08:
etc1_at_0b08:
    add.w	r7, r4, #0x80
.global etc1_at_0b0c
.Letc1_0b0c:
etc1_at_0b0c:
    ldrb.n	r6, [r1, #0x4]
.global etc1_at_0b0e
.Letc1_0b0e:
etc1_at_0b0e:
    asrs.n	r5, r5, #0x8
.global etc1_at_0b10
.Letc1_0b10:
etc1_at_0b10:
    str.n	r6, [sp, #0xc]
.global etc1_at_0b12
.Letc1_0b12:
etc1_at_0b12:
    add.w	r6, r7, r4, lsr #8
.global etc1_at_0b16
.Letc1_0b16:
etc1_at_0b16:
    ldrb.n	r1, [r1, #0x5]
.global etc1_at_0b18
.Letc1_0b18:
etc1_at_0b18:
    rsb	r6, r5, r6, lsr #8
.global etc1_at_0b1c
.Letc1_0b1c:
etc1_at_0b1c:
    str.n	r1, [sp, #0x8]
.global etc1_at_0b1e
.Letc1_0b1e:
etc1_at_0b1e:
    adds.n	r1, r6, #0x4
.global etc1_at_0b20
.Letc1_0b20:
etc1_at_0b20:
    cmp.n	r1, #0x7
.global etc1_at_0b22
.Letc1_0b22:
etc1_at_0b22:
    bhi.n	.Letc1_0bfe
.global etc1_at_0b24
.Letc1_0b24:
etc1_at_0b24:
    ldr.n	r1, [sp, #0xc]
.global etc1_at_0b26
.Letc1_0b26:
etc1_at_0b26:
    mul	r7, r3, r8
.global etc1_at_0b2a
.Letc1_0b2a:
etc1_at_0b2a:
    mul	r10, r3, r1
.global etc1_at_0b2e
.Letc1_0b2e:
etc1_at_0b2e:
    add.w	r11, r7, #0x80
.global etc1_at_0b32
.Letc1_0b32:
etc1_at_0b32:
    add.w	r4, r11, r7, lsr #8
.global etc1_at_0b36
.Letc1_0b36:
etc1_at_0b36:
    add.w	r7, r10, #0x80
.global etc1_at_0b3a
.Letc1_0b3a:
etc1_at_0b3a:
    add.w	r11, r7, r10, lsr #8
.global etc1_at_0b3e
.Letc1_0b3e:
etc1_at_0b3e:
    asrs.n	r4, r4, #0x8
.global etc1_at_0b40
.Letc1_0b40:
etc1_at_0b40:
    rsb	r11, r4, r11, lsr #8
.global etc1_at_0b44
.Letc1_0b44:
etc1_at_0b44:
    add.w	r1, r11, #0x4
.global etc1_at_0b48
.Letc1_0b48:
etc1_at_0b48:
    cmp.n	r1, #0x7
.global etc1_at_0b4a
.Letc1_0b4a:
etc1_at_0b4a:
    bhi.n	.Letc1_0bfe
.global etc1_at_0b4c
.Letc1_0b4c:
etc1_at_0b4c:
    mul	r7, r3, r12
.global etc1_at_0b50
.Letc1_0b50:
etc1_at_0b50:
    add.w	r10, r7, #0x80
.global etc1_at_0b54
.Letc1_0b54:
etc1_at_0b54:
    add.w	r1, r10, r7, lsr #8
.global etc1_at_0b58
.Letc1_0b58:
etc1_at_0b58:
    ldr.n	r7, [sp, #0x8]
.global etc1_at_0b5a
.Letc1_0b5a:
etc1_at_0b5a:
    asrs.n	r1, r1, #0x8
.global etc1_at_0b5c
.Letc1_0b5c:
etc1_at_0b5c:
    mul	r3, r3, r7
.global etc1_at_0b60
.Letc1_0b60:
etc1_at_0b60:
    add.w	r7, r3, #0x80
.global etc1_at_0b64
.Letc1_0b64:
etc1_at_0b64:
    add.w	r3, r7, r3, lsr #8
.global etc1_at_0b68
.Letc1_0b68:
etc1_at_0b68:
    rsb	r3, r1, r3, lsr #8
.global etc1_at_0b6c
.Letc1_0b6c:
etc1_at_0b6c:
    add.w	r10, r3, #0x4
.global etc1_at_0b70
.Letc1_0b70:
etc1_at_0b70:
    cmp.w	r10, #0x7
.global etc1_at_0b74
.Letc1_0b74:
etc1_at_0b74:
    bhi.n	.Letc1_0bfe
.global etc1_at_0b76
.Letc1_0b76:
etc1_at_0b76:
    and	r10, r5, #0x1f
.global etc1_at_0b7a
.Letc1_0b7a:
etc1_at_0b7a:
    and	r7, r1, #0x1f
.global etc1_at_0b7e
.Letc1_0b7e:
etc1_at_0b7e:
    and	r12, r4, #0x1f
.global etc1_at_0b82
.Letc1_0b82:
etc1_at_0b82:
    lsl.w	r9, r10, #0x3
.global etc1_at_0b86
.Letc1_0b86:
etc1_at_0b86:
    lsl.w	r8, r12, #0x3
.global etc1_at_0b8a
.Letc1_0b8a:
etc1_at_0b8a:
    orr.w	r9, r9, r10, lsr #2
.global etc1_at_0b8e
.Letc1_0b8e:
etc1_at_0b8e:
    lsl.w	r10, r7, #0x3
.global etc1_at_0b92
.Letc1_0b92:
etc1_at_0b92:
    orr.w	r8, r8, r12, lsr #2
.global etc1_at_0b96
.Letc1_0b96:
etc1_at_0b96:
    orr.w	r12, r10, r7, lsr #2
.global etc1_at_0b9a
.Letc1_0b9a:
etc1_at_0b9a:
    adds.n	r7, r6, r5
.global etc1_at_0b9c
.Letc1_0b9c:
etc1_at_0b9c:
    and	r7, r7, #0x1f
.global etc1_at_0ba0
.Letc1_0ba0:
etc1_at_0ba0:
    str.w	r12, [sp, #0xc]
.global etc1_at_0ba4
.Letc1_0ba4:
etc1_at_0ba4:
    and	r6, r6, #0x7
.global etc1_at_0ba8
.Letc1_0ba8:
etc1_at_0ba8:
    lsl.w	r10, r7, #0x3
.global etc1_at_0bac
.Letc1_0bac:
etc1_at_0bac:
    orr.w	r12, r10, r7, lsr #2
.global etc1_at_0bb0
.Letc1_0bb0:
etc1_at_0bb0:
    add.w	r7, r11, r4
.global etc1_at_0bb4
.Letc1_0bb4:
etc1_at_0bb4:
    str.w	r12, [sp, #0x8]
.global etc1_at_0bb8
.Letc1_0bb8:
etc1_at_0bb8:
    and	r12, r7, #0x1f
.global etc1_at_0bbc
.Letc1_0bbc:
etc1_at_0bbc:
    adds.n	r7, r3, r1
.global etc1_at_0bbe
.Letc1_0bbe:
etc1_at_0bbe:
    lsls.n	r6, r6, #0x18
.global etc1_at_0bc0
.Letc1_0bc0:
etc1_at_0bc0:
    and	r7, r7, #0x1f
.global etc1_at_0bc4
.Letc1_0bc4:
etc1_at_0bc4:
    lsl.w	r10, r12, #0x3
.global etc1_at_0bc8
.Letc1_0bc8:
etc1_at_0bc8:
    orr.w	r5, r6, r5, lsl #27
.global etc1_at_0bcc
.Letc1_0bcc:
etc1_at_0bcc:
    and	r11, r11, #0x7
.global etc1_at_0bd0
.Letc1_0bd0:
etc1_at_0bd0:
    orr.w	r12, r10, r12, lsr #2
.global etc1_at_0bd4
.Letc1_0bd4:
etc1_at_0bd4:
    orr.w	r5, r5, r4, lsl #19
.global etc1_at_0bd8
.Letc1_0bd8:
etc1_at_0bd8:
    lsl.w	r10, r7, #0x3
.global etc1_at_0bdc
.Letc1_0bdc:
etc1_at_0bdc:
    orr.w	r5, r5, r11, lsl #16
.global etc1_at_0be0
.Letc1_0be0:
etc1_at_0be0:
    orr.w	r7, r10, r7, lsr #2
.global etc1_at_0be4
.Letc1_0be4:
etc1_at_0be4:
    and	r3, r3, #0x7
.global etc1_at_0be8
.Letc1_0be8:
etc1_at_0be8:
    ldr.w	r10, [r2]
.global etc1_at_0bec
.Letc1_0bec:
etc1_at_0bec:
    orr.w	r1, r5, r1, lsl #11
.global etc1_at_0bf0
.Letc1_0bf0:
etc1_at_0bf0:
    orr.w	r3, r1, r3, lsl #8
.global etc1_at_0bf4
.Letc1_0bf4:
etc1_at_0bf4:
    orr	r10, r10, #0x2
.global etc1_at_0bf8
.Letc1_0bf8:
etc1_at_0bf8:
    orr.w	r3, r10, r3
.global etc1_at_0bfc
.Letc1_0bfc:
etc1_at_0bfc:
    b.n	.Letc1_0cb2
.global etc1_at_0bfe
.Letc1_0bfe:
etc1_at_0bfe:
    movs.n	r3, #0xf
.global etc1_at_0c00
.Letc1_0c00:
etc1_at_0c00:
    ldr.n	r1, [sp, #0x4]
.global etc1_at_0c02
.Letc1_0c02:
etc1_at_0c02:
    mul	r11, r3, r9
.global etc1_at_0c06
.Letc1_0c06:
etc1_at_0c06:
    mul	r7, r3, r8
.global etc1_at_0c0a
.Letc1_0c0a:
etc1_at_0c0a:
    add.w	r6, r11, #0x80
.global etc1_at_0c0e
.Letc1_0c0e:
etc1_at_0c0e:
    mul	r12, r3, r12
.global etc1_at_0c12
.Letc1_0c12:
etc1_at_0c12:
    add.w	r9, r6, r11, lsr #8
.global etc1_at_0c16
.Letc1_0c16:
etc1_at_0c16:
    add.w	r4, r7, #0x80
.global etc1_at_0c1a
.Letc1_0c1a:
etc1_at_0c1a:
    asr.w	r11, r9, #0x8
.global etc1_at_0c1e
.Letc1_0c1e:
etc1_at_0c1e:
    add.w	r8, r4, r7, lsr #8
.global etc1_at_0c22
.Letc1_0c22:
etc1_at_0c22:
    mul	r9, r3, r1
.global etc1_at_0c26
.Letc1_0c26:
etc1_at_0c26:
    ldr.n	r1, [sp, #0xc]
.global etc1_at_0c28
.Letc1_0c28:
etc1_at_0c28:
    asr.w	r4, r8, #0x8
.global etc1_at_0c2c
.Letc1_0c2c:
etc1_at_0c2c:
    add.w	r5, r12, #0x80
.global etc1_at_0c30
.Letc1_0c30:
etc1_at_0c30:
    add.w	r10, r5, r12, lsr #8
.global etc1_at_0c34
.Letc1_0c34:
etc1_at_0c34:
    add.w	r6, r9, #0x80
.global etc1_at_0c38
.Letc1_0c38:
etc1_at_0c38:
    mul	r8, r3, r1
.global etc1_at_0c3c
.Letc1_0c3c:
etc1_at_0c3c:
    add.w	r7, r6, r9, lsr #8
.global etc1_at_0c40
.Letc1_0c40:
etc1_at_0c40:
    asr.w	r5, r10, #0x8
.global etc1_at_0c44
.Letc1_0c44:
etc1_at_0c44:
    and	r9, r11, #0xf
.global etc1_at_0c48
.Letc1_0c48:
etc1_at_0c48:
    asrs.n	r6, r7, #0x8
.global etc1_at_0c4a
.Letc1_0c4a:
etc1_at_0c4a:
    ldr.n	r7, [sp, #0x8]
.global etc1_at_0c4c
.Letc1_0c4c:
etc1_at_0c4c:
    add.w	r12, r8, #0x80
.global etc1_at_0c50
.Letc1_0c50:
etc1_at_0c50:
    orr.w	r9, r9, r9, lsl #4
.global etc1_at_0c54
.Letc1_0c54:
etc1_at_0c54:
    mul	r1, r3, r7
.global etc1_at_0c58
.Letc1_0c58:
etc1_at_0c58:
    add.w	r10, r12, r8, lsr #8
.global etc1_at_0c5c
.Letc1_0c5c:
etc1_at_0c5c:
    and	r12, r5, #0xf
.global etc1_at_0c60
.Letc1_0c60:
etc1_at_0c60:
    and	r8, r4, #0xf
.global etc1_at_0c64
.Letc1_0c64:
etc1_at_0c64:
    asr.w	r10, r10, #0x8
.global etc1_at_0c68
.Letc1_0c68:
etc1_at_0c68:
    add.w	r7, r1, #0x80
.global etc1_at_0c6c
.Letc1_0c6c:
etc1_at_0c6c:
    orr.w	r8, r8, r8, lsl #4
.global etc1_at_0c70
.Letc1_0c70:
etc1_at_0c70:
    add.w	r3, r7, r1, lsr #8
.global etc1_at_0c74
.Letc1_0c74:
etc1_at_0c74:
    orr.w	r7, r12, r12, lsl #4
.global etc1_at_0c78
.Letc1_0c78:
etc1_at_0c78:
    and	r12, r6, #0xf
.global etc1_at_0c7c
.Letc1_0c7c:
etc1_at_0c7c:
    lsls.n	r6, r6, #0x18
.global etc1_at_0c7e
.Letc1_0c7e:
etc1_at_0c7e:
    orr.w	r6, r6, r11, lsl #28
.global etc1_at_0c82
.Letc1_0c82:
etc1_at_0c82:
    asrs.n	r1, r3, #0x8
.global etc1_at_0c84
.Letc1_0c84:
etc1_at_0c84:
    orr.w	r6, r6, r4, lsl #20
.global etc1_at_0c88
.Letc1_0c88:
etc1_at_0c88:
    str.n	r7, [sp, #0xc]
.global etc1_at_0c8a
.Letc1_0c8a:
etc1_at_0c8a:
    orr.w	r7, r12, r12, lsl #4
.global etc1_at_0c8e
.Letc1_0c8e:
etc1_at_0c8e:
    and	r12, r10, #0xf
.global etc1_at_0c92
.Letc1_0c92:
etc1_at_0c92:
    orr.w	r10, r6, r10, lsl #16
.global etc1_at_0c96
.Letc1_0c96:
etc1_at_0c96:
    str.n	r7, [sp, #0x8]
.global etc1_at_0c98
.Letc1_0c98:
etc1_at_0c98:
    orr.w	r5, r10, r5, lsl #12
.global etc1_at_0c9c
.Letc1_0c9c:
etc1_at_0c9c:
    and	r7, r1, #0xf
.global etc1_at_0ca0
.Letc1_0ca0:
etc1_at_0ca0:
    orr.w	r3, r5, r1, lsl #8
.global etc1_at_0ca4
.Letc1_0ca4:
etc1_at_0ca4:
    ldr.n	r5, [r2]
.global etc1_at_0ca6
.Letc1_0ca6:
etc1_at_0ca6:
    orr.w	r12, r12, r12, lsl #4
.global etc1_at_0caa
.Letc1_0caa:
etc1_at_0caa:
    orr.w	r7, r7, r7, lsl #4
.global etc1_at_0cae
.Letc1_0cae:
etc1_at_0cae:
    orr.w	r3, r5, r3
.global etc1_at_0cb2
.Letc1_0cb2:
etc1_at_0cb2:
    str.n	r3, [r2]
.global etc1_at_0cb4
.Letc1_0cb4:
etc1_at_0cb4:
    ldr.n	r3, [sp, #0xc]
.global etc1_at_0cb6
.Letc1_0cb6:
etc1_at_0cb6:
    ldr.n	r2, [sp, #0x8]
.global etc1_at_0cb8
.Letc1_0cb8:
etc1_at_0cb8:
    strb.w	r9, [r0]
.global etc1_at_0cbc
.Letc1_0cbc:
etc1_at_0cbc:
    strb.w	r8, [r0, #0x1]
.global etc1_at_0cc0
.Letc1_0cc0:
etc1_at_0cc0:
    strb.n	r3, [r0, #0x2]
.global etc1_at_0cc2
.Letc1_0cc2:
etc1_at_0cc2:
    strb.n	r2, [r0, #0x3]
.global etc1_at_0cc4
.Letc1_0cc4:
etc1_at_0cc4:
    strb.w	r12, [r0, #0x4]
.global etc1_at_0cc8
.Letc1_0cc8:
etc1_at_0cc8:
    strb.n	r7, [r0, #0x5]
.global etc1_at_0cca
.Letc1_0cca:
etc1_at_0cca:
    add.n	sp, #0x14
.global etc1_at_0ccc
.Letc1_0ccc:
etc1_at_0ccc:
    pop.w	{r4, r5, r6, r7, r8, r9, r10, r11, pc}

.global etc1_score_orientation
.type etc1_score_orientation, %function
.thumb_func
etc1_score_orientation:
.global etc1_at_0cd0
.Letc1_0cd0:
etc1_at_0cd0:
    push.w	{r4, r5, r6, r7, r8, r9, r10, r11, lr}
.global etc1_at_0cd4
.Letc1_0cd4:
etc1_at_0cd4:
    sub.n	sp, #0x3c
.global etc1_at_0cd6
.Letc1_0cd6:
etc1_at_0cd6:
    mov.n	r4, r3
.global etc1_at_0cd8
.Letc1_0cd8:
etc1_at_0cd8:
    add.w	r9, sp, #0x30
.global etc1_at_0cdc
.Letc1_0cdc:
etc1_at_0cdc:
    ldrb.w	r8, [sp, #0x60]
.global etc1_at_0ce0
.Letc1_0ce0:
etc1_at_0ce0:
    mov.w	r3, #0xffffffff
.global etc1_at_0ce4
.Letc1_0ce4:
etc1_at_0ce4:
    ldr.n	r7, .Letc1_0dac
.global etc1_at_0ce6
.Letc1_0ce6:
etc1_at_0ce6:
    movs.n	r5, #0x0
.global etc1_at_0ce8
.Letc1_0ce8:
etc1_at_0ce8:
    str.n	r0, [sp, #0x18]
.global etc1_at_0cea
.Letc1_0cea:
etc1_at_0cea:
    mov.n	r11, r1
.global etc1_at_0cec
.Letc1_0cec:
etc1_at_0cec:
    str.n	r3, [r4, #0x8]
.global etc1_at_0cee
.Letc1_0cee:
etc1_at_0cee:
    mov.n	r1, r2
.global etc1_at_0cf0
.Letc1_0cf0:
etc1_at_0cf0:
    str.w	r8, [r4]
.global etc1_at_0cf4
.Letc1_0cf4:
etc1_at_0cf4:
    mov.n	r2, r4
.global etc1_at_0cf6
.Letc1_0cf6:
etc1_at_0cf6:
    str.n	r5, [r4, #0x4]
.global etc1_at_0cf8
.Letc1_0cf8:
etc1_at_0cf8:
    mov.n	r0, r9
.global etc1_at_0cfa
.Letc1_0cfa:
etc1_at_0cfa:
    bl	.Letc1_0ae0
.global etc1_at_0cfe
.Letc1_0cfe:
etc1_at_0cfe:
    add.n	r7, pc
.global etc1_at_0d00
.Letc1_0d00:
etc1_at_0d00:
    ldr.n	r2, [r4]
.global etc1_at_0d02
.Letc1_0d02:
etc1_at_0d02:
    adds.n	r7, #0x20
.global etc1_at_0d04
.Letc1_0d04:
etc1_at_0d04:
    mov.n	r6, r5
.global etc1_at_0d06
.Letc1_0d06:
etc1_at_0d06:
    add.w	r10, sp, #0x24
.global etc1_at_0d0a
.Letc1_0d0a:
etc1_at_0d0a:
    str.n	r2, [sp, #0x14]
.global etc1_at_0d0c
.Letc1_0d0c:
etc1_at_0d0c:
    ldr.n	r2, [sp, #0x14]
.global etc1_at_0d0e
.Letc1_0d0e:
etc1_at_0d0e:
    mov.n	r3, r8
.global etc1_at_0d10
.Letc1_0d10:
etc1_at_0d10:
    ldr.n	r0, [sp, #0x18]
.global etc1_at_0d12
.Letc1_0d12:
etc1_at_0d12:
    orr.w	r1, r2, r5, lsl #5
.global etc1_at_0d16
.Letc1_0d16:
etc1_at_0d16:
    mov.n	r2, r10
.global etc1_at_0d18
.Letc1_0d18:
etc1_at_0d18:
    str.n	r1, [sp, #0x24]
.global etc1_at_0d1a
.Letc1_0d1a:
etc1_at_0d1a:
    mov.n	r1, r11
.global etc1_at_0d1c
.Letc1_0d1c:
etc1_at_0d1c:
    str.n	r6, [sp, #0x2c]
.global etc1_at_0d1e
.Letc1_0d1e:
etc1_at_0d1e:
    str.n	r6, [sp, #0x28]
.global etc1_at_0d20
.Letc1_0d20:
etc1_at_0d20:
    str.n	r6, [sp]
.global etc1_at_0d22
.Letc1_0d22:
etc1_at_0d22:
    str.w	r9, [sp, #0x4]
.global etc1_at_0d26
.Letc1_0d26:
etc1_at_0d26:
    str.n	r7, [sp, #0x8]
.global etc1_at_0d28
.Letc1_0d28:
etc1_at_0d28:
    bl	.Letc1_09c4
.global etc1_at_0d2c
.Letc1_0d2c:
etc1_at_0d2c:
    ldr.n	r2, [r4, #0x8]
.global etc1_at_0d2e
.Letc1_0d2e:
etc1_at_0d2e:
    ldr.n	r0, [sp, #0x2c]
.global etc1_at_0d30
.Letc1_0d30:
etc1_at_0d30:
    cmp.n	r2, r0
.global etc1_at_0d32
.Letc1_0d32:
etc1_at_0d32:
    itt	hi
.global etc1_at_0d34
.Letc1_0d34:
etc1_at_0d34:
    ldmhi.w	r10, {r0, r1, r2}
.global etc1_at_0d38
.Letc1_0d38:
etc1_at_0d38:
    stmhi.w	r4, {r0, r1, r2}
.global etc1_at_0d3c
.Letc1_0d3c:
etc1_at_0d3c:
    adds.n	r5, #0x1
.global etc1_at_0d3e
.Letc1_0d3e:
etc1_at_0d3e:
    cmp.n	r5, #0x8
.global etc1_at_0d40
.Letc1_0d40:
etc1_at_0d40:
    beq.n	.Letc1_0d46
.global etc1_at_0d42
.Letc1_0d42:
etc1_at_0d42:
    adds.n	r7, #0x10
.global etc1_at_0d44
.Letc1_0d44:
etc1_at_0d44:
    b.n	.Letc1_0d0c
.global etc1_at_0d46
.Letc1_0d46:
etc1_at_0d46:
    ldr.n	r6, [r4, #0x8]
.global etc1_at_0d48
.Letc1_0d48:
etc1_at_0d48:
    add.w	r3, sp, #0x33
.global etc1_at_0d4c
.Letc1_0d4c:
etc1_at_0d4c:
    ldr.n	r5, .Letc1_0db0
.global etc1_at_0d4e
.Letc1_0d4e:
etc1_at_0d4e:
    ldr.w	r9, [r4, #0x4]
.global etc1_at_0d52
.Letc1_0d52:
etc1_at_0d52:
    add.n	r5, pc
.global etc1_at_0d54
.Letc1_0d54:
etc1_at_0d54:
    ldr.w	r10, [r4]
.global etc1_at_0d58
.Letc1_0d58:
etc1_at_0d58:
    str.n	r6, [sp, #0x14]
.global etc1_at_0d5a
.Letc1_0d5a:
etc1_at_0d5a:
    adds.w	r7, r5, #0x20
.global etc1_at_0d5e
.Letc1_0d5e:
etc1_at_0d5e:
    movs.n	r6, #0x0
.global etc1_at_0d60
.Letc1_0d60:
etc1_at_0d60:
    add.n	r5, sp, #0x24
.global etc1_at_0d62
.Letc1_0d62:
etc1_at_0d62:
    str.n	r3, [sp, #0x1c]
.global etc1_at_0d64
.Letc1_0d64:
etc1_at_0d64:
    ldr.n	r3, [sp, #0x14]
.global etc1_at_0d66
.Letc1_0d66:
etc1_at_0d66:
    orr.w	r2, r10, r6, lsl #2
.global etc1_at_0d6a
.Letc1_0d6a:
etc1_at_0d6a:
    ldr.n	r0, [sp, #0x1c]
.global etc1_at_0d6c
.Letc1_0d6c:
etc1_at_0d6c:
    movs.n	r1, #0x1
.global etc1_at_0d6e
.Letc1_0d6e:
etc1_at_0d6e:
    str.n	r2, [sp, #0x24]
.global etc1_at_0d70
.Letc1_0d70:
etc1_at_0d70:
    mov.n	r2, r5
.global etc1_at_0d72
.Letc1_0d72:
etc1_at_0d72:
    str.n	r3, [sp, #0x2c]
.global etc1_at_0d74
.Letc1_0d74:
etc1_at_0d74:
    mov.n	r3, r8
.global etc1_at_0d76
.Letc1_0d76:
etc1_at_0d76:
    str.n	r1, [sp]
.global etc1_at_0d78
.Letc1_0d78:
etc1_at_0d78:
    mov.n	r1, r11
.global etc1_at_0d7a
.Letc1_0d7a:
etc1_at_0d7a:
    str.n	r0, [sp, #0x4]
.global etc1_at_0d7c
.Letc1_0d7c:
etc1_at_0d7c:
    ldr.n	r0, [sp, #0x18]
.global etc1_at_0d7e
.Letc1_0d7e:
etc1_at_0d7e:
    str.w	r9, [sp, #0x28]
.global etc1_at_0d82
.Letc1_0d82:
etc1_at_0d82:
    str.n	r7, [sp, #0x8]
.global etc1_at_0d84
.Letc1_0d84:
etc1_at_0d84:
    bl	.Letc1_09c4
.global etc1_at_0d88
.Letc1_0d88:
etc1_at_0d88:
    cbz	r6, .Letc1_0d92
.global etc1_at_0d8a
.Letc1_0d8a:
etc1_at_0d8a:
    ldr.n	r0, [r4, #0x8]
.global etc1_at_0d8c
.Letc1_0d8c:
etc1_at_0d8c:
    ldr.n	r1, [sp, #0x2c]
.global etc1_at_0d8e
.Letc1_0d8e:
etc1_at_0d8e:
    cmp.n	r0, r1
.global etc1_at_0d90
.Letc1_0d90:
etc1_at_0d90:
    bls.n	.Letc1_0d9a
.global etc1_at_0d92
.Letc1_0d92:
etc1_at_0d92:
    ldm.w	r5, {r0, r1, r2}
.global etc1_at_0d96
.Letc1_0d96:
etc1_at_0d96:
    stm.w	r4, {r0, r1, r2}
.global etc1_at_0d9a
.Letc1_0d9a:
etc1_at_0d9a:
    adds.n	r6, #0x1
.global etc1_at_0d9c
.Letc1_0d9c:
etc1_at_0d9c:
    cmp.n	r6, #0x8
.global etc1_at_0d9e
.Letc1_0d9e:
etc1_at_0d9e:
    beq.n	.Letc1_0da4
.global etc1_at_0da0
.Letc1_0da0:
etc1_at_0da0:
    adds.n	r7, #0x10
.global etc1_at_0da2
.Letc1_0da2:
etc1_at_0da2:
    b.n	.Letc1_0d64
.global etc1_at_0da4
.Letc1_0da4:
etc1_at_0da4:
    add.n	sp, #0x3c
.global etc1_at_0da6
.Letc1_0da6:
etc1_at_0da6:
    pop.w	{r4, r5, r6, r7, r8, r9, r10, r11, pc}
.global etc1_at_0daa
.Letc1_0daa:
etc1_at_0daa:
    nop.n
.global etc1_at_0dac
.Letc1_0dac:
etc1_at_0dac:
    .word etc1_delta_map - ((etc1_code_origin + (.Letc1_0cfe - .Letc1_start)) + 4)
.global etc1_at_0db0
.Letc1_0db0:
etc1_at_0db0:
    .word etc1_delta_map - ((etc1_code_origin + (.Letc1_0d52 - .Letc1_start)) + 4)

.global etc1_encode_block
.type etc1_encode_block, %function
.thumb_func
etc1_encode_block:
.global etc1_at_0db4
.Letc1_0db4:
etc1_at_0db4:
    push.w	{r4, r5, r6, r7, r8, r9, r10, r11, lr}
.global etc1_at_0db8
.Letc1_0db8:
etc1_at_0db8:
    sub.n	sp, #0x34
.global etc1_at_0dba
.Letc1_0dba:
etc1_at_0dba:
    movs.n	r7, #0x0
.global etc1_at_0dbc
.Letc1_0dbc:
etc1_at_0dbc:
    add.w	r9, sp, #0x28
.global etc1_at_0dc0
.Letc1_0dc0:
etc1_at_0dc0:
    mov.n	r4, r2
.global etc1_at_0dc2
.Letc1_0dc2:
etc1_at_0dc2:
    mov.n	r6, r0
.global etc1_at_0dc4
.Letc1_0dc4:
etc1_at_0dc4:
    mov.n	r5, r1
.global etc1_at_0dc6
.Letc1_0dc6:
etc1_at_0dc6:
    mov.n	r3, r7
.global etc1_at_0dc8
.Letc1_0dc8:
etc1_at_0dc8:
    mov.n	r2, r9
.global etc1_at_0dca
.Letc1_0dca:
etc1_at_0dca:
    mov.w	r8, #0x1
.global etc1_at_0dce
.Letc1_0dce:
etc1_at_0dce:
    add.w	r10, sp, #0x20
.global etc1_at_0dd2
.Letc1_0dd2:
etc1_at_0dd2:
    str.n	r7, [sp]
.global etc1_at_0dd4
.Letc1_0dd4:
etc1_at_0dd4:
    bl	.Letc1_07f8
.global etc1_at_0dd8
.Letc1_0dd8:
etc1_at_0dd8:
    mov.n	r3, r7
.global etc1_at_0dda
.Letc1_0dda:
etc1_at_0dda:
    add.w	r2, r9, #0x3
.global etc1_at_0dde
.Letc1_0dde:
etc1_at_0dde:
    mov.n	r0, r6
.global etc1_at_0de0
.Letc1_0de0:
etc1_at_0de0:
    mov.n	r1, r5
.global etc1_at_0de2
.Letc1_0de2:
etc1_at_0de2:
    str.w	r8, [sp]
.global etc1_at_0de6
.Letc1_0de6:
etc1_at_0de6:
    bl	.Letc1_07f8
.global etc1_at_0dea
.Letc1_0dea:
etc1_at_0dea:
    mov.n	r0, r6
.global etc1_at_0dec
.Letc1_0dec:
etc1_at_0dec:
    mov.n	r1, r5
.global etc1_at_0dee
.Letc1_0dee:
etc1_at_0dee:
    mov.n	r2, r10
.global etc1_at_0df0
.Letc1_0df0:
etc1_at_0df0:
    mov.n	r3, r8
.global etc1_at_0df2
.Letc1_0df2:
etc1_at_0df2:
    str.n	r7, [sp]
.global etc1_at_0df4
.Letc1_0df4:
etc1_at_0df4:
    add.w	r11, sp, #0x14
.global etc1_at_0df8
.Letc1_0df8:
etc1_at_0df8:
    bl	.Letc1_07f8
.global etc1_at_0dfc
.Letc1_0dfc:
etc1_at_0dfc:
    add.w	r2, r10, #0x3
.global etc1_at_0e00
.Letc1_0e00:
etc1_at_0e00:
    mov.n	r0, r6
.global etc1_at_0e02
.Letc1_0e02:
etc1_at_0e02:
    mov.n	r1, r5
.global etc1_at_0e04
.Letc1_0e04:
etc1_at_0e04:
    mov.n	r3, r8
.global etc1_at_0e06
.Letc1_0e06:
etc1_at_0e06:
    str.w	r8, [sp]
.global etc1_at_0e0a
.Letc1_0e0a:
etc1_at_0e0a:
    bl	.Letc1_07f8
.global etc1_at_0e0e
.Letc1_0e0e:
etc1_at_0e0e:
    str.n	r7, [sp]
.global etc1_at_0e10
.Letc1_0e10:
etc1_at_0e10:
    mov.n	r0, r6
.global etc1_at_0e12
.Letc1_0e12:
etc1_at_0e12:
    mov.n	r1, r5
.global etc1_at_0e14
.Letc1_0e14:
etc1_at_0e14:
    mov.n	r2, r9
.global etc1_at_0e16
.Letc1_0e16:
etc1_at_0e16:
    mov.n	r3, r11
.global etc1_at_0e18
.Letc1_0e18:
etc1_at_0e18:
    add.n	r7, sp, #0x8
.global etc1_at_0e1a
.Letc1_0e1a:
etc1_at_0e1a:
    bl	.Letc1_0cd0
.global etc1_at_0e1e
.Letc1_0e1e:
etc1_at_0e1e:
    mov.n	r0, r6
.global etc1_at_0e20
.Letc1_0e20:
etc1_at_0e20:
    mov.n	r1, r5
.global etc1_at_0e22
.Letc1_0e22:
etc1_at_0e22:
    mov.n	r2, r10
.global etc1_at_0e24
.Letc1_0e24:
etc1_at_0e24:
    mov.n	r3, r7
.global etc1_at_0e26
.Letc1_0e26:
etc1_at_0e26:
    str.w	r8, [sp]
.global etc1_at_0e2a
.Letc1_0e2a:
etc1_at_0e2a:
    bl	.Letc1_0cd0
.global etc1_at_0e2e
.Letc1_0e2e:
etc1_at_0e2e:
    ldr.n	r2, [sp, #0x1c]
.global etc1_at_0e30
.Letc1_0e30:
etc1_at_0e30:
    ldr.n	r3, [sp, #0x10]
.global etc1_at_0e32
.Letc1_0e32:
etc1_at_0e32:
    cmp.n	r2, r3
.global etc1_at_0e34
.Letc1_0e34:
etc1_at_0e34:
    itt	hi
.global etc1_at_0e36
.Letc1_0e36:
etc1_at_0e36:
    ldmhi.w	r7, {r0, r1, r2}
.global etc1_at_0e3a
.Letc1_0e3a:
etc1_at_0e3a:
    stmhi.w	r11, {r0, r1, r2}
.global etc1_at_0e3e
.Letc1_0e3e:
etc1_at_0e3e:
    ldr.n	r3, [sp, #0x14]
.global etc1_at_0e40
.Letc1_0e40:
etc1_at_0e40:
    strb.n	r3, [r4, #0x3]
.global etc1_at_0e42
.Letc1_0e42:
etc1_at_0e42:
    lsrs.n	r1, r3, #0x18
.global etc1_at_0e44
.Letc1_0e44:
etc1_at_0e44:
    lsrs.n	r0, r3, #0x10
.global etc1_at_0e46
.Letc1_0e46:
etc1_at_0e46:
    lsrs.n	r2, r3, #0x8
.global etc1_at_0e48
.Letc1_0e48:
etc1_at_0e48:
    ldr.n	r3, [sp, #0x18]
.global etc1_at_0e4a
.Letc1_0e4a:
etc1_at_0e4a:
    strb.n	r2, [r4, #0x2]
.global etc1_at_0e4c
.Letc1_0e4c:
etc1_at_0e4c:
    adds.n	r2, r4, #0x4
.global etc1_at_0e4e
.Letc1_0e4e:
etc1_at_0e4e:
    strb.n	r1, [r4]
.global etc1_at_0e50
.Letc1_0e50:
etc1_at_0e50:
    strb.n	r0, [r4, #0x1]
.global etc1_at_0e52
.Letc1_0e52:
etc1_at_0e52:
    lsrs.n	r1, r3, #0x18
.global etc1_at_0e54
.Letc1_0e54:
etc1_at_0e54:
    lsrs.n	r0, r3, #0x10
.global etc1_at_0e56
.Letc1_0e56:
etc1_at_0e56:
    strb.n	r1, [r4, #0x4]
.global etc1_at_0e58
.Letc1_0e58:
etc1_at_0e58:
    lsrs.n	r1, r3, #0x8
.global etc1_at_0e5a
.Letc1_0e5a:
etc1_at_0e5a:
    strb.n	r0, [r2, #0x1]
.global etc1_at_0e5c
.Letc1_0e5c:
etc1_at_0e5c:
    strb.n	r1, [r2, #0x2]
.global etc1_at_0e5e
.Letc1_0e5e:
etc1_at_0e5e:
    strb.n	r3, [r2, #0x3]
.global etc1_at_0e60
.Letc1_0e60:
etc1_at_0e60:
    add.n	sp, #0x34
.global etc1_at_0e62
.Letc1_0e62:
etc1_at_0e62:
    pop.w	{r4, r5, r6, r7, r8, r9, r10, r11, pc}
.global etc1_at_0e66
.Letc1_0e66:
etc1_at_0e66:
    nop.n

.global etc1_get_encoded_data_size
.type etc1_get_encoded_data_size, %function
.thumb_func
etc1_get_encoded_data_size:
.global etc1_at_0e68
.Letc1_0e68:
etc1_at_0e68:
    adds.n	r2, r1, #0x3
.global etc1_at_0e6a
.Letc1_0e6a:
etc1_at_0e6a:
    adds.n	r3, r0, #0x3
.global etc1_at_0e6c
.Letc1_0e6c:
etc1_at_0e6c:
    bic	r1, r2, #0x3
.global etc1_at_0e70
.Letc1_0e70:
etc1_at_0e70:
    bic	r2, r3, #0x3
.global etc1_at_0e74
.Letc1_0e74:
etc1_at_0e74:
    mul	r0, r2, r1
.global etc1_at_0e78
.Letc1_0e78:
etc1_at_0e78:
    lsrs.n	r0, r0, #0x1
.global etc1_at_0e7a
.Letc1_0e7a:
etc1_at_0e7a:
    bx.n	lr

.global etc1_pkm_format_header
.type etc1_pkm_format_header, %function
.thumb_func
etc1_pkm_format_header:
.global etc1_at_0e7c
.Letc1_0e7c:
etc1_at_0e7c:
    push.n	{r4, r5, r6, lr}
.global etc1_at_0e7e
.Letc1_0e7e:
etc1_at_0e7e:
    mov.n	r4, r0
.global etc1_at_0e80
.Letc1_0e80:
etc1_at_0e80:
    ldr.n	r0, .Letc1_0ec4
.global etc1_at_0e82
.Letc1_0e82:
etc1_at_0e82:
    mov.n	r6, r1
.global etc1_at_0e84
.Letc1_0e84:
etc1_at_0e84:
    mov.n	r5, r2
.global etc1_at_0e86
.Letc1_0e86:
etc1_at_0e86:
    movs.n	r2, #0x6
.global etc1_at_0e88
.Letc1_0e88:
etc1_at_0e88:
    add.n	r0, pc
.global etc1_at_0e8a
.Letc1_0e8a:
etc1_at_0e8a:
    adds.w	r1, r0, #0xa0
.global etc1_at_0e8e
.Letc1_0e8e:
etc1_at_0e8e:
    mov.n	r0, r4
.global etc1_at_0e90
.Letc1_0e90:
etc1_at_0e90:
    blx	.Letc1_05b8
.global etc1_at_0e94
.Letc1_0e94:
etc1_at_0e94:
    adds.n	r2, r6, #0x3
.global etc1_at_0e96
.Letc1_0e96:
etc1_at_0e96:
    adds.n	r3, r5, #0x3
.global etc1_at_0e98
.Letc1_0e98:
etc1_at_0e98:
    bic	r2, r2, #0x3
.global etc1_at_0e9c
.Letc1_0e9c:
etc1_at_0e9c:
    bic	r3, r3, #0x3
.global etc1_at_0ea0
.Letc1_0ea0:
etc1_at_0ea0:
    adds.n	r0, r4, #0x6
.global etc1_at_0ea2
.Letc1_0ea2:
etc1_at_0ea2:
    movs.n	r1, #0x0
.global etc1_at_0ea4
.Letc1_0ea4:
etc1_at_0ea4:
    strb.n	r1, [r4, #0x6]
.global etc1_at_0ea6
.Letc1_0ea6:
etc1_at_0ea6:
    strb.n	r1, [r0, #0x1]
.global etc1_at_0ea8
.Letc1_0ea8:
etc1_at_0ea8:
    lsrs.n	r1, r2, #0x8
.global etc1_at_0eaa
.Letc1_0eaa:
etc1_at_0eaa:
    strb.n	r2, [r4, #0x9]
.global etc1_at_0eac
.Letc1_0eac:
etc1_at_0eac:
    lsrs.n	r0, r6, #0x8
.global etc1_at_0eae
.Letc1_0eae:
etc1_at_0eae:
    lsrs.n	r2, r3, #0x8
.global etc1_at_0eb0
.Letc1_0eb0:
etc1_at_0eb0:
    strb.n	r3, [r4, #0xb]
.global etc1_at_0eb2
.Letc1_0eb2:
etc1_at_0eb2:
    strb.n	r1, [r4, #0x8]
.global etc1_at_0eb4
.Letc1_0eb4:
etc1_at_0eb4:
    lsrs.n	r3, r5, #0x8
.global etc1_at_0eb6
.Letc1_0eb6:
etc1_at_0eb6:
    strb.n	r2, [r4, #0xa]
.global etc1_at_0eb8
.Letc1_0eb8:
etc1_at_0eb8:
    strb.n	r0, [r4, #0xc]
.global etc1_at_0eba
.Letc1_0eba:
etc1_at_0eba:
    strb.n	r6, [r4, #0xd]
.global etc1_at_0ebc
.Letc1_0ebc:
etc1_at_0ebc:
    strb.n	r3, [r4, #0xe]
.global etc1_at_0ebe
.Letc1_0ebe:
etc1_at_0ebe:
    strb.n	r5, [r4, #0xf]
.global etc1_at_0ec0
.Letc1_0ec0:
etc1_at_0ec0:
    pop.n	{r4, r5, r6, pc}
.global etc1_at_0ec2
.Letc1_0ec2:
etc1_at_0ec2:
    nop.n
.global etc1_at_0ec4
.Letc1_0ec4:
etc1_at_0ec4:
    .word etc1_delta_map - ((etc1_code_origin + (.Letc1_0e88 - .Letc1_start)) + 4)

.global etc1_pkm_get_width
.type etc1_pkm_get_width, %function
.thumb_func
etc1_pkm_get_width:
.global etc1_at_0ec8
.Letc1_0ec8:
etc1_at_0ec8:
    ldrb.n	r3, [r0, #0xd]
.global etc1_at_0eca
.Letc1_0eca:
etc1_at_0eca:
    ldrb.n	r0, [r0, #0xc]
.global etc1_at_0ecc
.Letc1_0ecc:
etc1_at_0ecc:
    orr.w	r0, r3, r0, lsl #8
.global etc1_at_0ed0
.Letc1_0ed0:
etc1_at_0ed0:
    bx.n	lr
.global etc1_at_0ed2
.Letc1_0ed2:
etc1_at_0ed2:
    nop.n

.global etc1_pkm_get_height
.type etc1_pkm_get_height, %function
.thumb_func
etc1_pkm_get_height:
.global etc1_at_0ed4
.Letc1_0ed4:
etc1_at_0ed4:
    ldrb.n	r3, [r0, #0xf]
.global etc1_at_0ed6
.Letc1_0ed6:
etc1_at_0ed6:
    ldrb.n	r0, [r0, #0xe]
.global etc1_at_0ed8
.Letc1_0ed8:
etc1_at_0ed8:
    orr.w	r0, r3, r0, lsl #8
.global etc1_at_0edc
.Letc1_0edc:
etc1_at_0edc:
    bx.n	lr
.global etc1_at_0ede
.Letc1_0ede:
etc1_at_0ede:
    nop.n

.global etc1_pkm_is_valid
.type etc1_pkm_is_valid, %function
.thumb_func
etc1_pkm_is_valid:
.global etc1_at_0ee0
.Letc1_0ee0:
etc1_at_0ee0:
    ldr.n	r1, .Letc1_0f58
.global etc1_at_0ee2
.Letc1_0ee2:
etc1_at_0ee2:
    movs.n	r2, #0x6
.global etc1_at_0ee4
.Letc1_0ee4:
etc1_at_0ee4:
    push.w	{r4, r5, r6, r7, r8, lr}
.global etc1_at_0ee8
.Letc1_0ee8:
etc1_at_0ee8:
    add.n	r1, pc
.global etc1_at_0eea
.Letc1_0eea:
etc1_at_0eea:
    adds.n	r1, #0xa0
.global etc1_at_0eec
.Letc1_0eec:
etc1_at_0eec:
    mov.n	r4, r0
.global etc1_at_0eee
.Letc1_0eee:
etc1_at_0eee:
    blx	.Letc1_05c4
.global etc1_at_0ef2
.Letc1_0ef2:
etc1_at_0ef2:
    cmp.n	r0, #0x0
.global etc1_at_0ef4
.Letc1_0ef4:
etc1_at_0ef4:
    bne.n	.Letc1_0f52
.global etc1_at_0ef6
.Letc1_0ef6:
etc1_at_0ef6:
    ldrb.n	r0, [r4, #0x8]
.global etc1_at_0ef8
.Letc1_0ef8:
etc1_at_0ef8:
    ldrb.n	r2, [r4, #0xc]
.global etc1_at_0efa
.Letc1_0efa:
etc1_at_0efa:
    ldrb.n	r5, [r4, #0x9]
.global etc1_at_0efc
.Letc1_0efc:
etc1_at_0efc:
    ldrb.n	r3, [r4, #0xd]
.global etc1_at_0efe
.Letc1_0efe:
etc1_at_0efe:
    orr.w	r1, r5, r0, lsl #8
.global etc1_at_0f02
.Letc1_0f02:
etc1_at_0f02:
    ldrb.n	r7, [r4, #0x7]
.global etc1_at_0f04
.Letc1_0f04:
etc1_at_0f04:
    orr.w	r2, r3, r2, lsl #8
.global etc1_at_0f08
.Letc1_0f08:
etc1_at_0f08:
    ldrb.n	r6, [r4, #0xa]
.global etc1_at_0f0a
.Letc1_0f0a:
etc1_at_0f0a:
    ldrb.n	r0, [r4, #0xb]
.global etc1_at_0f0c
.Letc1_0f0c:
etc1_at_0f0c:
    ldrb.n	r3, [r4, #0xe]
.global etc1_at_0f0e
.Letc1_0f0e:
etc1_at_0f0e:
    ldrb.n	r5, [r4, #0xf]
.global etc1_at_0f10
.Letc1_0f10:
etc1_at_0f10:
    ldrb.n	r4, [r4, #0x6]
.global etc1_at_0f12
.Letc1_0f12:
etc1_at_0f12:
    orrs.w	r4, r7, r4, lsl #8
.global etc1_at_0f16
.Letc1_0f16:
etc1_at_0f16:
    ite	ne
.global etc1_at_0f18
.Letc1_0f18:
etc1_at_0f18:
    movne.n	r4, #0x0
.global etc1_at_0f1a
.Letc1_0f1a:
etc1_at_0f1a:
    moveq.n	r4, #0x1
.global etc1_at_0f1c
.Letc1_0f1c:
etc1_at_0f1c:
    cmp.n	r1, r2
.global etc1_at_0f1e
.Letc1_0f1e:
etc1_at_0f1e:
    ite	lo
.global etc1_at_0f20
.Letc1_0f20:
etc1_at_0f20:
    movlo.n	r4, #0x0
.global etc1_at_0f22
.Letc1_0f22:
etc1_at_0f22:
    andhs	r4, r4, #0x1
.global etc1_at_0f26
.Letc1_0f26:
etc1_at_0f26:
    cbz	r4, .Letc1_0f52
.global etc1_at_0f28
.Letc1_0f28:
etc1_at_0f28:
    orr.w	r0, r0, r6, lsl #8
.global etc1_at_0f2c
.Letc1_0f2c:
etc1_at_0f2c:
    orr.w	r3, r5, r3, lsl #8
.global etc1_at_0f30
.Letc1_0f30:
etc1_at_0f30:
    subs.n	r2, r1, r2
.global etc1_at_0f32
.Letc1_0f32:
etc1_at_0f32:
    cmp.n	r0, r3
.global etc1_at_0f34
.Letc1_0f34:
etc1_at_0f34:
    ite	lo
.global etc1_at_0f36
.Letc1_0f36:
etc1_at_0f36:
    movlo.n	r4, #0x0
.global etc1_at_0f38
.Letc1_0f38:
etc1_at_0f38:
    movhs.n	r4, #0x1
.global etc1_at_0f3a
.Letc1_0f3a:
etc1_at_0f3a:
    cmp.n	r2, #0x3
.global etc1_at_0f3c
.Letc1_0f3c:
etc1_at_0f3c:
    ite	hi
.global etc1_at_0f3e
.Letc1_0f3e:
etc1_at_0f3e:
    movhi.n	r1, #0x0
.global etc1_at_0f40
.Letc1_0f40:
etc1_at_0f40:
    andls	r1, r4, #0x1
.global etc1_at_0f44
.Letc1_0f44:
etc1_at_0f44:
    cbz	r1, .Letc1_0f52
.global etc1_at_0f46
.Letc1_0f46:
etc1_at_0f46:
    subs.n	r0, r0, r3
.global etc1_at_0f48
.Letc1_0f48:
etc1_at_0f48:
    cmp.n	r0, #0x3
.global etc1_at_0f4a
.Letc1_0f4a:
etc1_at_0f4a:
    ite	hi
.global etc1_at_0f4c
.Letc1_0f4c:
etc1_at_0f4c:
    movhi.n	r0, #0x0
.global etc1_at_0f4e
.Letc1_0f4e:
etc1_at_0f4e:
    movls.n	r0, #0x1
.global etc1_at_0f50
.Letc1_0f50:
etc1_at_0f50:
    b.n	.Letc1_0f54
.global etc1_at_0f52
.Letc1_0f52:
etc1_at_0f52:
    movs.n	r0, #0x0
.global etc1_at_0f54
.Letc1_0f54:
etc1_at_0f54:
    pop.w	{r4, r5, r6, r7, r8, pc}
.global etc1_at_0f58
.Letc1_0f58:
etc1_at_0f58:
    .word etc1_delta_map - ((etc1_code_origin + (.Letc1_0ee8 - .Letc1_start)) + 4)

.global etc1_decode_image
.type etc1_decode_image, %function
.thumb_func
etc1_decode_image:
.global etc1_at_0f5c
.Letc1_0f5c:
etc1_at_0f5c:
    push.w	{r4, r5, r6, r7, r8, r9, r10, r11, lr}
.global etc1_at_0f60
.Letc1_0f60:
etc1_at_0f60:
    sub.n	sp, #0x6c
.global etc1_at_0f62
.Letc1_0f62:
etc1_at_0f62:
    ldr.n	r4, .Letc1_1084
.global etc1_at_0f64
.Letc1_0f64:
etc1_at_0f64:
    mov.n	r12, r0
.global etc1_at_0f66
.Letc1_0f66:
etc1_at_0f66:
    str.n	r3, [sp, #0xc]
.global etc1_at_0f68
.Letc1_0f68:
etc1_at_0f68:
    ldr.n	r3, .Letc1_1088
.global etc1_at_0f6a
.Letc1_0f6a:
etc1_at_0f6a:
    add.n	r4, pc
.global etc1_at_0f6c
.Letc1_0f6c:
etc1_at_0f6c:
    str.n	r2, [sp, #0x8]
.global etc1_at_0f6e
.Letc1_0f6e:
etc1_at_0f6e:
    ldr.n	r2, [r4, r3]
.global etc1_at_0f70
.Letc1_0f70:
etc1_at_0f70:
    ldr.n	r0, [r2]
.global etc1_at_0f72
.Letc1_0f72:
etc1_at_0f72:
    str.n	r0, [sp, #0x64]
.global etc1_at_0f74
.Letc1_0f74:
etc1_at_0f74:
    ldr.n	r0, [sp, #0x90]
.global etc1_at_0f76
.Letc1_0f76:
etc1_at_0f76:
    subs.n	r3, r0, #0x2
.global etc1_at_0f78
.Letc1_0f78:
etc1_at_0f78:
    cmp.n	r3, #0x1
.global etc1_at_0f7a
.Letc1_0f7a:
etc1_at_0f7a:
    it	hi
.global etc1_at_0f7c
.Letc1_0f7c:
etc1_at_0f7c:
    movhi.w	r0, #0xffffffff
.global etc1_at_0f80
.Letc1_0f80:
etc1_at_0f80:
    bhi.n	.Letc1_1068
.global etc1_at_0f82
.Letc1_0f82:
etc1_at_0f82:
    ldr.n	r2, [sp, #0x8]
.global etc1_at_0f84
.Letc1_0f84:
etc1_at_0f84:
    mov.n	r11, r1
.global etc1_at_0f86
.Letc1_0f86:
etc1_at_0f86:
    ldr.n	r5, [sp, #0xc]
.global etc1_at_0f88
.Letc1_0f88:
etc1_at_0f88:
    add.n	r1, sp, #0x34
.global etc1_at_0f8a
.Letc1_0f8a:
etc1_at_0f8a:
    adds.n	r0, r2, #0x3
.global etc1_at_0f8c
.Letc1_0f8c:
etc1_at_0f8c:
    str.n	r1, [sp, #0x10]
.global etc1_at_0f8e
.Letc1_0f8e:
etc1_at_0f8e:
    adds.n	r2, r5, #0x3
.global etc1_at_0f90
.Letc1_0f90:
etc1_at_0f90:
    bic	r3, r0, #0x3
.global etc1_at_0f94
.Letc1_0f94:
etc1_at_0f94:
    bic	r0, r2, #0x3
.global etc1_at_0f98
.Letc1_0f98:
etc1_at_0f98:
    str.n	r3, [sp, #0x20]
.global etc1_at_0f9a
.Letc1_0f9a:
etc1_at_0f9a:
    ldr.n	r2, [sp, #0x90]
.global etc1_at_0f9c
.Letc1_0f9c:
etc1_at_0f9c:
    mov.n	r8, r12
.global etc1_at_0f9e
.Letc1_0f9e:
etc1_at_0f9e:
    ldr.n	r3, [sp, #0x94]
.global etc1_at_0fa0
.Letc1_0fa0:
etc1_at_0fa0:
    str.n	r0, [sp, #0x1c]
.global etc1_at_0fa2
.Letc1_0fa2:
etc1_at_0fa2:
    str.n	r4, [sp, #0x2c]
.global etc1_at_0fa4
.Letc1_0fa4:
etc1_at_0fa4:
    lsls.n	r0, r2, #0x2
.global etc1_at_0fa6
.Letc1_0fa6:
etc1_at_0fa6:
    lsls.n	r5, r3, #0x2
.global etc1_at_0fa8
.Letc1_0fa8:
etc1_at_0fa8:
    str.n	r0, [sp, #0x28]
.global etc1_at_0faa
.Letc1_0faa:
etc1_at_0faa:
    str.n	r5, [sp, #0x18]
.global etc1_at_0fac
.Letc1_0fac:
etc1_at_0fac:
    movs.n	r5, #0x0
.global etc1_at_0fae
.Letc1_0fae:
etc1_at_0fae:
    b.n	.Letc1_105e
.global etc1_at_0fb0
.Letc1_0fb0:
etc1_at_0fb0:
    ldr.n	r1, [sp, #0xc]
.global etc1_at_0fb2
.Letc1_0fb2:
etc1_at_0fb2:
    mov.n	r10, r11
.global etc1_at_0fb4
.Letc1_0fb4:
etc1_at_0fb4:
    mov.n	r9, r5
.global etc1_at_0fb6
.Letc1_0fb6:
etc1_at_0fb6:
    subs.n	r4, r1, r5
.global etc1_at_0fb8
.Letc1_0fb8:
etc1_at_0fb8:
    cmp.n	r4, #0x4
.global etc1_at_0fba
.Letc1_0fba:
etc1_at_0fba:
    it	hs
.global etc1_at_0fbc
.Letc1_0fbc:
etc1_at_0fbc:
    movhs.n	r4, #0x4
.global etc1_at_0fbe
.Letc1_0fbe:
etc1_at_0fbe:
    str.n	r4, [sp, #0x14]
.global etc1_at_0fc0
.Letc1_0fc0:
etc1_at_0fc0:
    movs.n	r4, #0x0
.global etc1_at_0fc2
.Letc1_0fc2:
etc1_at_0fc2:
    b.n	.Letc1_1050
.global etc1_at_0fc4
.Letc1_0fc4:
etc1_at_0fc4:
    ldr.n	r0, [sp, #0x8]
.global etc1_at_0fc6
.Letc1_0fc6:
etc1_at_0fc6:
    movs.n	r7, #0x3
.global etc1_at_0fc8
.Letc1_0fc8:
etc1_at_0fc8:
    ldr.n	r1, [sp, #0x10]
.global etc1_at_0fca
.Letc1_0fca:
etc1_at_0fca:
    subs.n	r3, r0, r4
.global etc1_at_0fcc
.Letc1_0fcc:
etc1_at_0fcc:
    mov.n	r0, r8
.global etc1_at_0fce
.Letc1_0fce:
etc1_at_0fce:
    cmp.n	r3, #0x4
.global etc1_at_0fd0
.Letc1_0fd0:
etc1_at_0fd0:
    it	hs
.global etc1_at_0fd2
.Letc1_0fd2:
etc1_at_0fd2:
    movhs.n	r3, #0x4
.global etc1_at_0fd4
.Letc1_0fd4:
etc1_at_0fd4:
    str.n	r3, [sp, #0x4]
.global etc1_at_0fd6
.Letc1_0fd6:
etc1_at_0fd6:
    bl	.Letc1_06cc
.global etc1_at_0fda
.Letc1_0fda:
etc1_at_0fda:
    ldr.n	r5, [sp, #0x4]
.global etc1_at_0fdc
.Letc1_0fdc:
etc1_at_0fdc:
    add.w	r8, r8, #0x8
.global etc1_at_0fe0
.Letc1_0fe0:
etc1_at_0fe0:
    mul	r6, r7, r5
.global etc1_at_0fe4
.Letc1_0fe4:
etc1_at_0fe4:
    mov.n	r5, r10
.global etc1_at_0fe6
.Letc1_0fe6:
etc1_at_0fe6:
    movs.n	r7, #0x0
.global etc1_at_0fe8
.Letc1_0fe8:
etc1_at_0fe8:
    str.n	r6, [sp, #0x24]
.global etc1_at_0fea
.Letc1_0fea:
etc1_at_0fea:
    ldr.n	r6, [sp, #0x10]
.global etc1_at_0fec
.Letc1_0fec:
etc1_at_0fec:
    b.n	.Letc1_1044
.global etc1_at_0fee
.Letc1_0fee:
etc1_at_0fee:
    ldr.n	r2, [sp, #0x90]
.global etc1_at_0ff0
.Letc1_0ff0:
etc1_at_0ff0:
    cmp.n	r2, #0x3
.global etc1_at_0ff2
.Letc1_0ff2:
etc1_at_0ff2:
    beq.n	.Letc1_0ffc
.global etc1_at_0ff4
.Letc1_0ff4:
etc1_at_0ff4:
    mov.n	r2, r5
.global etc1_at_0ff6
.Letc1_0ff6:
etc1_at_0ff6:
    mov.n	r3, r6
.global etc1_at_0ff8
.Letc1_0ff8:
etc1_at_0ff8:
    movs.n	r1, #0x0
.global etc1_at_0ffa
.Letc1_0ffa:
etc1_at_0ffa:
    b.n	.Letc1_1032
.global etc1_at_0ffc
.Letc1_0ffc:
etc1_at_0ffc:
    mov.n	r0, r5
.global etc1_at_0ffe
.Letc1_0ffe:
etc1_at_0ffe:
    mov.n	r1, r6
.global etc1_at_1000
.Letc1_1000:
etc1_at_1000:
    ldr.n	r2, [sp, #0x24]
.global etc1_at_1002
.Letc1_1002:
etc1_at_1002:
    blx	.Letc1_05b8
.global etc1_at_1006
.Letc1_1006:
etc1_at_1006:
    b.n	.Letc1_103c
.global etc1_at_1008
.Letc1_1008:
etc1_at_1008:
    ldrb	lr, [r3, #-2]
.global etc1_at_100c
.Letc1_100c:
etc1_at_100c:
    adds.n	r1, #0x1
.global etc1_at_100e
.Letc1_100e:
etc1_at_100e:
    ldrb	r0, [r3, #-3]
.global etc1_at_1012
.Letc1_1012:
etc1_at_1012:
    asr.w	r12, lr, #0x2
.global etc1_at_1016
.Letc1_1016:
etc1_at_1016:
    asrs.n	r0, r0, #0x3
.global etc1_at_1018
.Letc1_1018:
etc1_at_1018:
    lsl.w	lr, r12, #0x5
.global etc1_at_101c
.Letc1_101c:
etc1_at_101c:
    orr.w	r12, lr, r0, lsl #11
.global etc1_at_1020
.Letc1_1020:
etc1_at_1020:
    ldrb	lr, [r3, #-1]
.global etc1_at_1024
.Letc1_1024:
etc1_at_1024:
    orr.w	r0, r12, lr, lsr #3
.global etc1_at_1028
.Letc1_1028:
etc1_at_1028:
    strb	r0, [r2, #-2]
.global etc1_at_102c
.Letc1_102c:
etc1_at_102c:
    lsrs.n	r0, r0, #0x8
.global etc1_at_102e
.Letc1_102e:
etc1_at_102e:
    strb	r0, [r2, #-1]
.global etc1_at_1032
.Letc1_1032:
etc1_at_1032:
    ldr.n	r0, [sp, #0x4]
.global etc1_at_1034
.Letc1_1034:
etc1_at_1034:
    adds.n	r3, #0x3
.global etc1_at_1036
.Letc1_1036:
etc1_at_1036:
    adds.n	r2, #0x2
.global etc1_at_1038
.Letc1_1038:
etc1_at_1038:
    cmp.n	r1, r0
.global etc1_at_103a
.Letc1_103a:
etc1_at_103a:
    blo.n	.Letc1_1008
.global etc1_at_103c
.Letc1_103c:
etc1_at_103c:
    ldr.n	r1, [sp, #0x94]
.global etc1_at_103e
.Letc1_103e:
etc1_at_103e:
    adds.n	r7, #0x1
.global etc1_at_1040
.Letc1_1040:
etc1_at_1040:
    adds.n	r6, #0xc
.global etc1_at_1042
.Letc1_1042:
etc1_at_1042:
    adds.n	r5, r5, r1
.global etc1_at_1044
.Letc1_1044:
etc1_at_1044:
    ldr.n	r3, [sp, #0x14]
.global etc1_at_1046
.Letc1_1046:
etc1_at_1046:
    cmp.n	r7, r3
.global etc1_at_1048
.Letc1_1048:
etc1_at_1048:
    blo.n	.Letc1_0fee
.global etc1_at_104a
.Letc1_104a:
etc1_at_104a:
    ldr.n	r5, [sp, #0x28]
.global etc1_at_104c
.Letc1_104c:
etc1_at_104c:
    adds.n	r4, #0x4
.global etc1_at_104e
.Letc1_104e:
etc1_at_104e:
    add.n	r10, r5
.global etc1_at_1050
.Letc1_1050:
etc1_at_1050:
    ldr.n	r2, [sp, #0x20]
.global etc1_at_1052
.Letc1_1052:
etc1_at_1052:
    cmp.n	r4, r2
.global etc1_at_1054
.Letc1_1054:
etc1_at_1054:
    blo.n	.Letc1_0fc4
.global etc1_at_1056
.Letc1_1056:
etc1_at_1056:
    ldr.n	r4, [sp, #0x18]
.global etc1_at_1058
.Letc1_1058:
etc1_at_1058:
    mov.n	r0, r9
.global etc1_at_105a
.Letc1_105a:
etc1_at_105a:
    adds.n	r5, r0, #0x4
.global etc1_at_105c
.Letc1_105c:
etc1_at_105c:
    add.n	r11, r4
.global etc1_at_105e
.Letc1_105e:
etc1_at_105e:
    ldr.n	r1, [sp, #0x1c]
.global etc1_at_1060
.Letc1_1060:
etc1_at_1060:
    cmp.n	r5, r1
.global etc1_at_1062
.Letc1_1062:
etc1_at_1062:
    blo.n	.Letc1_0fb0
.global etc1_at_1064
.Letc1_1064:
etc1_at_1064:
    ldr.n	r4, [sp, #0x2c]
.global etc1_at_1066
.Letc1_1066:
etc1_at_1066:
    movs.n	r0, #0x0
.global etc1_at_1068
.Letc1_1068:
etc1_at_1068:
    ldr.w	r12, .Letc1_1088
.global etc1_at_106c
.Letc1_106c:
etc1_at_106c:
    ldr.n	r2, [sp, #0x64]
.global etc1_at_106e
.Letc1_106e:
etc1_at_106e:
    ldr.w	r1, [r4, r12]
.global etc1_at_1072
.Letc1_1072:
etc1_at_1072:
    ldr.n	r3, [r1]
.global etc1_at_1074
.Letc1_1074:
etc1_at_1074:
    cmp.n	r2, r3
.global etc1_at_1076
.Letc1_1076:
etc1_at_1076:
    beq.n	.Letc1_107c
.global etc1_at_1078
.Letc1_1078:
etc1_at_1078:
    blx	.Letc1_05d0
.global etc1_at_107c
.Letc1_107c:
etc1_at_107c:
    add.n	sp, #0x6c
.global etc1_at_107e
.Letc1_107e:
etc1_at_107e:
    pop.w	{r4, r5, r6, r7, r8, r9, r10, r11, pc}
.global etc1_at_1082
.Letc1_1082:
etc1_at_1082:
    nop.n
.global etc1_at_1084
.Letc1_1084:
etc1_at_1084:
    .word etc1_pltgot - ((etc1_code_origin + (.Letc1_0f6a - .Letc1_start)) + 4)
.global etc1_at_1088
.Letc1_1088:
etc1_at_1088:
    .word etc1_guard_got - etc1_pltgot

.global etc1_encode_image
.type etc1_encode_image, %function
.thumb_func
etc1_encode_image:
.global etc1_at_108c
.Letc1_108c:
etc1_at_108c:
    push.w	{r4, r5, r6, r7, r8, r9, r10, r11, lr}
.global etc1_at_1090
.Letc1_1090:
etc1_at_1090:
    ldr.n	r4, .Letc1_1214
.global etc1_at_1092
.Letc1_1092:
etc1_at_1092:
    sub.n	sp, #0x8c
.global etc1_at_1094
.Letc1_1094:
etc1_at_1094:
    ldr.w	r12, .Letc1_1218
.global etc1_at_1098
.Letc1_1098:
etc1_at_1098:
    add.n	r4, pc
.global etc1_at_109a
.Letc1_109a:
etc1_at_109a:
    str.n	r2, [sp, #0x20]
.global etc1_at_109c
.Letc1_109c:
etc1_at_109c:
    ldr.n	r2, [sp, #0xb4]
.global etc1_at_109e
.Letc1_109e:
etc1_at_109e:
    str.n	r3, [sp, #0x8]
.global etc1_at_10a0
.Letc1_10a0:
etc1_at_10a0:
    ldr.w	r3, [r4, r12]
.global etc1_at_10a4
.Letc1_10a4:
etc1_at_10a4:
    str.n	r2, [sp, #0xc]
.global etc1_at_10a6
.Letc1_10a6:
etc1_at_10a6:
    ldr.n	r2, [sp, #0x8]
.global etc1_at_10a8
.Letc1_10a8:
etc1_at_10a8:
    str.n	r1, [sp, #0x1c]
.global etc1_at_10aa
.Letc1_10aa:
etc1_at_10aa:
    ldr.n	r1, [r3]
.global etc1_at_10ac
.Letc1_10ac:
etc1_at_10ac:
    subs.n	r3, r2, #0x2
.global etc1_at_10ae
.Letc1_10ae:
etc1_at_10ae:
    cmp.n	r3, #0x1
.global etc1_at_10b0
.Letc1_10b0:
etc1_at_10b0:
    it	hi
.global etc1_at_10b2
.Letc1_10b2:
etc1_at_10b2:
    movhi.w	r0, #0xffffffff
.global etc1_at_10b6
.Letc1_10b6:
etc1_at_10b6:
    str.n	r1, [sp, #0x84]
.global etc1_at_10b8
.Letc1_10b8:
etc1_at_10b8:
    bhi.w	.Letc1_11f8
.global etc1_at_10bc
.Letc1_10bc:
etc1_at_10bc:
    ldr.n	r1, [sp, #0x1c]
.global etc1_at_10be
.Letc1_10be:
etc1_at_10be:
    mov.n	r11, r4
.global etc1_at_10c0
.Letc1_10c0:
etc1_at_10c0:
    ldr.n	r5, [sp, #0x20]
.global etc1_at_10c2
.Letc1_10c2:
etc1_at_10c2:
    adds.n	r3, r1, #0x3
.global etc1_at_10c4
.Letc1_10c4:
etc1_at_10c4:
    str.n	r0, [sp, #0x4]
.global etc1_at_10c6
.Letc1_10c6:
etc1_at_10c6:
    bic	r2, r3, #0x3
.global etc1_at_10ca
.Letc1_10ca:
etc1_at_10ca:
    adds.n	r3, r5, #0x3
.global etc1_at_10cc
.Letc1_10cc:
etc1_at_10cc:
    str.n	r2, [sp, #0x40]
.global etc1_at_10ce
.Letc1_10ce:
etc1_at_10ce:
    bic	r1, r3, #0x3
.global etc1_at_10d2
.Letc1_10d2:
etc1_at_10d2:
    ldr.n	r2, [sp, #0xb0]
.global etc1_at_10d4
.Letc1_10d4:
etc1_at_10d4:
    add.n	r0, sp, #0x4c
.global etc1_at_10d6
.Letc1_10d6:
etc1_at_10d6:
    str.n	r1, [sp, #0x3c]
.global etc1_at_10d8
.Letc1_10d8:
etc1_at_10d8:
    ldr.n	r3, .Letc1_121c
.global etc1_at_10da
.Letc1_10da:
etc1_at_10da:
    ldr.n	r1, .Letc1_1220
.global etc1_at_10dc
.Letc1_10dc:
etc1_at_10dc:
    lsls.n	r5, r2, #0x2
.global etc1_at_10de
.Letc1_10de:
etc1_at_10de:
    add.n	r3, pc
.global etc1_at_10e0
.Letc1_10e0:
etc1_at_10e0:
    str.n	r5, [sp, #0x2c]
.global etc1_at_10e2
.Letc1_10e2:
etc1_at_10e2:
    add.n	r1, pc
.global etc1_at_10e4
.Letc1_10e4:
etc1_at_10e4:
    movs.n	r5, #0x0
.global etc1_at_10e6
.Letc1_10e6:
etc1_at_10e6:
    str.n	r3, [sp, #0x10]
.global etc1_at_10e8
.Letc1_10e8:
etc1_at_10e8:
    str.n	r1, [sp, #0x14]
.global etc1_at_10ea
.Letc1_10ea:
etc1_at_10ea:
    str.n	r0, [sp, #0x28]
.global etc1_at_10ec
.Letc1_10ec:
etc1_at_10ec:
    b.n	.Letc1_11ec
.global etc1_at_10ee
.Letc1_10ee:
etc1_at_10ee:
    ldr.n	r4, [sp, #0x20]
.global etc1_at_10f0
.Letc1_10f0:
etc1_at_10f0:
    ldr.n	r1, [sp, #0x10]
.global etc1_at_10f2
.Letc1_10f2:
etc1_at_10f2:
    subs.n	r0, r4, r5
.global etc1_at_10f4
.Letc1_10f4:
etc1_at_10f4:
    ldr.n	r2, [sp, #0x8]
.global etc1_at_10f6
.Letc1_10f6:
etc1_at_10f6:
    cmp.n	r0, #0x4
.global etc1_at_10f8
.Letc1_10f8:
etc1_at_10f8:
    it	hs
.global etc1_at_10fa
.Letc1_10fa:
etc1_at_10fa:
    movhs.n	r0, #0x4
.global etc1_at_10fc
.Letc1_10fc:
etc1_at_10fc:
    ldr.w	r10, [sp, #0x4]
.global etc1_at_1100
.Letc1_1100:
etc1_at_1100:
    str.n	r0, [sp, #0x18]
.global etc1_at_1102
.Letc1_1102:
etc1_at_1102:
    add.w	r9, r1, r0, lsl #1
.global etc1_at_1106
.Letc1_1106:
etc1_at_1106:
    lsls.n	r4, r2, #0x2
.global etc1_at_1108
.Letc1_1108:
etc1_at_1108:
    add.n	r0, sp, #0x7c
.global etc1_at_110a
.Letc1_110a:
etc1_at_110a:
    str.n	r4, [sp, #0x30]
.global etc1_at_110c
.Letc1_110c:
etc1_at_110c:
    ldrh.w	r3, [r9, #0xa8]
.global etc1_at_1110
.Letc1_1110:
etc1_at_1110:
    movs.n	r4, #0x0
.global etc1_at_1112
.Letc1_1112:
etc1_at_1112:
    str.n	r0, [sp, #0x24]
.global etc1_at_1114
.Letc1_1114:
etc1_at_1114:
    mov.n	r9, r5
.global etc1_at_1116
.Letc1_1116:
etc1_at_1116:
    str.n	r3, [sp, #0x38]
.global etc1_at_1118
.Letc1_1118:
etc1_at_1118:
    b.n	.Letc1_11da
.global etc1_at_111a
.Letc1_111a:
etc1_at_111a:
    ldr.n	r0, [sp, #0x1c]
.global etc1_at_111c
.Letc1_111c:
etc1_at_111c:
    movs.n	r7, #0x3
.global etc1_at_111e
.Letc1_111e:
etc1_at_111e:
    ldr.n	r3, [sp, #0x14]
.global etc1_at_1120
.Letc1_1120:
etc1_at_1120:
    rsb	r8, r4, r0
.global etc1_at_1124
.Letc1_1124:
etc1_at_1124:
    ldr.n	r2, [sp, #0x38]
.global etc1_at_1126
.Letc1_1126:
etc1_at_1126:
    cmp.w	r8, #0x4
.global etc1_at_112a
.Letc1_112a:
etc1_at_112a:
    it	hs
.global etc1_at_112c
.Letc1_112c:
etc1_at_112c:
    movhs.w	r8, #0x4
.global etc1_at_1130
.Letc1_1130:
etc1_at_1130:
    mul	r6, r7, r8
.global etc1_at_1134
.Letc1_1134:
etc1_at_1134:
    add.w	lr, r3, r8, lsl #1
.global etc1_at_1138
.Letc1_1138:
etc1_at_1138:
    movs.n	r7, #0x0
.global etc1_at_113a
.Letc1_113a:
etc1_at_113a:
    ldrh.w	r5, [lr, #0xb4]
.global etc1_at_113e
.Letc1_113e:
etc1_at_113e:
    ands.n	r5, r2
.global etc1_at_1140
.Letc1_1140:
etc1_at_1140:
    str.n	r5, [sp, #0x34]
.global etc1_at_1142
.Letc1_1142:
etc1_at_1142:
    str.n	r6, [sp, #0x44]
.global etc1_at_1144
.Letc1_1144:
etc1_at_1144:
    mov.n	r5, r10
.global etc1_at_1146
.Letc1_1146:
etc1_at_1146:
    ldr.n	r6, [sp, #0x28]
.global etc1_at_1148
.Letc1_1148:
etc1_at_1148:
    b.n	.Letc1_11b2
.global etc1_at_114a
.Letc1_114a:
etc1_at_114a:
    ldr.n	r1, [sp, #0x8]
.global etc1_at_114c
.Letc1_114c:
etc1_at_114c:
    cmp.n	r1, #0x3
.global etc1_at_114e
.Letc1_114e:
etc1_at_114e:
    beq.n	.Letc1_1158
.global etc1_at_1150
.Letc1_1150:
etc1_at_1150:
    mov.n	r2, r5
.global etc1_at_1152
.Letc1_1152:
etc1_at_1152:
    mov.n	r3, r6
.global etc1_at_1154
.Letc1_1154:
etc1_at_1154:
    movs.n	r1, #0x0
.global etc1_at_1156
.Letc1_1156:
etc1_at_1156:
    b.n	.Letc1_11a2
.global etc1_at_1158
.Letc1_1158:
etc1_at_1158:
    mov.n	r0, r6
.global etc1_at_115a
.Letc1_115a:
etc1_at_115a:
    mov.n	r1, r5
.global etc1_at_115c
.Letc1_115c:
etc1_at_115c:
    ldr.n	r2, [sp, #0x44]
.global etc1_at_115e
.Letc1_115e:
etc1_at_115e:
    blx	.Letc1_05b8
.global etc1_at_1162
.Letc1_1162:
etc1_at_1162:
    b.n	.Letc1_11aa
.global etc1_at_1164
.Letc1_1164:
etc1_at_1164:
    ldrb	lr, [r2, #-1]
.global etc1_at_1168
.Letc1_1168:
etc1_at_1168:
    adds.n	r1, #0x1
.global etc1_at_116a
.Letc1_116a:
etc1_at_116a:
    ldrb	r0, [r2, #-2]
.global etc1_at_116e
.Letc1_116e:
etc1_at_116e:
    orr.w	r0, r0, lr, lsl #8
.global etc1_at_1172
.Letc1_1172:
etc1_at_1172:
    lsr.w	lr, r0, #0xb
.global etc1_at_1176
.Letc1_1176:
etc1_at_1176:
    lsl.w	r12, lr, #0x3
.global etc1_at_117a
.Letc1_117a:
etc1_at_117a:
    orr.w	lr, r12, lr, lsr #2
.global etc1_at_117e
.Letc1_117e:
etc1_at_117e:
    strb	lr, [r3, #-3]
.global etc1_at_1182
.Letc1_1182:
etc1_at_1182:
    ubfx	lr, r0, #0x5, #0x6
.global etc1_at_1186
.Letc1_1186:
etc1_at_1186:
    and	r0, r0, #0x1f
.global etc1_at_118a
.Letc1_118a:
etc1_at_118a:
    lsl.w	r12, lr, #0x2
.global etc1_at_118e
.Letc1_118e:
etc1_at_118e:
    orr.w	lr, r12, lr, lsr #4
.global etc1_at_1192
.Letc1_1192:
etc1_at_1192:
    strb	lr, [r3, #-2]
.global etc1_at_1196
.Letc1_1196:
etc1_at_1196:
    lsl.w	lr, r0, #0x3
.global etc1_at_119a
.Letc1_119a:
etc1_at_119a:
    orr.w	r12, lr, r0, lsr #2
.global etc1_at_119e
.Letc1_119e:
etc1_at_119e:
    strb	r12, [r3, #-1]
.global etc1_at_11a2
.Letc1_11a2:
etc1_at_11a2:
    adds.n	r3, #0x3
.global etc1_at_11a4
.Letc1_11a4:
etc1_at_11a4:
    adds.n	r2, #0x2
.global etc1_at_11a6
.Letc1_11a6:
etc1_at_11a6:
    cmp.n	r1, r8
.global etc1_at_11a8
.Letc1_11a8:
etc1_at_11a8:
    blo.n	.Letc1_1164
.global etc1_at_11aa
.Letc1_11aa:
etc1_at_11aa:
    ldr.n	r2, [sp, #0xb0]
.global etc1_at_11ac
.Letc1_11ac:
etc1_at_11ac:
    adds.n	r7, #0x1
.global etc1_at_11ae
.Letc1_11ae:
etc1_at_11ae:
    adds.n	r6, #0xc
.global etc1_at_11b0
.Letc1_11b0:
etc1_at_11b0:
    adds.n	r5, r5, r2
.global etc1_at_11b2
.Letc1_11b2:
etc1_at_11b2:
    ldr.n	r3, [sp, #0x18]
.global etc1_at_11b4
.Letc1_11b4:
etc1_at_11b4:
    cmp.n	r7, r3
.global etc1_at_11b6
.Letc1_11b6:
etc1_at_11b6:
    blo.n	.Letc1_114a
.global etc1_at_11b8
.Letc1_11b8:
etc1_at_11b8:
    ldr.n	r0, [sp, #0x28]
.global etc1_at_11ba
.Letc1_11ba:
etc1_at_11ba:
    adds.n	r4, #0x4
.global etc1_at_11bc
.Letc1_11bc:
etc1_at_11bc:
    ldr.n	r1, [sp, #0x34]
.global etc1_at_11be
.Letc1_11be:
etc1_at_11be:
    ldr.n	r2, [sp, #0x24]
.global etc1_at_11c0
.Letc1_11c0:
etc1_at_11c0:
    bl	.Letc1_0db4
.global etc1_at_11c4
.Letc1_11c4:
etc1_at_11c4:
    ldr.n	r1, [sp, #0x24]
.global etc1_at_11c6
.Letc1_11c6:
etc1_at_11c6:
    ldr.n	r0, [sp, #0xc]
.global etc1_at_11c8
.Letc1_11c8:
etc1_at_11c8:
    movs.n	r2, #0x8
.global etc1_at_11ca
.Letc1_11ca:
etc1_at_11ca:
    blx	.Letc1_05b8
.global etc1_at_11ce
.Letc1_11ce:
etc1_at_11ce:
    ldr.n	r5, [sp, #0x30]
.global etc1_at_11d0
.Letc1_11d0:
etc1_at_11d0:
    ldr.n	r0, [sp, #0xc]
.global etc1_at_11d2
.Letc1_11d2:
etc1_at_11d2:
    add.n	r10, r5
.global etc1_at_11d4
.Letc1_11d4:
etc1_at_11d4:
    adds.w	r1, r0, #0x8
.global etc1_at_11d8
.Letc1_11d8:
etc1_at_11d8:
    str.n	r1, [sp, #0xc]
.global etc1_at_11da
.Letc1_11da:
etc1_at_11da:
    ldr.n	r2, [sp, #0x40]
.global etc1_at_11dc
.Letc1_11dc:
etc1_at_11dc:
    cmp.n	r4, r2
.global etc1_at_11de
.Letc1_11de:
etc1_at_11de:
    blo.n	.Letc1_111a
.global etc1_at_11e0
.Letc1_11e0:
etc1_at_11e0:
    mov.n	r5, r9
.global etc1_at_11e2
.Letc1_11e2:
etc1_at_11e2:
    ldr.n	r3, [sp, #0x4]
.global etc1_at_11e4
.Letc1_11e4:
etc1_at_11e4:
    ldr.n	r1, [sp, #0x2c]
.global etc1_at_11e6
.Letc1_11e6:
etc1_at_11e6:
    adds.n	r5, #0x4
.global etc1_at_11e8
.Letc1_11e8:
etc1_at_11e8:
    adds.n	r4, r3, r1
.global etc1_at_11ea
.Letc1_11ea:
etc1_at_11ea:
    str.n	r4, [sp, #0x4]
.global etc1_at_11ec
.Letc1_11ec:
etc1_at_11ec:
    ldr.n	r0, [sp, #0x3c]
.global etc1_at_11ee
.Letc1_11ee:
etc1_at_11ee:
    cmp.n	r5, r0
.global etc1_at_11f0
.Letc1_11f0:
etc1_at_11f0:
    blo.w	.Letc1_10ee
.global etc1_at_11f4
.Letc1_11f4:
etc1_at_11f4:
    mov.n	r4, r11
.global etc1_at_11f6
.Letc1_11f6:
etc1_at_11f6:
    movs.n	r0, #0x0
.global etc1_at_11f8
.Letc1_11f8:
etc1_at_11f8:
    ldr.w	r12, .Letc1_1218
.global etc1_at_11fc
.Letc1_11fc:
etc1_at_11fc:
    ldr.n	r2, [sp, #0x84]
.global etc1_at_11fe
.Letc1_11fe:
etc1_at_11fe:
    ldr.w	r1, [r4, r12]
.global etc1_at_1202
.Letc1_1202:
etc1_at_1202:
    ldr.n	r3, [r1]
.global etc1_at_1204
.Letc1_1204:
etc1_at_1204:
    cmp.n	r2, r3
.global etc1_at_1206
.Letc1_1206:
etc1_at_1206:
    beq.n	.Letc1_120c
.global etc1_at_1208
.Letc1_1208:
etc1_at_1208:
    blx	.Letc1_05d0
.global etc1_at_120c
.Letc1_120c:
etc1_at_120c:
    add.n	sp, #0x8c
.global etc1_at_120e
.Letc1_120e:
etc1_at_120e:
    pop.w	{r4, r5, r6, r7, r8, r9, r10, r11, pc}
.global etc1_at_1212
.Letc1_1212:
etc1_at_1212:
    nop.n
.global etc1_at_1214
.Letc1_1214:
etc1_at_1214:
    .word etc1_pltgot - ((etc1_code_origin + (.Letc1_1098 - .Letc1_start)) + 4)
.global etc1_at_1218
.Letc1_1218:
etc1_at_1218:
    .word etc1_guard_got - etc1_pltgot
.global etc1_at_121c
.Letc1_121c:
etc1_at_121c:
    .word etc1_delta_map - ((etc1_code_origin + (.Letc1_10de - .Letc1_start)) + 4)
.global etc1_at_1220
.Letc1_1220:
etc1_at_1220:
    .word etc1_delta_map - ((etc1_code_origin + (.Letc1_10e2 - .Letc1_start)) + 4)

.global etc1_code_end
etc1_code_end:
.size etc1_memcpy_plt, 12
.size etc1_memcmp_plt, 12
.size etc1_failure_plt, 12
.size etc1_finalize_plt, 12
.size etc1_finalizer, 16
.size etc1_decode_half, 212
.size etc1_decode_block, 300
.size etc1_average_half, 252
.size etc1_score_pixel, 208
.size etc1_score_half, 284
.size etc1_choose_colors, 496
.size etc1_score_orientation, 228
.size etc1_encode_block, 178
.size etc1_get_encoded_data_size, 20
.size etc1_pkm_format_header, 76
.size etc1_pkm_get_width, 10
.size etc1_pkm_get_height, 10
.size etc1_pkm_is_valid, 124
.size etc1_decode_image, 304
.size etc1_encode_image, 408
