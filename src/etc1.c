/* Independent ETC1 routines reconstructed from the supplied ARM interface.
 * These header operations do not require a native graphics provider.
 */
typedef unsigned int u32;
typedef unsigned char u8;

extern void *etc1_copy(void *, const void *, u32) __asm__("memcpy");
extern int etc1_compare(const void *, const void *, u32) __asm__("memcmp");

static const u8 pkm_signature[] = "PKM 10";

u32 etc1_get_encoded_data_size(u32 width, u32 height)
{
    u32 padded_width = (width + 3u) & ~3u;
    u32 padded_height = (height + 3u) & ~3u;
    return (padded_width * padded_height) >> 1;
}

void etc1_pkm_format_header(u8 *header, u32 width, u32 height)
{
    volatile u8 *output = header;
    u32 padded_width, padded_height;
    etc1_copy(header, pkm_signature, 6);
    padded_width = (width + 3u) & ~3u;
    padded_height = (height + 3u) & ~3u;
    output[6] = 0;
    output[7] = 0;
    output[9] = (u8)padded_width;
    output[11] = (u8)padded_height;
    output[8] = (u8)(padded_width >> 8);
    output[10] = (u8)(padded_height >> 8);
    output[12] = (u8)(width >> 8);
    output[13] = (u8)width;
    output[14] = (u8)(height >> 8);
    output[15] = (u8)height;
}

u32 etc1_pkm_get_width(const u8 *header)
{
    const volatile u8 *input = header;
    u32 low = input[13];
    u32 high = input[12];
    return low | (high << 8);
}

u32 etc1_pkm_get_height(const u8 *header)
{
    const volatile u8 *input = header;
    u32 low = input[15];
    u32 high = input[14];
    return low | (high << 8);
}

u32 etc1_pkm_is_valid(const u8 *header)
{
    const volatile u8 *input = header;
    u32 encoded_width_high, width_high, encoded_width_low, width_low;
    u32 format_low, encoded_height_high, encoded_height_low;
    u32 height_high, height_low, format_high;
    u32 encoded_width, width, encoded_height, height;
    if (etc1_compare(header, pkm_signature, 6) != 0)
        return 0;

    /* All ten bytes are read, in this order, before numeric rejection. */
    encoded_width_high = input[8];
    width_high = input[12];
    encoded_width_low = input[9];
    width_low = input[13];
    format_low = input[7];
    encoded_height_high = input[10];
    encoded_height_low = input[11];
    height_high = input[14];
    height_low = input[15];
    format_high = input[6];
    encoded_width = encoded_width_low | (encoded_width_high << 8);
    width = width_low | (width_high << 8);
    if ((format_low | (format_high << 8)) != 0 || encoded_width < width)
        return 0;
    encoded_height = encoded_height_low | (encoded_height_high << 8);
    height = height_low | (height_high << 8);
    if (encoded_height < height || encoded_width - width > 3)
        return 0;
    return encoded_height - height <= 3;
}
