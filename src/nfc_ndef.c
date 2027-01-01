/* Ordinary record codec reconstructed from the supplied libnfc_ndef.so.
 * Public Thumb entries: 0x4a9,0x4f1,0x70d,0x7dd; private helper:0x625.
 * Payload, type and ID data are opaque bytes. Partial writes and the original
 * length/argument checks are preserved; this is not a hardened replacement.
 */
typedef unsigned char byte;
typedef unsigned word;

typedef struct nfc_ndef_record {
    byte flags, tnf, type_length, reserved;
    const volatile byte *type;
    byte id_length, padding[3];
    const volatile byte *id;
    word payload_length;
    const volatile byte *payload;
} nfc_ndef_record;
_Static_assert(sizeof(nfc_ndef_record) == 24, "supplied ARM32 record layout");

enum { NDEF_INVALID = 0x2201, NDEF_CAPACITY = 0x2203, NDEF_FORMAT = 0x221c };

static const volatile byte *advance(const volatile byte *p, word count) {
    return (const volatile byte *)((word)p + count);
}

__attribute__((noinline))
word phFriNfc_NdefRecord_GetLength(const volatile nfc_ndef_record *record) {
    word tnf = record->tnf & 7u;
    word result = tnf && tnf != 5 && tnf != 6 ? record->type_length + 2u : 2u;
    byte flags = record->flags;
    result += flags & 0x10 ? 1u : 4u;
    if (tnf) result += record->payload_length;
    if (flags & 8) result += record->id_length + 1u;
    return result;
}

word phFriNfc_NdefRecord_Generate(const volatile nfc_ndef_record *record,
                                volatile byte *output, word capacity, volatile word *written) {
    if (!record || !output || !capacity || !written) return NDEF_INVALID;
    if (record->tnf == 7) return NDEF_FORMAT;
    word length = phFriNfc_NdefRecord_GetLength(record);
    if (length > capacity) return NDEF_CAPACITY;
    *written = length;
    byte tnf = record->tnf;
    byte flags = record->flags;
    output[0] = (tnf & 7u) | (flags & 0xf8u);
    tnf = record->tnf & 7u;
    if (!tnf) {
        output[1] = 0;
        output[2] = 0;
        output[3] = 0;
        return 0;
    }
    if (tnf == 7) return NDEF_INVALID;
    word copy_type = tnf != 5 && tnf != 6;
    output[1] = copy_type ? record->type_length : 0;
    volatile byte *cursor = output + 2;
    flags = record->flags;
    word payload_length = record->payload_length;
    if (flags & 0x10) {
        *cursor++ = (byte)payload_length;
    } else {
        cursor[0] = (byte)(payload_length >> 24);
        cursor[1] = ((const volatile byte *)&record->payload_length)[2];
        cursor[2] = ((const volatile byte *)&record->payload_length)[1];
        cursor[3] = (byte)record->payload_length;
        cursor += 4;
    }
    if (record->flags & 8) *cursor++ = record->id_length;
    const volatile byte *input = record->type;
    if (copy_type) {
        word index = 0;
        while ((byte)index < record->type_length) {
            cursor[index] = input[index];
            ++index;
        }
        cursor += index;
    }
    flags = record->flags;
    input = record->id;
    if (flags & 8) {
        word index = 0;
        while ((byte)index < record->id_length) {
            cursor[index] = input[index];
            ++index;
        }
        cursor += index;
    }
    input = record->payload;
    for (word index = 0; index < record->payload_length; ++index) cursor[index] = input[index];
    return 0;
}

/* The helper has seven pointer arguments; it has no packet-length argument.
 * Width outputs are distinct from the type/ID length values. */
