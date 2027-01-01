/* Independent ETC1 block encoder derived from the supplied instruction stream. */

typedef unsigned int u32;
typedef unsigned char u8;

struct encoded_candidate {
    u32 high;
    u32 low;
    u32 error;
};

static const int modifiers[8][4] = {
    {2, 8, -2, -8}, {5, 17, -5, -17}, {9, 29, -9, -29},
    {13, 42, -13, -42}, {18, 60, -18, -60}, {24, 80, -24, -80},
    {33, 106, -33, -106}, {47, 183, -47, -183}
};

static __attribute__((noinline)) void average_half(const volatile u8 *input,
    u32 valid_mask, u8 average[3], u32 flip, u32 second)
{
    u32 red = 0, green = 0, blue = 0;
    u32 first_x = flip ? 0 : second * 2;
    u32 first_y = flip ? second * 2 : 0;
    u32 end_x = first_x + (flip ? 4 : 2);
    u32 end_y = first_y + (flip ? 2 : 4);
    u32 x, y;
    for (y = first_y; y < end_y; ++y) {
        for (x = first_x; x < end_x; ++x) {
            if (valid_mask & (1u << (y * 4 + x))) {
                u32 offset = (y * 4 + x) * 3;
                red += input[offset];
                green += input[offset + 1];
                blue += input[offset + 2];
            }
        }
    }
    /* The supplied routine divides by eight even for partial masks. */
    average[0] = (u8)((red + 4) >> 3);
    average[1] = (u8)((green + 4) >> 3);
    average[2] = (u8)((blue + 4) >> 3);
}

static u32 quantize(u32 value, u32 maximum)
{
    u32 product = value * maximum;
    return (product + 128 + (product >> 8)) >> 8;
}

static u8 expand_five(u32 value)
{
    return (u8)((value << 3) | (value >> 2));
}

static __attribute__((noinline)) void choose_colors(u8 colors[6],
    const u8 average[6], struct encoded_candidate *candidate)
{
    u32 first[3], second[3], channel;
    int delta[3];
    u32 differential = 1;
    for (channel = 0; channel < 3; ++channel) {
        first[channel] = quantize(average[channel], 31);
        second[channel] = quantize(average[channel + 3], 31);
        delta[channel] = (int)second[channel] - (int)first[channel];
        if (delta[channel] < -4 || delta[channel] > 3)
            differential = 0;
    }
    if (differential) {
        candidate->high |= 2 | (first[0] << 27) | ((u32)delta[0] & 7) << 24
            | (first[1] << 19) | ((u32)delta[1] & 7) << 16
            | (first[2] << 11) | ((u32)delta[2] & 7) << 8;
        for (channel = 0; channel < 3; ++channel) {
            colors[channel] = expand_five(first[channel]);
            colors[channel + 3] = expand_five(second[channel]);
        }
    } else {
        for (channel = 0; channel < 3; ++channel) {
            first[channel] = quantize(average[channel], 15);
            second[channel] = quantize(average[channel + 3], 15);
            colors[channel] = (u8)(first[channel] * 17);
            colors[channel + 3] = (u8)(second[channel] * 17);
        }
        candidate->high |= first[0] << 28 | second[0] << 24
            | first[1] << 20 | second[1] << 16
            | first[2] << 12 | second[2] << 8;
    }
}

static u32 clipped(int value)
{
    if (value < 0)
        return 0;
    if (value >= 255)
        return 255;
    return (u32)value;
}

static __attribute__((noinline)) u32 score_pixel(const u8 color[3],
    const volatile u8 *pixel, u32 *selectors, u32 bit, const int table[4])
{
    u32 red = pixel[0], green = pixel[1], blue = pixel[2];
    u32 best_error = ~0u, best_selector = 0, selector;
    for (selector = 0; selector < 4; ++selector) {
        int difference = (int)clipped((int)color[1] + table[selector]) - (int)green;
        u32 error = 6u * (u32)(difference * difference);
        if (error >= best_error)
            continue;
        difference = (int)clipped((int)color[0] + table[selector]) - (int)red;
        error += 3u * (u32)(difference * difference);
        if (error >= best_error)
            continue;
        difference = (int)clipped((int)color[2] + table[selector]) - (int)blue;
        error += (u32)(difference * difference);
        if (error < best_error) {
            best_error = error;
            best_selector = selector;
        }
    }
    *selectors |= ((best_selector & 1) | (best_selector >> 1) << 16) << bit;
    return best_error;
}

static __attribute__((noinline)) void score_half(const volatile u8 *input,
    u32 valid_mask, struct encoded_candidate *candidate, u32 flip,
    u32 second, const u8 color[3], const int table[4])
{
    u32 first_x = flip ? 0 : second * 2;
    u32 first_y = flip ? second * 2 : 0;
    u32 end_x = first_x + (flip ? 4 : 2);
    u32 end_y = first_y + (flip ? 2 : 4);
    u32 x, y;
    for (y = first_y; y < end_y; ++y) {
        for (x = first_x; x < end_x; ++x) {
            if (valid_mask & (1u << (y * 4 + x)))
                candidate->error += score_pixel(color, input + (y * 4 + x) * 3,
                    &candidate->low, x * 4 + y, table);
        }
    }
}

static __attribute__((noinline)) void score_orientation(const volatile u8 *input,
    u32 valid_mask, const u8 average[6], struct encoded_candidate *best, u32 flip)
{
    u8 colors[6];
    struct encoded_candidate candidate;
    u32 high, table;
    best->high = flip;
    best->low = 0;
    best->error = ~0u;
    choose_colors(colors, average, best);
    high = best->high;
    for (table = 0; table < 8; ++table) {
        candidate.high = high | table << 5;
        candidate.low = 0;
        candidate.error = 0;
        score_half(input, valid_mask, &candidate, flip, 0, colors, modifiers[table]);
        if (candidate.error < best->error)
            *best = candidate;
    }
    high = best->high;
    {
        u32 low = best->low, error = best->error;
        for (table = 0; table < 8; ++table) {
            candidate.high = high | table << 2;
            candidate.low = low;
            candidate.error = error;
            score_half(input, valid_mask, &candidate, flip, 1, colors + 3, modifiers[table]);
            if (table == 0 || candidate.error < best->error)
                *best = candidate;
        }
    }
}

void etc1_encode_block(const u8 *input, u32 valid_mask, u8 *encoded)
{
    const volatile u8 *pixels = input;
    volatile u8 *output = encoded;
    u8 average_vertical[6], average_horizontal[6];
    struct encoded_candidate vertical, horizontal;
    average_half(pixels, valid_mask, average_vertical, 0, 0);
    average_half(pixels, valid_mask, average_vertical + 3, 0, 1);
    average_half(pixels, valid_mask, average_horizontal, 1, 0);
    average_half(pixels, valid_mask, average_horizontal + 3, 1, 1);
    score_orientation(pixels, valid_mask, average_vertical, &vertical, 0);
    score_orientation(pixels, valid_mask, average_horizontal, &horizontal, 1);
    if (horizontal.error < vertical.error)
        vertical = horizontal;
    output[3] = (u8)vertical.high;
    output[2] = (u8)(vertical.high >> 8);
    output[0] = (u8)(vertical.high >> 24);
    output[1] = (u8)(vertical.high >> 16);
    output[4] = (u8)(vertical.low >> 24);
    output[5] = (u8)(vertical.low >> 16);
    output[6] = (u8)(vertical.low >> 8);
    output[7] = (u8)vertical.low;
}
