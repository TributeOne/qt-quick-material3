# SPDX-License-Identifier: BSD-3-Clause
"""Pixel comparison of a candidate picture with its reference.

Text and icons never rasterize identically in two renderers, so their rectangles are masked:
compare_pixels compares the pixels outside the masks, compare_coverage compares each masked
part through coarse statistics (mean color and ink ratio).

Usage:
  from m3compare.pixels import compare_coverage, compare_pixels, device_rect
  masks = [device_rect(part.rect, dpr) for part in text_and_icon_parts]
  result = compare_pixels(reference, candidate, masks)        # PixelResult, with a diff Image
  part = compare_coverage("label", reference, candidate, masks[0])    # CoverageResult
  ok = result.passed and part.passed

All rectangles here are DeviceRect: whole device pixels, half open. device_rect makes one from a
rect in logical pixels. Which rect a part gets (the reference's, the candidate's, both) is the
caller's choice. Nothing here raises for pictures that do not fit each other; the results say so.
"""

import math
import re
from collections import Counter
from dataclasses import dataclass
from typing import NamedTuple, Optional

from .png import Image

DIFF_COLOR = (255, 0, 0, 255)  # different pixels in the diff image: opaque red
MASK_TINT = (0, 120, 255)  # masked pixels in the diff image: half grey background, half this blue
_NONZERO = re.compile(rb"[^\x00]+")
_EPSILON = 1e-6  # float noise of logical px * dpr; far below a device pixel


class DeviceRect(NamedTuple):
    """Device pixels x0 <= x < x1, y0 <= y < y1."""

    x0: int
    y0: int
    x1: int
    y1: int

    @property
    def area(self):
        return max(0, self.x1 - self.x0) * max(0, self.y1 - self.y0)

    def clipped(self, width, height):
        """The part inside a picture of width x height; area 0 when nothing is inside."""
        x0 = min(max(self.x0, 0), width)
        y0 = min(max(self.y0, 0), height)
        return DeviceRect(x0, y0, max(x0, min(self.x1, width)), max(y0, min(self.y1, height)))


def device_rect(rect, dpr):
    """(x, y, w, h) in logical pixels, scaled by dpr and expanded outward to whole device pixels."""
    x, y, w, h = rect
    return DeviceRect(math.floor(x * dpr + _EPSILON), math.floor(y * dpr + _EPSILON),
                      math.ceil((x + w) * dpr - _EPSILON), math.ceil((y + h) * dpr - _EPSILON))


@dataclass(frozen=True)
class PixelTolerances:
    channel: int = 8  # largest per-channel difference that still counts as the same color
    neighborhood: int = 1  # reach of the neighborhood in pixels: 1 is 3 x 3, 0 is the pixel alone
    max_ratio: float = 0.005  # largest passing share of different pixels among the counted ones


@dataclass(frozen=True)
class PixelResult:
    passed: bool
    counted: int = 0  # pixels outside the masks
    different: int = 0  # of those, the different ones (see compare_pixels)
    ratio: float = 0.0  # different / counted; 0 when nothing is counted
    max_delta: int = 0  # largest direct delta of a counted pixel
    mean_delta: float = 0.0  # mean direct delta of the counted pixels
    diff: Optional[Image] = None
    message: str = ""


def _delta(p, q):
    """Largest per-channel absolute difference of two RGBA pixels."""
    return max(abs(p[0] - q[0]), abs(p[1] - q[1]), abs(p[2] - q[2]), abs(p[3] - q[3]))


