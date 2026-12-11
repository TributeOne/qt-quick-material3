# SPDX-License-Identifier: BSD-3-Clause
"""Minimal PNG codec over zlib, for the pictures the comparison reads and writes.

Usage:
  from m3compare.png import Image, read_png, write_png
  image = read_png("reference.png")      # Image with 8-bit RGBA pixels
  image.pixel(3, 2)                      # (r, g, b, a)
  write_png("diff.png", image)

read_png reads 8-bit, non-interlaced PNG files of color type 2 (RGB) and 6 (RGBA) with all five
scanline filters; RGB pixels get alpha 255. Ancillary chunks are skipped, so a tRNS chunk of an
RGB file has no effect. Everything else (16-bit, palette, greyscale, interlaced, damaged files)
raises ValueError with the file's path. write_png writes 8-bit RGBA, unfiltered scanlines.
"""

import struct
import zlib
from dataclasses import dataclass

SIGNATURE = b"\x89PNG\r\n\x1a\n"
_CHANNELS = {2: 3, 6: 4}  # color type -> bytes per pixel at 8 bit


@dataclass
class Image:
    """8-bit RGBA pixels, row-major, four bytes per pixel, in one bytes or bytearray."""

    width: int
    height: int
    pixels: "bytes | bytearray"

    def __post_init__(self):
        if self.width < 0 or self.height < 0:
            raise ValueError(f"image size {self.width} x {self.height} is negative")
        if len(self.pixels) != self.width * self.height * 4:
            raise ValueError(
                f"image of {self.width} x {self.height} needs {self.width * self.height * 4} "
                f"bytes of RGBA, got {len(self.pixels)}")

    @classmethod
    def filled(cls, width, height, rgba):
        """A writable image of one color."""
        return cls(width, height, bytearray(bytes(rgba) * (width * height)))

    def pixel(self, x, y):
        """(r, g, b, a) at column x, row y."""
        offset = (y * self.width + x) * 4
        return tuple(self.pixels[offset:offset + 4])

    def put(self, x, y, rgba):
        """Sets one pixel; the image must hold a bytearray."""
        offset = (y * self.width + x) * 4
        self.pixels[offset:offset + 4] = bytes(rgba)

    def row(self, y):
        """The bytes of row y."""
        return bytes(self.pixels[y * self.width * 4:(y + 1) * self.width * 4])


def _chunks(data, path):
    """Yields (type, payload) of every chunk up to IEND, checking lengths and checksums."""
    offset = len(SIGNATURE)
    while True:
        if offset + 8 > len(data):
            raise ValueError(f"{path}: truncated PNG file (no IEND chunk)")
        length, kind = struct.unpack_from(">I4s", data, offset)
        end = offset + 8 + length
        if end + 4 > len(data):
            raise ValueError(f"{path}: truncated PNG file (chunk {kind!r} is cut off)")
        payload = data[offset + 8:end]
        if zlib.crc32(data[offset + 4:end]) & 0xFFFFFFFF != struct.unpack_from(">I", data, end)[0]:
            raise ValueError(f"{path}: wrong checksum in chunk {kind!r}")
        yield kind, payload
        if kind == b"IEND":
            return
        offset = end + 4


