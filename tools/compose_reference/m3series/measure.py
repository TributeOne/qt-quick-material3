# SPDX-License-Identifier: BSD-3-Clause
"""Measures where a part is in a picture, from the pixels close to its marker color.

The result is the part's box: the centre of its outline, its width and its height.

Usage:
  from m3series.measure import measure_part, measure_series
  box = measure_part(picture, (255, 0, 255), dpr=3)     # Box in logical pixels, or None
  track = measure_series(load_series("out/switch/on.expressive"))    # series.Track
  track.faint                                                        # {"thumb": (23, 24)}

Closeness. The closeness of a pixel to a marker color is

  1 - (largest absolute difference over red, green and blue) / 255

so 1 for the marker color itself and 0 for a color that is opposite to it in at least one
channel. Alpha is not looked at: the pictures are opaque. An antialiased edge pixel is a mix
c * marker + (1 - c) * background with the coverage c, and every channel's difference to the
marker shrinks by the same factor, so its closeness is

  closeness(background) + c * (1 - closeness(background))

which is c itself over a background of closeness 0. For a pure marker color (every channel 0
or 255) that is white, black and every other pure color, so one part on another is measured
as well as a part on white. Over another background the measuring takes the background's own
closeness out again, see step 3. A part that fades counts by its opacity the same way.

Measuring a part in a picture:
  1. The body is every pixel whose closeness is at least one half. A picture without such a
     pixel does not have the part: the result is None, which is no error.
  2. The region is the bounding box of the body, grown by REACH device pixels on each side
     and cut off at the picture's border. Nothing outside it counts.
  3. The floor is the lowest closeness of a pixel of the region that is not of the body: the
     background's closeness, since an antialiased edge is one pixel wide and the region
     reaches further. The coverage of a pixel is (closeness - floor) / (1 - floor), at least 0.
     This is exact over one background color. Over several (a part half on another part, half
     beside it) the lowest counts, and the pixels of the others keep a small coverage: use
     backgrounds of closeness 0 around a part where that matters.
  4. The box is the body's bounding box, with each side then placed inside its pixel by the
     coverage, relative to the part's highest coverage: a side moves outward by the highest
     coverage of the row or column just outside the box and inward by what the box's
     outermost row or column lacks to full coverage. For a straight edge that is where the
     edge is; without it a position or size would change in steps of a whole device pixel
     while the part moves or grows smoothly. A part thinner than a device pixel cannot be
     told from one that fades, and comes out about one device pixel thick.
  5. Width and height are those of the box, and the centre is the centre of the box, not the
     centroid of the area. So a part that another part covers in places (a track with a thumb
     on it) keeps its centre as long as its outline is visible: each of its four sides needs
     one pixel that shows.

Where 8 bits no longer give a size. A channel of a picture has 255 steps, so of a part that
fades over a tint an antialiased edge is in the picture only while its share of the part's
difference to the ground is at least half a step. Where that whole difference is not more than
one step (FAINT), a pixel shows the part whole or not at all: an edge is as strong as the
middle or gone, and the size goes by up to a device pixel at either end while the part does
not change. The Box says so (`faint`). The difference is that of the part's highest closeness
to the ground's, so it is in the channel the closeness is of. The ground is here the closest
color of the region that touches no pixel of the body, since a pixel that touches it can be an
antialiased edge: not the floor, which beside a narrow tint is the color of the page.
measure_series lists the pictures in Track.faint. The sizes are measured all the same; the
comparison decides what it does with them (compare.py, "Faint").

Everything is returned in logical pixels (device pixels / dpr), relative to the picture's top
left corner. measure_series rounds to 0.01, the precision of a track file, so that a series
and the track file written from it compare the same.
"""

from typing import NamedTuple

from .series import PRECISION, QUANTITIES, Track

BODY = 0.5  # least closeness of a pixel of the body
REACH = 2  # device pixels around the body's bounding box that are looked at
FAINT = 1  # steps of 255 to the ground up to which 8 bits do not give a part's size


class Box(NamedTuple):
    """A part in a picture: its centre, width and height in logical pixels, and whether
    nothing of it is more than FAINT steps of a channel from the ground."""

    x: float
    y: float
    width: float
    height: float
    faint: bool = False


def closeness(pixel, marker):
    """How close a pixel (r, g, b[, a]) is to the marker color (r, g, b): 0 to 1."""
    return 1 - max(abs(pixel[0] - marker[0]), abs(pixel[1] - marker[1]),
                   abs(pixel[2] - marker[2])) / 255