class _Dimmed(dict):
    """RGBA bytes -> the diff image's background for that pixel, computed once per color."""

    def __init__(self, tint=None):
        super().__init__()
        self.tint = tint

    def __missing__(self, pixel):
        grey = 128 + (299 * pixel[0] + 587 * pixel[1] + 114 * pixel[2]) // 1000 // 2
        if self.tint is None:
            value = bytes((grey, grey, grey, 255))
        else:
            value = bytes([(grey + tint) // 2 for tint in self.tint]) + b"\xff"
        self[pixel] = value
        return value


def _diff_image(ref, width, height, masks, different):
    plain = _Dimmed()
    out = bytearray(b"".join([plain[ref[o:o + 4]] for o in range(0, len(ref), 4)]))
    tinted = _Dimmed(MASK_TINT)
    for rect in masks:
        for y in range(rect.y0, rect.y1):
            start, end = (y * width + rect.x0) * 4, (y * width + rect.x1) * 4
            out[start:end] = b"".join([tinted[ref[o:o + 4]] for o in range(start, end, 4)])
    red = bytes(DIFF_COLOR)
    for index in different:
        out[index * 4:index * 4 + 4] = red
    return Image(width, height, out)


def compare_pixels(reference, candidate, masks=(), tolerances=None, diff=True):
    """Compares the pixels of two Images outside the masks (DeviceRects); returns a PixelResult.

    Pictures of different sizes give a failed result with a message and no diff image.

    The delta of two pixels is the largest absolute difference of their four channels (alpha
    included); two pixels match when their delta is at most `channel`. The neighborhood of a
    position is the square of (2 * neighborhood + 1) pixels a side around it, cut off at the
    picture's border; it includes the position itself and does not care about masks.

    A pixel outside the masks, with color r in the reference and c in the candidate at the same
    position, is different when r and c do not match, unless both of these hold:
      1. a pixel in the reference's neighborhood of the position matches c,
      2. a pixel in the candidate's neighborhood of the position matches r.
    So a difference is forgiven only when each picture has the other's color within reach, which
    is what an antialiased edge shifted by up to `neighborhood` pixels looks like. A color that
    exists in one picture only (an isolated changed pixel, a missing hairline, a recolored block)
    fails one of the two and counts with every pixel. Swapping the two pictures gives the same
    different pixels. With neighborhood 0 every pixel whose r and c do not match is different.

    The result counts the pixels outside the masks and the different ones among them; it passes
    when different / counted is at most `max_ratio`. max_delta and mean_delta are the largest and
    the mean of the direct deltas (r against c, no neighborhood) of the counted pixels.

    The diff Image (left out with diff=False) shows the reference dimmed to grey
    (128 + luminance / 2, opaque), masked pixels mixed half and half with MASK_TINT, and the
    different pixels in DIFF_COLOR.
    """
    tolerances = tolerances or PixelTolerances()
    width, height = reference.width, reference.height
    if (candidate.width, candidate.height) != (width, height):
        return PixelResult(False, message=(
            f"sizes differ: reference {width} x {height}, "
            f"candidate {candidate.width} x {candidate.height}"))
    channel, reach = tolerances.channel, tolerances.neighborhood

    masks = [mask.clipped(width, height) for mask in masks]
    masked = bytearray(width * height)
    for rect in masks:
        run = b"\x01" * (rect.x1 - rect.x0)
        for y in range(rect.y0, rect.y1):
            masked[y * width + rect.x0:y * width + rect.x1] = run
    counted = width * height - masked.count(1)

    ref, cand = bytes(reference.pixels), bytes(candidate.pixels)
    different = []  # pixel indices
    total = largest = 0
    if ref != cand:
        deltas = {}  # reference pixel + candidate pixel -> delta
        near = {}  # a row's piece of a neighborhood + pixel -> whether one of the piece matches

        def within_reach(buffer, pixel, x, y):
            lo, hi = max(0, x - reach), min(width, x + reach + 1)
            for row in range(max(0, y - reach), min(height, y + reach + 1)):
                key = buffer[(row * width + lo) * 4:(row * width + hi) * 4] + pixel
                hit = near.get(key)
                if hit is None:
                    hit = any(_delta(key[o:o + 4], pixel) <= channel
                              for o in range(0, len(key) - 4, 4))
                    near[key] = hit
                if hit:
                    return True
            return False

        # Fast path: the XOR of the two buffers is zero wherever they agree, and the runs of
        # non-zero bytes are found by the regex engine. Only those pixels are looked at here.
        xor = (int.from_bytes(ref, "big") ^ int.from_bytes(cand, "big")).to_bytes(len(ref), "big")
        done = 0  # first pixel index not yet looked at
        for run in _NONZERO.finditer(xor):
            first = max(run.start() >> 2, done)
            done = max(done, ((run.end() - 1) >> 2) + 1)
            for index in range(first, done):
                if masked[index]:
                    continue
                offset = index * 4
                r, c = ref[offset:offset + 4], cand[offset:offset + 4]
                delta = deltas.get(r + c)
                if delta is None:
                    delta = deltas[r + c] = _delta(r, c)
                total += delta
                if delta > largest:
                    largest = delta
                if delta <= channel:
                    continue
                if reach > 0:
                    y, x = divmod(index, width)
                    if within_reach(ref, c, x, y) and within_reach(cand, r, x, y):
                        continue
                different.append(index)

    ratio = len(different) / counted if counted else 0.0
    return PixelResult(
        passed=ratio <= tolerances.max_ratio,
        counted=counted,
        different=len(different),
        ratio=ratio,
        max_delta=largest,
        mean_delta=total / counted if counted else 0.0,
        diff=_diff_image(ref, width, height, masks, different) if diff else None)


@dataclass(frozen=True)
class CoverageTolerances:
    channel: int = 8  # a pixel is ink when its delta to the background is larger than this
    mean_color: float = 24  # largest passing difference of the mean colors, per channel
    ink_ratio: float = 0.08  # largest passing absolute difference of the ink ratios


@dataclass(frozen=True)
class Coverage:
    pixels: int  # pixels of the rect inside the picture
    mean_color: tuple  # mean (r, g, b) of those pixels, as stored (alpha is not applied)
    ink_ratio: float  # share of the pixels that are ink
    background: Optional[tuple]  # (r, g, b, a); None when the rect is outside the picture


@dataclass(frozen=True)
class CoverageResult:
    name: str
    passed: bool
    reference: Coverage
    candidate: Coverage
    mean_color_delta: float  # largest difference of the mean colors over r, g, b
    ink_ratio_delta: float
    message: str = ""


def coverage(image, rect, channel=8):
    """Coarse statistics of the pixels of `rect` (a DeviceRect, clipped to the image).

    The background is the most frequent color on the rect's border ring (its outermost pixels;
    of equally frequent colors the one met first, row by row). A pixel is ink when its delta to
    the background (largest absolute difference over the four channels) is larger than `channel`.
    """
    rect = rect.clipped(image.width, image.height)
    if rect.area == 0:
        return Coverage(0, (0.0, 0.0, 0.0), 0.0, None)
    colors = Counter()
    ring = Counter()
    for y in range(rect.y0, rect.y1):
        start = (y * image.width + rect.x0) * 4
        row = bytes(image.pixels[start:start + (rect.x1 - rect.x0) * 4])
        cells = [row[o:o + 4] for o in range(0, len(row), 4)]
        colors.update(cells)
        if y in (rect.y0, rect.y1 - 1):
            ring.update(cells)
        else:
            ring[cells[0]] += 1
            if len(cells) > 1:
                ring[cells[-1]] += 1
    background = ring.most_common(1)[0][0]
    ink = red = green = blue = 0
    for color, count in colors.items():
        red += color[0] * count
        green += color[1] * count
        blue += color[2] * count
        if _delta(color, background) > channel:
            ink += count
    return Coverage(rect.area, (red / rect.area, green / rect.area, blue / rect.area),
                    ink / rect.area, tuple(background))


def compare_coverage(name, reference, candidate, reference_rect, candidate_rect=None,
                     tolerances=None):
    """Compares one masked part of two Images through its coverage; returns a CoverageResult.

    The statistics are taken from `reference_rect` in the reference and from `candidate_rect` in
    the candidate (the same rect when left out), each with its own background. The part passes
    when the mean colors differ by at most `mean_color` in each of r, g, b and the ink ratios by
    at most `ink_ratio`. A rect outside its picture gives a failed result with a message.
    """
    tolerances = tolerances or CoverageTolerances()
    ours = coverage(reference, reference_rect, tolerances.channel)
    theirs = coverage(candidate, candidate_rect or reference_rect, tolerances.channel)
    if ours.pixels == 0 or theirs.pixels == 0:
        side = "reference" if ours.pixels == 0 else "candidate"
        return CoverageResult(name, False, ours, theirs, 0.0, 0.0,
                              f"the part's rect is outside the {side} picture")
    color_delta = max(abs(a - b) for a, b in zip(ours.mean_color, theirs.mean_color))
    ink_delta = abs(ours.ink_ratio - theirs.ink_ratio)
    problems = []
    if color_delta > tolerances.mean_color + 1e-9:
        problems.append(f"mean color off by {color_delta:.1f}, limit {tolerances.mean_color:g}")
    if ink_delta > tolerances.ink_ratio + 1e-9:
        problems.append(f"ink ratio off by {ink_delta:.3f}, limit {tolerances.ink_ratio:g}")
    return CoverageResult(name, not problems, ours, theirs, color_delta, ink_delta,
                          "; ".join(problems))
