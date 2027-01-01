// First part of DFE reset, ending before the CP15 control-register read.
// A32 mode constants mask IRQ and FIQ while installing banked stack pointers.
.syntax unified
.arm
.text
.global dfe_reset
.type dfe_reset,%function
dfe_reset:
    .irp reg,r0,r1,r2,r3,r4,r5,r6,r7,r8,r9,r10,r11,r12
        mov \reg, #0
    .endr
    ldr r0, =0x01022000
    mov r1, #1
    str r1, [r0, #64]
    .macro stack mode, top
        mov r0, #\mode
        msr cpsr_c, r0
        ldr sp, =\top
    .endm
    stack 0xd2, 0x0100d400
    stack 0xd1, 0x0100d500
    stack 0xd7, 0x0100d300
    stack 0xdb, 0x0100d200
    stack 0xd3, 0x0100d100
    stack 0xdf, 0x0100da00
.global end_reset_probe
end_reset_probe:
    .ltorg
