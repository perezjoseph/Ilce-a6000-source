/* Independently reconstructed visible behavior of the supplied ARM libc.
 * libc-2.11.2.so Thumb entry addresses, excluding the ISA bit:
 * strchr 0x5b4d0, strcmp 0x5b584, strcpy 0x5b5b0, strnlen 0x5b890,
 * strncmp 0x5ba98, strncpy 0x5bb80, strrchr 0x5bcd8, memchr 0x5c73c.
 * ARM32 pointers and counts; compile freestanding with builtins disabled.
 * Inputs must provide valid storage and, for unbounded routines, a NUL.
 * Copy source and destination ranges must not overlap.
 */
typedef unsigned int strings_size;
typedef unsigned char strings_byte;

int strcmp(const char *left, const char *right) {
    const strings_byte *a = (const strings_byte *)left;
    const strings_byte *b = (const strings_byte *)right;
    while (*a != 0 && *a == *b) {
        ++a;
        ++b;
    }
    return (int)*a - (int)*b;
}

int strncmp(const char *left, const char *right, strings_size count) {
    const strings_byte *a = (const strings_byte *)left;
    const strings_byte *b = (const strings_byte *)right;
    for (strings_size i = 0; i < count; ++i) {
        strings_byte first = a[i];
        strings_byte second = b[i];
        if (first != second || first == 0) return (int)first - (int)second;
    }
    return 0;
}

strings_size strnlen(const char *text, strings_size maximum) {
    strings_size length = 0;
    while (length < maximum && text[length] != 0) ++length;
    return length;
}

char *strchr(const char *text, int value) {
    strings_byte wanted = (strings_byte)value;
    for (;;) {
        strings_byte current = (strings_byte)*text;
        if (current == wanted) return (char *)text;
        if (current == 0) return (char *)0;
        ++text;
    }
}

char *strrchr(const char *text, int value) {
    strings_byte wanted = (strings_byte)value;
    char *last = (char *)0;
    for (;;) {
        strings_byte current = (strings_byte)*text;
        if (current == wanted) last = (char *)text;
        if (current == 0) return last;
        ++text;
    }
}

char *strcpy(char *destination, const char *source) {
    strings_size i = 0;
    strings_byte current;
    do {
        current = (strings_byte)source[i];
        destination[i] = (char)current;
        ++i;
    } while (current != 0);
    return destination;
}

char *strncpy(char *destination, const char *source, strings_size count) {
    strings_size i = 0;
    while (i < count && source[i] != 0) {
        destination[i] = source[i];
        ++i;
    }
    while (i < count) {
        destination[i] = 0;
        ++i;
    }
    return destination;
}

void *memchr(const void *memory, int value, strings_size count) {
    const strings_byte *bytes = memory;
    strings_byte wanted = (strings_byte)value;
    for (strings_size i = 0; i < count; ++i) {
        if (bytes[i] == wanted) return (void *)(bytes + i);
    }
    return (void *)0;
}
