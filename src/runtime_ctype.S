/* Independent reconstruction of supplied libc-2.11.2 Thumb accessors:
 * __ctype_b_loc 0x201f8, __ctype_toupper_loc 0x20230,
 * __ctype_tolower_loc 0x20268. TLS offsets resolve to 12, 16, 20;
 * TLS offset zero holds a locale object whose first word is its CTYPE category.
 * Empty caches derive a biased table pointer from that category. This file
 * does not initialize the locale object, category, thread pointer or caches.
 */
.syntax unified
.arch armv7-a
.thumb
.text

.macro accessor name, offset, member, bias
    .align 2
    .global \name
    .type \name, %function
    .thumb_func
\name:
    mrc p15, #0, r0, c13, c0, #3
    ldr r3, =\offset
    ldr r3, [r3]
    ldr r2, [r0, r3]
    cbnz r2, .Lcached\@
    ldr r1, =runtime_ctype_locale_offset
    ldr r1, [r1]
    ldr r2, [r0, r1]
    ldr r1, [r2]
    ldr r2, [r1, #\member]
    add.w r1, r2, #\bias
    str r1, [r0, r3]
.Lcached\@:
    ldr r3, =\offset
    ldr r3, [r3]
    adds r0, r0, r3
    bx lr
    .size \name, .-\name
.endm

accessor __ctype_b_loc, runtime_ctype_b_offset, 0x24, 0x100
accessor __ctype_toupper_loc, runtime_ctype_toupper_offset, 0x28, 0x200
accessor __ctype_tolower_loc, runtime_ctype_tolower_offset, 0x30, 0x200
.ltorg

.data
.align 2
.macro tls_offset name, value
    .global \name
    .type \name, %object
\name:
    .word \value
    .size \name, 4
.endm
tls_offset runtime_ctype_b_offset, 12
tls_offset runtime_ctype_toupper_offset, 16
tls_offset runtime_ctype_tolower_offset, 20
tls_offset runtime_ctype_locale_offset, 0

/* The complete default C tables are generated from byte ranges and flags.
 * These are source expressions, not embedded bytes from the supplied image.
 * Each table covers indices -128..255. The *_zero labels address index zero.
 * Case tables map negative signed bytes except EOF (-1) back to 128..254.
 */
.section .rodata
.align 2
.global runtime_ctype_C_b, runtime_ctype_C_b_zero
.type runtime_ctype_C_b, %object
.type runtime_ctype_C_b_zero, %object
runtime_ctype_C_b:
.set character, -128
.rept 384
    .if character == 0
runtime_ctype_C_b_zero:
    .endif
    .set flags, 0
    .if (character >= 0 && character < 32) || character == 127
        .set flags, flags | 0x0002 /* control */
    .endif
    .if (character >= 9 && character <= 13) || character == 32
        .set flags, flags | 0x2000 /* space */
    .endif
    .if character == 9 || character == 32
        .set flags, flags | 0x0001 /* blank */
    .endif
    .if character >= 32 && character <= 126
        .set flags, flags | 0x4000 /* printable */
    .endif
    .if character >= 33 && character <= 126
        .set flags, flags | 0x8000 /* graphic */
    .endif
    .if character >= 48 && character <= 57
        .set flags, flags | 0x1808 /* digit, hex digit, alphanumeric */
    .endif
    .if character >= 65 && character <= 90
        .set flags, flags | 0x0508 /* uppercase, alphabetic, alphanumeric */
    .endif
    .if character >= 97 && character <= 122
        .set flags, flags | 0x0608 /* lowercase, alphabetic, alphanumeric */
    .endif
    .if (character >= 65 && character <= 70) || (character >= 97 && character <= 102)
        .set flags, flags | 0x1000 /* hex letter */
    .endif
    .if (flags & 0x8000) && !(flags & 0x0008)
        .set flags, flags | 0x0004 /* punctuation */
    .endif
    .short flags
    .set character, character + 1
.endr
.size runtime_ctype_C_b, .-runtime_ctype_C_b
.size runtime_ctype_C_b_zero, 512

.macro case_table direction
    .align 2
    .global runtime_ctype_C_\direction, runtime_ctype_C_\direction\()_zero
    .type runtime_ctype_C_\direction, %object
    .type runtime_ctype_C_\direction\()_zero, %object
runtime_ctype_C_\direction:
    .set character, -128
    .rept 384
        .if character == 0
runtime_ctype_C_\direction\()_zero:
        .endif
        .set mapped, character
        .if character < -1
            .set mapped, character + 256
        .endif
        .ifc \direction,toupper
            .if character >= 97 && character <= 122
                .set mapped, character - 32
            .endif
        .else
            .if character >= 65 && character <= 90
                .set mapped, character + 32
            .endif
        .endif
        .word mapped
        .set character, character + 1
    .endr
    .size runtime_ctype_C_\direction, .-runtime_ctype_C_\direction
    .size runtime_ctype_C_\direction\()_zero, 1024
.endm
case_table toupper
case_table tolower
.section .note.GNU-stack,"",%progbits
