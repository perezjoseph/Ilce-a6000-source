/* Independent bounded-match behavior of supplied libc rawmemchr 0x5f5dd.
 * A matching byte and its containing aligned word must be readable. The
 * aligned load preserves the observed access width; mutation is excluded.
 */
typedef unsigned int raw_size;
typedef unsigned char raw_byte;
typedef unsigned int raw_word __attribute__((__may_alias__));

void *rawmemchr(const void *memory, int value) {
    const volatile raw_byte *cursor = memory;
    raw_byte wanted = (raw_byte)value;
    while ((raw_size)cursor & 3u) {
        if (*cursor == wanted) return (void *)cursor;
        ++cursor;
    }
    for (;;) {
        raw_word word = *(const volatile raw_word *)cursor;
        for (raw_size index = 0; index != 4; ++index) {
            if ((raw_byte)(word >> (index * 8)) == wanted)
                return (void *)(cursor + index);
        }
        cursor += 4;
    }
}
