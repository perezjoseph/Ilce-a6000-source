"""Round-trip generated TPZL fixtures through the inspector's Rust decoder."""
import base64
from hashlib import shake_256
import importlib.util
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location('tpzl_encode', ROOT / 'tools/tpzl_encode.py')
ENCODER = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(ENCODER)


def pseudo_random(label, length):
    return shake_256(label.encode('ascii')).digest(length)


def page_tokens(encoded):
    """Inspect token choices independently of the Rust round-trip check."""
    if encoded[0] != 0xf0:
        return []
    tokens, cursor = [], 1
    while cursor < len(encoded):
        flags = encoded[cursor]
        cursor += 1
        for bit in range(8):
            if flags & (1 << bit):
                token, = struct.unpack_from('>H', encoded, cursor)
                cursor += 2
                if not token:
                    return tokens
                size = (token >> 12) + 3
                size = 32 if size == 17 else 64 if size == 18 else size
                tokens.append(('reference', token & 4095, size))
            else:
                tokens.append(('literal', encoded[cursor]))
                cursor += 1
    raise AssertionError('Compressed page has no terminator')


class TPZLEncoderTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temporary = tempfile.TemporaryDirectory(prefix='tpzl-verify-')
        cls.addClassCleanup(cls.temporary.cleanup)
        cls.directory = Path(cls.temporary.name)
        result = subprocess.run(
            ['cargo', 'test', '--locked', '--no-run', '--test', 'tpzl-encoder-check',
             '--message-format=json'], cwd=ROOT, capture_output=True, text=True)
        if result.returncode:
            raise RuntimeError(result.stdout + result.stderr)
        artifacts = (json.loads(line) for line in result.stdout.splitlines())
        cls.binary = next(Path(item['executable']) for item in artifacts
                          if item['reason'] == 'compiler-artifact' and item.get('executable')
                          and item['target']['name'] == 'tpzl-encoder-check')

    def verify(self, rows):
        payload = [{'Name': name, 'Kind': kind,
                    'Encoded': base64.b64encode(encoded).decode('ascii'),
                    'Decoded': base64.b64encode(decoded).decode('ascii')}
                   for name, kind, encoded, decoded in rows]
        result = subprocess.run([str(self.binary), '--verify-stdin'], input=json.dumps(payload),
                                capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_literal_and_compressed_page_boundaries(self):
        rows = []
        lengths = (0, 1, 2, 3, 4, 7, 8, 9, 15, 16, 17, 18, 31, 32, 33,
                   63, 64, 65, 255, 256, 257, 4094, 4095, 4096)
        for length in lengths:
            for pattern, data in (('zeros', bytes(length)),
                                  ('random', pseudo_random(str(length), length)),
                                  ('periodic', (b'ABACA' * ((length + 4) // 5))[:length])):
                for mode in ENCODER.PAGE_MODES:
                    encoded = ENCODER.encode_page(data, mode)
                    self.assertEqual(encoded, ENCODER.encode_page(data, mode))
                    rows.append((f'{pattern}-{length}-{mode}', 'page', encoded, data))
        self.verify(rows)

    def test_overlap_match_lengths_and_long_distance(self):
        rows = []
        for length in (*range(3, 17), 17, 18, 31, 32, 33, 63, 64, 65):
            raw = b'A' * (length + 1)
            encoded = ENCODER.encode_page(raw, 'compressed')
            references = [token for token in page_tokens(encoded) if token[0] == 'reference']
            self.assertTrue(references)
            self.assertEqual(references[0][1], 1)
            self.assertEqual(references[0][2], ENCODER._encodable_length(length))
            rows.append((f'overlap-{length}', 'page', encoded, raw))
        prefix = pseudo_random('long-distance', 4093)
        raw = prefix + prefix[:3]
        encoded = ENCODER.encode_page(raw, 'compressed')
        self.assertIn(('reference', 4093, 3), page_tokens(encoded))
        rows.append(('distance-4093', 'page', encoded, raw))
        self.verify(rows)

    def test_auto_selects_smaller_form_and_literal_ties(self):
        for raw in (b'', b'A', b'AB', b'ABCD', pseudo_random('incompressible', 4096), bytes(4096)):
            literal = ENCODER.encode_page(raw, 'literal')
            compressed = ENCODER.encode_page(raw, 'compressed')
            expected = compressed if len(compressed) < len(literal) else literal
            self.assertEqual(ENCODER.encode_page(raw), expected)
        self.assertEqual(ENCODER.encode_page(bytes(4096))[0], 0xf0)
        self.assertEqual(ENCODER.encode_page(pseudo_random('incompressible', 4096))[0], 0x0f)

    def test_extent_container_modes_and_padding(self):
        rows = []
        for label, raw in (('zeros', bytes(ENCODER.EXTENT_BYTES)),
                           ('random', pseudo_random('container', ENCODER.EXTENT_BYTES)),
                           ('mixed', (bytes(4096) + pseudo_random('page', 4096)) * 16)):
            for mode in ENCODER.PAGE_MODES:
                for final_padding in (False, True):
                    encoded = ENCODER.encode_tpzl(raw, mode, final_padding)
                    self.assertEqual(encoded, ENCODER.encode_tpzl(raw, mode, final_padding))
                    count = len(raw) // ENCODER.EXTENT_BYTES
                    magic, pages, table_offset, table_size, unknown0, unknown1 = struct.unpack_from('<4s5I', encoded)
                    self.assertEqual((magic, pages, table_offset, table_size, unknown0, unknown1),
                                     (b'TPZL', 16, 24, count * 8, 0, 0))
                    end = struct.unpack_from('<I', encoded, 24)[0]
                    self.assertEqual(end % 512, 0)
                    self.assertEqual(encoded[24 + 8 * count:end], bytes(end - 24 - 8 * count))
                    for index in range(count):
                        start, span = struct.unpack_from('<II', encoded, 24 + 8 * index)
                        self.assertEqual(start, end)
                        self.assertEqual(span % 512, 0)
                        end += span
                    self.assertTrue(0 <= end - len(encoded) <= 511)
                    if final_padding:
                        self.assertEqual(len(encoded), end)
                    rows.append((f'{label}-{mode}-{final_padding}', 'container', encoded, raw))
        self.verify(rows)

    def test_extent_table_alignment_boundary(self):
        rows = []
        for count, expected_start in ((61, 512), (62, 1024)):
            raw = bytes(ENCODER.EXTENT_BYTES * count)
            encoded = ENCODER.encode_tpzl(raw)
            self.assertEqual(struct.unpack_from('<I', encoded, 24)[0], expected_start)
            rows.append((f'table-{count}', 'container', encoded, raw))
        self.verify(rows)

    def test_invalid_lengths_and_modes(self):
        for size in (4097, 8192):
            with self.assertRaises(ValueError):
                ENCODER.encode_page(bytes(size))
        for size in (0, 1, 4096, 65535, 65537):
            with self.assertRaises(ValueError):
                ENCODER.encode_tpzl(bytes(size))
        with self.assertRaises(ValueError):
            ENCODER.encode_extent(bytes(65535))
        with self.assertRaises(ValueError):
            ENCODER.encode_page(b'abc', 'invalid')
        with self.assertRaises(ValueError):
            ENCODER.encode_tpzl(bytes(65536), 'invalid')

    def test_cli_source_only_generation(self):
        raw = pseudo_random('CLI source fixture', ENCODER.EXTENT_BYTES)
        input_path, output_path = self.directory / 'source.bin', self.directory / 'output.tpzl'
        input_path.write_bytes(raw)
        result = subprocess.run([sys.executable, str(ROOT / 'tools/tpzl_encode.py'),
                                 str(input_path), str(output_path)], capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        report = json.loads(result.stdout)
        self.assertFalse(report['stock_byte_exact_verified'])
        self.assertEqual(report['decoded_bytes'], len(raw))
        self.assertEqual(output_path.read_bytes(), ENCODER.encode_tpzl(raw))
        self.verify([('CLI', 'container', output_path.read_bytes(), raw)])

    def test_cli_refuses_existing_output_without_modification(self):
        input_path = self.directory / 'refusal-source.bin'
        output_path = self.directory / 'keep-existing.tpzl'
        input_path.write_bytes(bytes(ENCODER.EXTENT_BYTES))
        output_path.write_bytes(b'keep this existing output')
        result = subprocess.run([sys.executable, str(ROOT / 'tools/tpzl_encode.py'),
                                 str(input_path), str(output_path)], capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn('Output already exists', result.stderr)
        self.assertEqual(output_path.read_bytes(), b'keep this existing output')


if __name__ == '__main__':
    unittest.main()
