/* Independent ETC1 block decoder derived from the supplied instruction stream. */
typedef unsigned int u32;
typedef unsigned char u8;

static const int modifiers[8][4] = {
    {2, 8, -2, -8}, {5, 17, -5, -17}, {9, 29, -9, -29},
    {13, 42, -13, -42}, {18, 60, -18, -60}, {24, 80, -24, -80},
    {33, 106, -33, -106}, {47, 183, -47, -183}
};

static int signed_three(u32 value)
{
    return value < 4 ? (int)value : (int)value - 8;
}

static u32 expand_five(u32 value)
{
    return (value << 3) | (value >> 2);
}

static u8 clamp_channel(int value)
{
    if (value < 0)
        return 0;
    if (value >= 255)
        return 255;
    return (u8)value;
}

static void decode_half(volatile u8 *output, u32 red, u32 green, u32 blue,
                        u32 table, u32 selectors, u32 second, u32 flip)
{
    u32 index;
    for (index = 0; index < 8; ++index) {
        u32 x = flip ? index >> 1 : second * 2 + (index >> 2);
        u32 y = flip ? second * 2 + (index & 1) : index & 3;
        u32 bit = y + x * 4;
        u32 selector = ((selectors >> bit) & 1) | ((selectors >> (bit + 15)) & 2);
        int modifier = modifiers[table][selector];
        u32 destination = (x + y * 4) * 3;
        output[destination] = clamp_channel((int)red + modifier);
        output[destination + 1] = clamp_channel((int)green + modifier);
        output[destination + 2] = clamp_channel((int)blue + modifier);
    }
}

void etc1_decode_block(const u8 *encoded, u8 *output)
{
    const volatile u8 *input = encoded;
    u32 a = input[0];
    u32 b = input[1];
    u32 d = input[3];
    u32 f = input[5];
    u32 c = input[2];
    u32 e = input[4];
    u32 h = input[7];
    u32 g = input[6];
    u32 high = (a << 24) | (b << 16) | (c << 8) | d;
    u32 low = (e << 24) | (f << 16) | (g << 8) | h;
    u32 red, green, blue, red_second, green_second, blue_second;
    if (high & 2) {
        u32 red_five = high >> 27;
        u32 green_five = (high >> 19) & 31;
        u32 blue_five = (high >> 11) & 31;
        red = expand_five(red_five);
        green = expand_five(green_five);
        blue = expand_five(blue_five);
        red_second = expand_five((red_five + (u32)signed_three((high >> 24) & 7)) & 31);
        green_second = expand_five((green_five + (u32)signed_three((high >> 16) & 7)) & 31);
        blue_second = expand_five((blue_five + (u32)signed_three((high >> 8) & 7)) & 31);
    } else {
        red = (high >> 28) * 17;
        green = ((high >> 20) & 15) * 17;
        blue = ((high >> 12) & 15) * 17;
        red_second = ((high >> 24) & 15) * 17;
        green_second = ((high >> 16) & 15) * 17;
        blue_second = ((high >> 8) & 15) * 17;
    }
    decode_half(output, red, green, blue, (high >> 5) & 7, low, 0, high & 1);
    decode_half(output, red_second, green_second, blue_second, (high >> 2) & 7, low, 1, high & 1);
}
