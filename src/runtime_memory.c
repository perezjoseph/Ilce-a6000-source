/* Independently reconstructed visible behavior of the supplied ARM libc.
 * libc-2.11.2.so: memcpy 0x5d7d0, memmove 0x5cce0, memset 0x5d020,
 * strlen 0x5b830, memcmp 0x5c9a4. Counts and pointers are ARM32 words.
 * Compile freestanding with builtin recognition disabled.
 */
typedef unsigned int memory_size;
typedef unsigned char memory_byte;

void *memcpy(void *destination, const void *source, memory_size count) {
    memory_byte *out = destination;
    const memory_byte *in = source;
    for (memory_size i = 0; i < count; ++i) out[i] = in[i];
    return destination;
}

void *memmove(void *destination, const void *source, memory_size count) {
    memory_byte *out = destination;
    const memory_byte *in = source;
    memory_size distance = (memory_size)destination - (memory_size)source;
    if ((memory_size)destination <= (memory_size)source || distance >= count) {
        for (memory_size i = 0; i < count; ++i) out[i] = in[i];
    } else {
        while (count != 0) {
            --count;
            out[count] = in[count];
        }
    }
    return destination;
}

void *memset(void *destination, int value, memory_size count) {
    memory_byte *out = destination;
    for (memory_size i = 0; i < count; ++i) out[i] = (memory_byte)value;
    return destination;
}

memory_size strlen(const char *text) {
    memory_size count = 0;
    while (text[count] != 0) ++count;
    return count;
}

int memcmp(const void *left, const void *right, memory_size count) {
    const memory_byte *a = left;
    const memory_byte *b = right;
    for (memory_size i = 0; i < count; ++i) {
        if (a[i] != b[i]) return (int)a[i] - (int)b[i];
    }
    return 0;
}
