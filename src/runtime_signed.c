/* Independently reconstructed ungrouped signed conversions from the supplied
 * ARM libc-2.11.2.so. Public entries: strtol 0x27e80, strtoll 0x27f00;
 * locale wrappers: 0x282b4/0x28acc; atoi/atol/atoll: 0x25d18/20/28.
 * Their shared bodies accumulate an unsigned magnitude and check the signed
 * limit after digit scanning. Grouped __strto*_internal modes are not exported.
 */
typedef unsigned int signed_word;
typedef unsigned long long signed_magnitude;
typedef long long signed_result;
typedef struct {
    signed_word categories[13];
    const unsigned short *ctype;
    const int *tolower;
    const int *toupper;
} signed_locale;
typedef struct { signed_word low, high; } signed_pair;

extern const signed_locale *runtime_number_get_locale(void);
extern int *runtime_number_errno_location(void);

static signed_pair convert_signed(const char *text, char **end, int base,
                                  const signed_locale *locale, int wide) {
    signed_pair value = {0, 0};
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
        signed_word digit = (unsigned char)(byte - '0');
        if (digit > 9) {
            if (!(locale->ctype[byte] & 0x400)) break;
            digit = (unsigned char)(locale->toupper[byte] - 55);
        }
        if (digit >= (signed_word)base) break;
        if (!overflow) {
            signed_magnitude low = (signed_magnitude)value.low * (signed_word)base + digit;
            signed_magnitude high = (signed_magnitude)value.high * (signed_word)base + (low >> 32);
            if (wide ? (high >> 32) != 0 : high != 0) {
                overflow = 1;
            } else {
                value.low = (signed_word)low;
                value.high = (signed_word)high;
            }
        }
        ++cursor;
    }
    if (cursor == digits) {
        if (end) *end = (char *)(hex_prefix ? cursor - 1 : (const unsigned char *)text);
        return value;
    }
    if (end) *end = (char *)cursor;
    signed_word limit = negative ? 0x80000000u : 0x7fffffffu;
    int outside = wide ? (value.high > limit ||
                           (negative && value.high == limit && value.low != 0))
                       : value.low > limit;
    if (overflow || outside) {
        *runtime_number_errno_location() = 34;
        value.low = wide ? (negative ? 0 : 0xffffffffu) : limit;
        value.high = wide ? limit : 0;
    } else if (negative) {
        value.low = 0u - value.low;
        value.high = wide ? 0u - value.high - (value.low != 0) : 0;
    }
    return value;
}

long strtol_l(const char *text, char **end, int base, const signed_locale *locale) {
    return (long)convert_signed(text, end, base, locale, 0).low;
}

signed_result strtoll_l(const char *text, char **end, int base, const signed_locale *locale) {
    signed_pair value = convert_signed(text, end, base, locale, 1);
    return (signed_result)((signed_magnitude)value.low | ((signed_magnitude)value.high << 32));
}

long strtol(const char *text, char **end, int base) {
    return strtol_l(text, end, base, runtime_number_get_locale());
}

signed_result strtoll(const char *text, char **end, int base) {
    return strtoll_l(text, end, base, runtime_number_get_locale());
}

int atoi(const char *text) { return (int)strtol(text, (char **)0, 10); }
long atol(const char *text) { return strtol(text, (char **)0, 10); }
signed_result atoll(const char *text) { return strtoll(text, (char **)0, 10); }
