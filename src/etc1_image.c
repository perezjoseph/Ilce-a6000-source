/* Independent image adapters using the reconstructed ETC1 block routines. */

typedef unsigned int u32;
typedef unsigned char u8;

extern void etc1_decode_block(const u8 *, u8 *);
extern void etc1_encode_block(const u8 *, u32, u8 *);
extern void *memcpy(void *, const void *, u32);
extern volatile u32 __stack_chk_guard;
extern _Noreturn void __stack_chk_fail(void);

static const unsigned short height_masks[5] = {0, 0xf, 0xff, 0xfff, 0xffff};
static const unsigned short width_masks[5] = {0, 0x1111, 0x3333, 0x7777, 0xffff};

static u8 *advance(u8 *pointer, u32 count)
{
    return (u8 *)((u32)pointer + count);
}

static const u8 *advance_const(const u8 *pointer, u32 count)
{
    return (const u8 *)((u32)pointer + count);
}

static u32 edge(u32 size, u32 offset)
{
    u32 remaining = size - offset;
    return remaining < 4 ? remaining : 4;
}

static void check_guard(u32 saved)
{
    if (saved != __stack_chk_guard)
        __stack_chk_fail();
}

static __attribute__((used, noinline)) int etc1_decode_image_body(
    const u8 *encoded, u8 *output, u32 width, u32 height,
    const volatile u32 *arguments)
{
    u32 saved_guard = __stack_chk_guard;
    u8 scratch[48];
    u32 pixel_size = arguments[0];
    u32 rounded_width, rounded_height, by, bx, band_stride;
    u8 *band = output;
    if (pixel_size - 2 > 1) {
        check_guard(saved_guard);
        return -1;
    }
    rounded_width = (width + 3) & ~3u;
    rounded_height = (height + 3) & ~3u;
    pixel_size = arguments[0];
    band_stride = arguments[1] * 4;
    for (by = 0; by < rounded_height; by += 4) {
        u32 rows = edge(height, by);
        u8 *tile = band;
        for (bx = 0; bx < rounded_width; bx += 4) {
            u32 columns = edge(width, bx), row;
            u8 *destination = tile;
            const volatile u8 *source = scratch;
            etc1_decode_block(encoded, scratch);
            encoded = advance_const(encoded, 8);
            for (row = 0; row < rows; ++row) {
                if (arguments[0] == 3) {
                    memcpy(destination, (const void *)source, columns * 3);
                } else {
                    u32 column;
                    volatile u8 *pixel = destination;
                    for (column = 0; column < columns; ++column) {
                        u32 green = source[column * 3 + 1];
                        u32 red = source[column * 3];
                        u32 blue = source[column * 3 + 2];
                        u32 packed = (red >> 3) << 11 | (green >> 2) << 5 | blue >> 3;
                        pixel[column * 2] = (u8)packed;
                        pixel[column * 2 + 1] = (u8)(packed >> 8);
                    }
                }
                destination = advance(destination, arguments[1]);
                source += 12;
            }
            tile = advance(tile, pixel_size * 4);
        }
        band = advance(band, band_stride);
    }
    check_guard(saved_guard);
    return 0;
}

static __attribute__((used, noinline)) int etc1_encode_image_body(
    const u8 *input, u32 width, u32 height, u32 pixel_size,
    const volatile u32 *arguments)
{
    u8 *encoded = (u8 *)arguments[1];
    u32 saved_guard = __stack_chk_guard;
    u8 scratch[48], encoded_scratch[8];
    u32 rounded_width, rounded_height, by, bx, band_stride;
    const u8 *band = input;
    if (pixel_size - 2 > 1) {
        check_guard(saved_guard);
        return -1;
    }
    rounded_width = (width + 3) & ~3u;
    rounded_height = (height + 3) & ~3u;
    band_stride = arguments[0] * 4;
    for (by = 0; by < rounded_height; by += 4) {
        u32 rows = edge(height, by);
        u32 height_mask = height_masks[rows];
        const u8 *tile = band;
        for (bx = 0; bx < rounded_width; bx += 4) {
            u32 columns = edge(width, bx), row;
            u32 mask = height_mask & width_masks[columns];
            const u8 *source = tile;
            volatile u8 *destination = scratch;
            for (row = 0; row < rows; ++row) {
                if (pixel_size == 3) {
                    memcpy((void *)destination, source, columns * 3);
                } else {
                    u32 column;
                    const volatile u8 *pixel = source;
                    for (column = 0; column < columns; ++column) {
                        u32 high = pixel[column * 2 + 1];
                        u32 low = pixel[column * 2];
                        u32 packed = low | high << 8;
                        u32 red = packed >> 11;
                        u32 green = (packed >> 5) & 63;
                        u32 blue = packed & 31;
                        destination[column * 3] = (u8)((red << 3) | (red >> 2));
                        destination[column * 3 + 1] = (u8)((green << 2) | (green >> 4));
                        destination[column * 3 + 2] = (u8)((blue << 3) | (blue >> 2));
                    }
                }
                source = advance_const(source, arguments[0]);
                destination += 12;
            }
            etc1_encode_block(scratch, mask, encoded_scratch);
            memcpy(encoded, encoded_scratch, 8);
            encoded = advance(encoded, 8);
            tile = advance_const(tile, pixel_size * 4);
        }
        band = advance_const(band, band_stride);
    }
    check_guard(saved_guard);
    return 0;
}

/* Preserve access to the original caller's fifth/sixth ABI words. */
__asm__(
    ".syntax unified\n"
    ".arm\n"
    ".text\n"
    ".p2align 2\n"
    ".global etc1_decode_image\n"
    ".type etc1_decode_image,%function\n"
    "etc1_decode_image:\n"
    " push {r4,lr}\n"
    " sub sp,sp,#8\n"
    " add r4,sp,#16\n"
    " str r4,[sp]\n"
    " bl etc1_decode_image_body\n"
    " add sp,sp,#8\n"
    " pop {r4,pc}\n"
    ".size etc1_decode_image,.-etc1_decode_image\n"
    ".p2align 2\n"
    ".global etc1_encode_image\n"
    ".type etc1_encode_image,%function\n"
    "etc1_encode_image:\n"
    " push {r4,lr}\n"
    " sub sp,sp,#8\n"
    " add r4,sp,#16\n"
    " str r4,[sp]\n"
    " bl etc1_encode_image_body\n"
    " add sp,sp,#8\n"
    " pop {r4,pc}\n"
    ".size etc1_encode_image,.-etc1_encode_image\n"
);
