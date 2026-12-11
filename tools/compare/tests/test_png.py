# SPDX-License-Identifier: BSD-3-Clause
"""Tests of the minimal PNG codec."""

import os
import struct
import tempfile
import unittest
import zlib

from m3compare.png import Image, read_png, write_png

SIGNATURE = b"\x89PNG\r\n\x1a\n"


def chunk(kind, data):
    return (struct.pack(">I", len(data)) + kind + data
            + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF))


def png_bytes(width, height, raw, color_type=6, depth=8, interlace=0, extra=b"", split=None):
    """A PNG file around `raw`, the already filtered scanlines."""
    header = struct.pack(">IIBBBBB", width, height, depth, color_type, 0, 0, interlace)
    packed = zlib.compress(raw)
    if split is None:
        data = chunk(b"IDAT", packed)
    else:
        data = chunk(b"IDAT", packed[:split]) + chunk(b"IDAT", packed[split:])
    return SIGNATURE + chunk(b"IHDR", header) + extra + data + chunk(b"IEND", b"")


def paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    return b if pb <= pc else c


def filter_rows(rows, bpp, kinds):
    """Applies PNG filter kinds[y] to each row; the encoder side, written out for the tests."""
    out = bytearray()
    prev = bytes(len(rows[0]))
    for row, kind in zip(rows, kinds):
        out.append(kind)
        for i, value in enumerate(row):
            a = row[i - bpp] if i >= bpp else 0
            b = prev[i]
            c = prev[i - bpp] if i >= bpp else 0
            if kind == 0:
                predicted = 0
            elif kind == 1:
                predicted = a
            elif kind == 2:
                predicted = b
            elif kind == 3:
                predicted = (a + b) // 2
            else:
                predicted = paeth(a, b, c)
            out.append((value - predicted) & 0xFF)
        prev = row
    return bytes(out)


def sample_rows(width, height, bpp):
    """Rows with values that make every filter's prediction matter (wraps included)."""
    return [bytes((x * 37 + y * 101 + (x * y) * 13 + 200) & 0xFF for x in range(width * bpp))
            for y in range(height)]


class PngTest(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.addCleanup(self.dir.cleanup)

    def path(self, name="image.png"):
        return os.path.join(self.dir.name, name)

    def write(self, data, name="image.png"):
        with open(self.path(name), "wb") as handle:
            handle.write(data)
        return self.path(name)

    def test_image_checks_its_buffer_length(self):
        with self.assertRaises(ValueError):
            Image(2, 2, bytes(15))

    def test_image_helpers(self):
        image = Image.filled(3, 2, (1, 2, 3, 4))
        self.assertEqual((image.width, image.height), (3, 2))
        self.assertEqual(image.pixel(2, 1), (1, 2, 3, 4))
        image.put(2, 1, (9, 8, 7, 6))
        self.assertEqual(image.pixel(2, 1), (9, 8, 7, 6))
        self.assertEqual(image.pixel(1, 1), (1, 2, 3, 4))
        self.assertEqual(image.row(1), bytes((1, 2, 3, 4) * 2 + (9, 8, 7, 6)))

    def test_round_trip(self):
        rows = sample_rows(7, 5, 4)
        image = Image(7, 5, b"".join(rows))
        write_png(self.path(), image)
        loaded = read_png(self.path())
        self.assertEqual((loaded.width, loaded.height), (7, 5))
        self.assertEqual(bytes(loaded.pixels), bytes(image.pixels))

    def test_written_file_is_8_bit_rgba(self):
        write_png(self.path(), Image.filled(2, 3, (10, 20, 30, 40)))
        with open(self.path(), "rb") as handle:
            data = handle.read()
        self.assertEqual(data[:8], SIGNATURE)
        self.assertEqual(data[12:16], b"IHDR")
        self.assertEqual(struct.unpack(">IIBBBBB", data[16:29]), (2, 3, 8, 6, 0, 0, 0))

    def test_decodes_each_filter_type(self):
        rows = sample_rows(6, 4, 4)
        for kind in range(5):
            with self.subTest(filter=kind):
                # row 0 unfiltered would hide the "no row above" case, so use the kind throughout
                raw = filter_rows(rows, 4, [kind] * 4)
                loaded = read_png(self.write(png_bytes(6, 4, raw)))
                self.assertEqual(bytes(loaded.pixels), b"".join(rows))

    def test_decodes_mixed_filters_and_split_idat(self):
        rows = sample_rows(5, 5, 4)
        raw = filter_rows(rows, 4, [4, 3, 2, 1, 0])
        loaded = read_png(self.write(png_bytes(5, 5, raw, split=7)))
        self.assertEqual(bytes(loaded.pixels), b"".join(rows))

    def test_rgb_input_gets_alpha_255(self):
        rows = sample_rows(4, 3, 3)
        for kind in range(5):
            with self.subTest(filter=kind):
                raw = filter_rows(rows, 3, [kind] * 3)
                loaded = read_png(self.write(png_bytes(4, 3, raw, color_type=2)))
                expected = bytearray()
                for row in rows:
                    for x in range(4):
                        expected += row[x * 3:x * 3 + 3] + b"\xff"
                self.assertEqual(bytes(loaded.pixels), bytes(expected))

    def test_ignores_ancillary_chunks(self):
        raw = filter_rows(sample_rows(2, 2, 4), 4, [0, 0])
        data = png_bytes(2, 2, raw, extra=chunk(b"tEXt", b"Software\x00test"))
        self.assertEqual(read_png(self.write(data)).width, 2)

    def assert_rejected(self, data, word):
        path = self.write(data)
        with self.assertRaises(ValueError) as caught:
            read_png(path)
        self.assertIn(word, str(caught.exception))
        self.assertIn(path, str(caught.exception))

    def test_rejects_16_bit(self):
        self.assert_rejected(png_bytes(1, 1, bytes(9), depth=16), "bit depth")

    def test_rejects_palette(self):
        self.assert_rejected(png_bytes(1, 1, bytes(2), color_type=3), "color type")

    def test_rejects_grey(self):
        self.assert_rejected(png_bytes(1, 1, bytes(2), color_type=0), "color type")

    def test_rejects_interlaced(self):
        self.assert_rejected(png_bytes(1, 1, bytes(5), interlace=1), "interlace")

    def test_rejects_a_file_that_is_no_png(self):
        self.assert_rejected(b"GIF89a" + bytes(40), "signature")

    def test_rejects_a_truncated_file(self):
        data = png_bytes(4, 4, filter_rows(sample_rows(4, 4, 4), 4, [0] * 4))
        self.assert_rejected(data[:len(data) - 20], "truncated")

    def test_rejects_a_bad_checksum(self):
        data = bytearray(png_bytes(1, 1, bytes(5)))
        data[20] ^= 0xFF  # inside IHDR
        self.assert_rejected(bytes(data), "checksum")

    def test_rejects_too_little_pixel_data(self):
        self.assert_rejected(png_bytes(2, 2, bytes(9)), "pixel data")

    def test_rejects_an_unknown_filter(self):
        self.assert_rejected(png_bytes(1, 1, b"\x05" + bytes(4)), "filter")


if __name__ == "__main__":
    unittest.main()