__attribute__((noinline))
word nfc_ndef_extract(const volatile byte *input, volatile byte *type_length,
                      volatile byte *type_width, volatile byte *payload_width,
                      volatile word *payload_length, volatile byte *id_width,
                      volatile byte *id_length) {
    word tnf = input[0] & 7u;
    if (tnf == 7) return NDEF_FORMAT;
    if (!tnf) {
        *type_length = input[1];
        if (input[1]) return NDEF_FORMAT;
    } else {
        byte length = input[1];
        if ((tnf == 5 || tnf == 6) && length) return NDEF_FORMAT;
        *type_length = length;
    }
    *type_width = 1;
    word length;
    if (input[0] & 0x10) {
        *payload_width = 1;
        length = input[*type_width + 1u];
    } else {
        *payload_width = 4;
        byte b1 = input[3];
        byte b0 = input[2];
        byte b3 = input[5];
        length = ((word)b1 << 16) + ((word)b0 << 24) + b3;
        byte b2 = input[4];
        length += (word)b2 << 8;
    }
    *payload_length = length;
    if (!tnf && length) return NDEF_FORMAT;
    if (input[0] & 8) {
        *id_width = 1;
        word offset = *type_width + *payload_width + 1u;
        byte id = input[offset];
        *id_length = id;
        if (!tnf && id) return NDEF_FORMAT;
    } else {
        *id_width = 0;
        *id_length = 0;
    }
    return 0;
}

word phFriNfc_NdefRecord_Parse(volatile nfc_ndef_record *record, const volatile byte *input) {
    if (!record || !input) return NDEF_INVALID;
    byte type_length = 0, type_width = 0, payload_width = 0, id_width = 0, id_length = 0;
    word payload_length = 0;
    record->flags = input[0] & 0xf8u;
    record->tnf = input[0] & 7u;
    word result = nfc_ndef_extract(input, &type_length, &type_width, &payload_width,
                                   &payload_length, &id_width, &id_length);
    word offset = payload_width + id_width + 1u + type_width;
    const volatile byte *type = advance(input, offset);
    record->payload_length = payload_length;
    record->type_length = type_length;
    record->type = type;
    const volatile byte *id = advance(type, type_length);
    record->id_length = id_length;
    if (id_length) record->id = id;
    record->payload = advance(id, id_length);
    return result;
}

word phFriNfc_NdefRecord_GetRecords(const volatile byte *input, word length,
                                   const volatile byte *volatile *records,
                                   volatile byte *markers, volatile word *count) {
    if (!input || !length || !count) return NDEF_INVALID;
    word capacity = *count;
    if (capacity && !markers) return NDEF_INVALID;
    word counting = !records || !capacity;
    byte header = input[0];
    word tnf = header & 7u;
    if (!(header & 0x80) || tnf == 7 || tnf == 6 ||
        (tnf != 0 && tnf != 5 && !input[1])) {
        *count = 0;
        return NDEF_FORMAT;
    }
    byte type_length = 0, type_width = 0, payload_width = 0, id_width = 0, id_length = 0;
    word payload_length = 0, consumed = 0, index = 0;
    const volatile byte *cursor = input;
    word result = 0;
    while (consumed < length) {
        if (!cursor) break;
        header = cursor[0];
        if ((header & 0x60) == 0x60) { result = NDEF_FORMAT; break; }
        if (!counting) {
            if (index >= *count) break;
            if (!records) { result = NDEF_INVALID; break; }
            records[index] = cursor;
        }
        result = nfc_ndef_extract(cursor, &type_length, &type_width, &payload_width,
                                  &payload_length, &id_width, &id_length);
        if (result) break;
        if (!counting) markers[index] = cursor[0] & 0x20 ? 1 : 0;
        if (index) {
            header = cursor[0];
            if (((header & 0x28) == 0x28 && (header & 7) == 6) || (header & 0x80)) {
                result = NDEF_FORMAT;
                break;
            }
            if (!counting) {
                byte previous = markers[index - 1];
                if (previous == 1) {
                    if ((header & 7) != 6 || (!markers[index] && (type_length || id_length))) {
                        result = NDEF_FORMAT;
                        break;
                    }
                } else if (!previous && (header & 7) == 6) {
                    result = NDEF_FORMAT;
                    break;
                }
            }
        }
        word size = payload_length + 1u + payload_width + id_width + type_length + id_length + type_width;
        consumed += size;
        if (consumed == length) {
            if (!(cursor[0] & 0x40)) result = NDEF_FORMAT;
            else ++index;
            break;
        }
        if (consumed > length) { result = NDEF_FORMAT; break; }
        ++index;
        if (cursor[0] & 0x40) break;
        cursor = advance(cursor, size);
    }
    *count = index;
    return result;
}
