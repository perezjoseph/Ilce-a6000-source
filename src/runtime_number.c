/* Independent reconstruction of glibc-2.11.2.so's public unsigned conversions.
 * Stock entry points: strtoul 0x27ec0, strtoull 0x27f40. Their grouping argument
 * is zero. Ctype and uppercase offsets below follow the supplied ARM locale
 * object, rather than assuming ASCII classifications in every locale.
 */
typedef unsigned int number_word;
typedef unsigned long long number_wide;
typedef struct {
    number_word categories[13];
    const unsigned short *ctype;
    const int *tolower;
    const int *toupper;
} number_locale;

extern const number_locale *runtime_number_get_locale(void);
extern int *runtime_number_errno_location(void);

typedef struct { number_word low, high; } number_pair;

static number_pair convert_unsigned(const char *text, char **end, int base,
                                    const number_locale *locale, int wide) {
    number_pair value = {0, 0};
    if (base < 0 || base == 1 || base > 36) {
        *runtime_number_errno_location() = 22;
        return value;
    }
    const unsigned char *cursor = (const unsigned char *)text;
    while (locale->ctype[*cursor] & 0x2000) ++cursor;
    int negative = 0;
    if (*cursor == '-' || *cursor == '+') {
        negative = *cursor == '-';
        ++cursor;
    }
    int hex_prefix = 0;
    if (*cursor == '0') {
        if ((base == 0 || base == 16) && locale->toupper[cursor[1]] == 'X') {
            cursor += 2;
            base = 16;
            hex_prefix = 1;
        } else if (base == 0) base = 8;
    } else if (base == 0) base = 10;

    const unsigned char *digits = cursor;
    int overflow = 0;
    while (*cursor != 0) {
        unsigned char byte = *cursor;
        number_word digit = (unsigned char)(byte - '0');
        if (digit > 9) {
            if (!(locale->ctype[byte] & 0x400)) break;
            digit = (unsigned char)(locale->toupper[byte] - 55);
        }
        if (digit >= (number_word)base) break;
        if (!overflow) {
            number_wide low = (number_wide)value.low * (number_word)base + digit;
            number_wide high = (number_wide)value.high * (number_word)base + (low >> 32);
            if (wide ? (high >> 32) != 0 : high != 0) {
                overflow = 1;
            } else {
                value.low = (number_word)low;
                value.high = (number_word)high;
            }
        }
        ++cursor;
    }
    if (cursor == digits) {
        if (end) *end = (char *)(hex_prefix ? cursor - 1 : (const unsigned char *)text);
        return value;
    }
    if (end) *end = (char *)cursor;
    if (overflow) {
        *runtime_number_errno_location() = 34;
        value.low = 0xffffffffu;
        value.high = wide ? 0xffffffffu : 0;
    } else if (negative) {
        value.low = 0u - value.low;
        value.high = 0u - value.high - (value.low != 0);
        if (!wide) value.high = 0;
    }
    return value;
}

unsigned long runtime_strtoul_l(const char *text, char **end, int base,
                               const number_locale *locale) {
    return convert_unsigned(text, end, base, locale, 0).low;
}

number_wide runtime_strtoull_l(const char *text, char **end, int base,
                              const number_locale *locale) {
    number_pair value = convert_unsigned(text, end, base, locale, 1);
    return (number_wide)value.low | ((number_wide)value.high << 32);
}

unsigned long strtoul(const char *text, char **end, int base) {
    return runtime_strtoul_l(text, end, base, runtime_number_get_locale());
}

number_wide strtoull(const char *text, char **end, int base) {
    return runtime_strtoull_l(text, end, base, runtime_number_get_locale());
}
