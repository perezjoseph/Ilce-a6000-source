"""Deterministic TPZL generation from uncompressed, independently built bytes.

The page syntax and extent layout come from this repository's independently
recovered decoder and supplied format evidence. This is a valid encoding recipe,
not a reproduction of Sony's compressor or a byte-exact firmware result.

TPZL header words at offsets 16 and 20 are emitted as zero, as observed in all
four supplied TPZL headers; their meanings remain unresolved. The literal-page
reserved byte is also zero. The original match selection, padding policy and
compressor version have not been established.
"""
import argparse
from collections import defaultdict
from hashlib import sha256
import json
from pathlib import Path
import struct


PAGE_BYTES = 4096
PAGES_PER_EXTENT = 16
EXTENT_BYTES = PAGE_BYTES * PAGES_PER_EXTENT
SECTOR_BYTES = 512
PAGE_MODES = ('auto', 'literal', 'compressed')


def _length_code(length):
    if 3 <= length <= 16:
        return length - 3
    if length == 32:
        return 14
    if length == 64:
        return 15
    raise ValueError('TPZL matches must have length 3..16, 32 or 64')


def _encodable_length(length):
    if length >= 64:
        return 64
    if length >= 32:
        return 32
    return min(length, 16)


def _compressed_page(data):
    """Greedy longest encodable match, nearest distance for equal lengths."""
    positions = defaultdict(list)
    tokens = []
    cursor = 0
    while cursor < len(data):
        best_length, best_distance = 0, 0
        maximum = min(64, len(data) - cursor)
        if maximum >= 3:
            key = data[cursor:cursor + 3]
            for previous in reversed(positions[key]):
                distance = cursor - previous
                if distance > 4095:
                    break
                length = 3
                # Looking forward in the input supports overlapping references:
                # each comparison is the byte the decoder's earlier copy yields.
                while length < maximum and data[cursor + length] == data[previous + length]:
                    length += 1
                length = _encodable_length(length)
                if length > best_length:
                    best_length, best_distance = length, distance
                if best_length == _encodable_length(maximum):
                    break
        consumed = best_length or 1
        if best_length:
            value = (_length_code(best_length) << 12) | best_distance
            tokens.append((True, struct.pack('>H', value)))
        else:
            tokens.append((False, data[cursor:cursor + 1]))
        for index in range(cursor, cursor + consumed):
            if index + 3 <= len(data):
                positions[data[index:index + 3]].append(index)
        cursor += consumed

    # A zero reference is valid only as the terminator after the output is full.
    tokens.append((True, b'\0\0'))
    encoded = bytearray(b'\xf0')
    for offset in range(0, len(tokens), 8):
        group = tokens[offset:offset + 8]
        flags = sum(1 << bit for bit, (reference, _) in enumerate(group) if reference)
        encoded.append(flags)
        for _, payload in group:
            encoded.extend(payload)
    return bytes(encoded)


def encode_page(data, mode='auto'):
    """Encode one 0..4096-byte page; auto uses literal form for equal sizes."""
    data = bytes(data)
    if len(data) > PAGE_BYTES:
        raise ValueError('A TPZL page cannot exceed 4096 uncompressed bytes')
    if mode not in PAGE_MODES:
        raise ValueError('Unknown page mode: ' + str(mode))
    literal = b'\x0f\0' + struct.pack('<H', len(data)) + data
    if mode == 'literal':
        return literal
    compressed = _compressed_page(data)
    if mode == 'compressed' or len(compressed) < len(literal):
        return compressed
    return literal


def encode_extent(data, page_mode='auto'):
    """Encode exactly sixteen pages, without sector padding or a table entry."""
    data = bytes(data)
    if len(data) != EXTENT_BYTES:
        raise ValueError('A TPZL extent requires exactly 65536 uncompressed bytes')
    return b''.join(encode_page(data[index:index + PAGE_BYTES], page_mode)
                    for index in range(0, EXTENT_BYTES, PAGE_BYTES))


def _aligned(value):
    return (value + SECTOR_BYTES - 1) // SECTOR_BYTES * SECTOR_BYTES


def encode_tpzl(data, page_mode='auto', pad_final_extent=False):
    """Build a TPZL image from a nonempty whole number of 64 KiB extents.

    No uncompressed bytes are silently added or removed. Intermediate extents
    are zero-padded to 512-byte boundaries. The last table entry declares its
    aligned span; final unwritten sector padding is omitted unless requested.
    """
    data = bytes(data)
    if not data or len(data) % EXTENT_BYTES:
        raise ValueError('TPZL image input must be nonempty and a multiple of 65536 bytes')
    if page_mode not in PAGE_MODES:
        raise ValueError('Unknown page mode: ' + str(page_mode))
    count = len(data) // EXTENT_BYTES
    table_bytes = count * 8
    if table_bytes > 0xffffffff:
        raise ValueError('Extent table exceeds the 32-bit TPZL header')
    cursor = _aligned(24 + table_bytes)
    encoded = bytearray(cursor)
    struct.pack_into('<4s5I', encoded, 0, b'TPZL', PAGES_PER_EXTENT, 24,
                     table_bytes, 0, 0)
    for index in range(count):
        extent = encode_extent(data[index * EXTENT_BYTES:(index + 1) * EXTENT_BYTES], page_mode)
        stored_span = _aligned(len(extent))
        if cursor + stored_span > 0xffffffff:
            raise ValueError('Encoded extent offsets exceed 32 bits')
        struct.pack_into('<II', encoded, 24 + 8 * index, cursor, stored_span)
        encoded.extend(extent)
        if index != count - 1 or pad_final_extent:
            encoded.extend(bytes(stored_span - len(extent)))
        cursor += stored_span
    return bytes(encoded)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('input', type=Path, help='Uncompressed bytes built from reconstructed sources')
    parser.add_argument('output', type=Path, help='Generated TPZL image')
    parser.add_argument('--page-mode', choices=PAGE_MODES, default='auto')
    parser.add_argument('--pad-final-extent', action='store_true')
    args = parser.parse_args()
    if args.input.resolve() == args.output.resolve():
        parser.error('Input and output must be different files')
    raw = args.input.read_bytes()
    try:
        encoded = encode_tpzl(raw, args.page_mode, args.pad_final_extent)
    except ValueError as error:
        parser.error(str(error))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    try:
        output = args.output.open('xb')
    except FileExistsError:
        parser.exit(1, f'Output already exists; choose a fresh path: {args.output}\n')
    try:
        with output:
            output.write(encoded)
    except BaseException:
        args.output.unlink(missing_ok=True)
        raise
    print(json.dumps({
        'decoded_bytes': len(raw), 'encoded_bytes': len(encoded),
        'extents': len(raw) // EXTENT_BYTES, 'page_mode': args.page_mode,
        'decoded_sha256': sha256(raw).hexdigest(), 'encoded_sha256': sha256(encoded).hexdigest(),
        'final_extent_padding_written': args.pad_final_extent,
        'stock_byte_exact_verified': False,
        'unresolved': ['header words at offsets 16 and 20',
                       'original match selection and compressor version',
                       'original literal reserved byte and padding policy'],
    }, sort_keys=True))


if __name__ == '__main__':
    main()