def _unfilter(raw, width, height, bpp, path):
    """Undoes the scanline filters; returns the height * width * bpp bytes of the picture."""
    stride = width * bpp
    if len(raw) < (stride + 1) * height:
        raise ValueError(
            f"{path}: too little pixel data ({len(raw)} bytes, expected {(stride + 1) * height})")
    out = bytearray()
    prev = bytes(stride)
    for y in range(height):
        start = y * (stride + 1)
        kind = raw[start]
        line = bytearray(raw[start + 1:start + 1 + stride])
        if kind == 0:
            pass
        elif kind == 1:  # Sub
            for i in range(bpp, stride):
                line[i] = (line[i] + line[i - bpp]) & 0xFF
        elif kind == 2:  # Up
            line = bytearray([(a + b) & 0xFF for a, b in zip(line, prev)])
        elif kind == 3:  # Average
            for i in range(min(bpp, stride)):
                line[i] = (line[i] + (prev[i] >> 1)) & 0xFF
            for i in range(bpp, stride):
                line[i] = (line[i] + ((line[i - bpp] + prev[i]) >> 1)) & 0xFF
        elif kind == 4:  # Paeth
            for i in range(min(bpp, stride)):
                line[i] = (line[i] + prev[i]) & 0xFF
            for i in range(bpp, stride):
                a, b, c = line[i - bpp], prev[i], prev[i - bpp]
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                if pa <= pb and pa <= pc:
                    predicted = a
                elif pb <= pc:
                    predicted = b
                else:
                    predicted = c
                line[i] = (line[i] + predicted) & 0xFF
        else:
            raise ValueError(f"{path}: unknown scanline filter {kind} in row {y}")
        out += line
        prev = line
    return out


def read_png(path):
    """Reads an 8-bit, non-interlaced RGB or RGBA PNG file into an Image (RGBA, bytearray).

    Raises ValueError, naming the path, for every other kind of PNG and for damaged files.
    """
    with open(path, "rb") as handle:
        data = handle.read()
    if data[:len(SIGNATURE)] != SIGNATURE:
        raise ValueError(f"{path}: no PNG signature")
    header = None
    packed = []
    for kind, payload in _chunks(data, path):
        if kind == b"IHDR":
            if len(payload) != 13:
                raise ValueError(f"{path}: IHDR chunk of {len(payload)} bytes")
            header = struct.unpack(">IIBBBBB", payload)
        elif header is None:
            raise ValueError(f"{path}: chunk {kind!r} before IHDR")
        elif kind == b"IDAT":
            packed.append(payload)
    if header is None:
        raise ValueError(f"{path}: no IHDR chunk")
    width, height, depth, color_type, compression, filtering, interlace = header
    if depth != 8:
        raise ValueError(f"{path}: bit depth {depth} is not supported, only 8")
    if color_type not in _CHANNELS:
        raise ValueError(
            f"{path}: color type {color_type} is not supported, only 2 (RGB) and 6 (RGBA)")
    if interlace != 0:
        raise ValueError(f"{path}: interlaced PNG files are not supported")
    if compression != 0 or filtering != 0:
        raise ValueError(
            f"{path}: unknown compression method {compression} or filter method {filtering}")
    if width == 0 or height == 0:
        raise ValueError(f"{path}: image size {width} x {height}")
    try:
        raw = zlib.decompress(b"".join(packed))
    except zlib.error as error:
        raise ValueError(f"{path}: pixel data does not decompress ({error})") from None
    bpp = _CHANNELS[color_type]
    pixels = _unfilter(raw, width, height, bpp, path)
    if bpp == 3:
        rgba = bytearray(b"\xff") * (width * height * 4)
        rgba[0::4] = pixels[0::3]
        rgba[1::4] = pixels[1::3]
        rgba[2::4] = pixels[2::3]
        pixels = rgba
    return Image(width, height, pixels)


def _chunk(kind, payload):
    return (struct.pack(">I", len(payload)) + kind + payload
            + struct.pack(">I", zlib.crc32(kind + payload) & 0xFFFFFFFF))


def write_png(path, image):
    """Writes the image as 8-bit RGBA PNG."""
    stride = image.width * 4
    pixels = bytes(image.pixels)
    raw = b"".join(b"\x00" + pixels[y * stride:(y + 1) * stride] for y in range(image.height))
    header = struct.pack(">IIBBBBB", image.width, image.height, 8, 6, 0, 0, 0)
    with open(path, "wb") as handle:
        handle.write(SIGNATURE + _chunk(b"IHDR", header) + _chunk(b"IDAT", zlib.compress(raw, 6))
                     + _chunk(b"IEND", b""))