def _body_mask(pixels, marker):
    """One byte per pixel: 1 where the closeness is at least BODY, else 0."""
    reach = int(255 * (1 - BODY))  # largest difference of a channel that is still that close
    mask = None
    for channel in range(3):
        near = bytes(1 if abs(value - marker[channel]) <= reach else 0 for value in range(256))
        plane = int.from_bytes(pixels[channel::4].translate(near), "big")
        mask = plane if mask is None else mask & plane
    return mask.to_bytes(len(pixels) // 4, "big")


def _side(profile, origin, first, last):
    """(low, high) of the body's columns first..last, placed by the profile's coverages.

    `profile` holds the highest relative coverage of each column from `origin` on; the same
    serves for rows.
    """

    def cover(index):
        return profile[index - origin] if 0 <= index - origin < len(profile) else 0.0

    return (first + (1 - cover(first)) - cover(first - 1),
            last + 1 - (1 - cover(last)) + cover(last + 1))


def _is_faint(rows):
    """Whether the highest closeness of the region's `rows` is not more than FAINT steps above
    that of the ground: of the closest pixel that neither is of the body nor touches it."""
    peak = max(max(line) for line in rows)
    if peak - BODY > FAINT / 255:
        return False  # the ground is below BODY

    def touches(row, column):
        return any(value >= BODY for line in rows[max(0, row - 1):row + 2]
                   for value in line[max(0, column - 1):column + 2])

    ground = [value for row, line in enumerate(rows) for column, value in enumerate(line)
              if value < BODY and not touches(row, column)]
    return bool(ground) and round((peak - max(ground)) * 255) <= FAINT


def measure_part(image, marker, dpr):
    """The Box of the part with the marker color (r, g, b) in the Image, or None without it.

    The module docstring says how; `dpr` is the number of device pixels per logical pixel.
    """
    width, height = image.width, image.height
    pixels = bytes(image.pixels)
    mask = _body_mask(pixels, marker)
    first = mask.find(1)
    if first < 0:
        return None
    top, bottom = first // width, mask.rfind(1) // width
    left, right = width, -1
    for y in range(top, bottom + 1):
        row = mask[y * width:(y + 1) * width]
        start = row.find(1)
        if start >= 0:
            left = min(left, start)
            right = max(right, row.rfind(1))

    x0, x1 = max(0, left - REACH), min(width, right + 1 + REACH)
    y0, y1 = max(0, top - REACH), min(height, bottom + 1 + REACH)
    known = {}  # pixel bytes -> closeness
    rows = []
    floor = None
    for y in range(y0, y1):
        line = []
        offset = (y * width + x0) * 4
        for x in range(x0, x1):
            pixel = pixels[offset:offset + 3]
            value = known.get(pixel)
            if value is None:
                value = known[pixel] = closeness(pixel, marker)
            if value < BODY and (floor is None or value < floor):
                floor = value
            line.append(value)
            offset += 4
        rows.append(line)
    floor = floor or 0.0

    columns = [0.0] * (x1 - x0)
    lines = [0.0] * (y1 - y0)
    for row_index, line in enumerate(rows):
        for column_index, value in enumerate(line):
            cover = (value - floor) / (1 - floor)
            if cover > columns[column_index]:
                columns[column_index] = cover
            if cover > lines[row_index]:
                lines[row_index] = cover
    peak = max(columns)
    low_x, high_x = _side([cover / peak for cover in columns], x0, left, right)
    low_y, high_y = _side([cover / peak for cover in lines], y0, top, bottom)
    return Box((low_x + high_x) / 2 / dpr, (low_y + high_y) / 2 / dpr,
               (high_x - low_x) / dpr, (high_y - low_y) / dpr,
               _is_faint(rows))


def measure_series(series):
    """Measures every part in every frame of a series.Series; returns its Track.

    A part that is not in a frame has None there. Raises ValueError for a picture that cannot
    be read or has not the size of the header.
    """
    parts = {name: {quantity: [] for quantity in QUANTITIES} for name in series.parts}
    faint = {}
    for index in range(series.frames):
        image = series.read_frame(index)
        for name, marker in series.parts.items():
            box = measure_part(image, marker, series.dpr)
            if box is not None and box.faint:
                faint[name] = (*faint.get(name, ()), index)
            for quantity in QUANTITIES:
                parts[name][quantity].append(
                    None if box is None else round(getattr(box, quantity), PRECISION))
    return Track(scene=series.scene, motion_scheme=series.motion_scheme, source=series.source,
                 step_ms=series.step_ms, frames=series.frames, dpr=series.dpr,
                 size=tuple(series.size), colors=dict(series.parts), parts=parts,
                 extra=dict(series.extra), faint=faint)
