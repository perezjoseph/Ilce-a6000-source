/* One typed ARM encoding class. LLVM canonicalizes ADD-PC rotated zero.
 * Fields remain explicit: condition, destination/base register, imm8, rotation.
 * This class is ADD immediate without flag updates; no raw instruction words.
 */
.macro ndef_add_immediate condition, destination, base, immediate, rotation
    .if (\condition < 0) || (\condition > 14)
        .error "ADD condition must be 0..14"
    .endif
    .if (\destination < 0) || (\destination > 14)
        .error "ADD destination must be R0..R14"
    .endif
    .if (\base < 0) || (\base > 15)
        .error "ADD base must be R0..R15"
    .endif
    .if (\immediate < 0) || (\immediate > 255)
        .error "ADD immediate must fit imm8"
    .endif
    .if (\rotation < 0) || (\rotation > 30) || ((\rotation % 2) != 0)
        .error "ADD rotation must be an even value 0..30"
    .endif
    .long ((\condition << 28) | (1 << 25) | (4 << 21) | \
           (\base << 16) | (\destination << 12) | \
           ((\rotation / 2) << 8) | \immediate)
.endm
